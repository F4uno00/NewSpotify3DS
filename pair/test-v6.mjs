import {library} from './library.mjs';
import assert from 'node:assert/strict';
import {mkdtempSync,rmdirSync} from 'node:fs';
import {tmpdir} from 'node:os';
import {join} from 'node:path';
const dir=mkdtempSync(join(tmpdir(),'ns8-'));
const id='Z'.repeat(22),track='A'.repeat(22),row={id,name:'Sample'};
const writes=[];
let owner='owner';
const lib=library(dir,async(url,o)=>{
 const path=url.split('/v1/')[1];
 if(o.method!=='GET'){writes.push([o.method,path,JSON.parse(o.body)]);return new Response(null,{status:204})}
 if(path==='me')return Response.json({id:'owner'});
 if(path.startsWith('playlists/'))return Response.json({owner:{id:owner},snapshot_id:'v'});
 if(path.startsWith('artists/'))return Response.json({items:[row]});
 if(path.startsWith('search?')){
  const type=new URL(url).searchParams.get('type');
  return Response.json({[type+'s']:{items:[row],next:'more'}});
 }
 throw Error('unexpected path');
});
const grant={access_token:'test',refresh_token:'mock',expires_in:3600};
const key=lib.issue(grant,true,true,true);
const run=(cmd,arg='')=>lib.run([key,cmd,arg,'0'].join('\n'));
for(const cmd of ['artists','discs','mixes','discography']){
 const data=await run(cmd,id);assert.equal(data[2],1);assert.equal(data.subarray(4,26).toString(),id);
}
await run('create','My list');await run('rename',id+':New');
await run('append',id+':'+track);await run('drop',id+':'+track);
assert.deepEqual(writes,[
 ['POST','me/playlists',{name:'My list',public:false}],
 ['PUT','playlists/'+id,{name:'New'}],
 ['POST','playlists/'+id+'/items',{uris:['spotify:track:'+track]}],
 ['DELETE','playlists/'+id+'/items',{items:[{uri:'spotify:track:'+track}],snapshot_id:'v'}]
]);
owner='other';
await assert.rejects(run('drop',id+':'+track),{status:403});
await assert.rejects(run('rename',id+':New'),{status:403});
assert.equal(writes.length,4);
await run('logout');rmdirSync(dir);
console.log('Artist, album, playlist search and owner-only playlist edits OK');
