import {library} from './library.mjs';
import {server} from './server.mjs';
import assert from 'node:assert/strict';
import {once} from 'node:events';
import {tmpdir} from 'node:os';
import {mkdtempSync,readFileSync,readdirSync,rmdirSync} from 'node:fs';
import {join} from 'node:path';
import sharp from 'sharp';
const dir=mkdtempSync(join(tmpdir(),'ns3test-'));
const id='Z'.repeat(22),images=[{url:'https://i.scdn.co/image/sample'}];
const png=await sharp({create:{width:20,height:20,channels:3,background:'#ff0088'}}).png().toBuffer();
const track={type:'track',id,name:'Città',artists:[{name:'Me'}],album:{images}};
let refreshed=0,commands=[];
async function mock(url,o){
 if(String(url).startsWith('https://i.scdn.co/')){
  assert.equal(o.headers,undefined);
  return new Response(png);
 }
 if(url.endsWith('/token')){
  if(o.body.get('grant_type')==='refresh_token'){
   refreshed++;assert.equal(o.body.get('refresh_token'),'mock-refresh');
   return Response.json({access_token:'access',expires_in:3600,refresh_token:'new-refresh'});
  }
  return Response.json({access_token:'old',refresh_token:'mock-refresh',expires_in:1});
 }
 assert.equal(o.headers.Authorization,'Bearer access');
 if(o.method!=='GET'){
  commands.push(url.split('/').pop());
  if(o.body)assert.deepEqual(JSON.parse(o.body),{uris:['spotify:track:'+id]});
  return new Response(null,{status:204});
 }
 if(url.endsWith('/me'))return Response.json({id:'person',display_name:'Profilo',images});
 if(url.includes('me/player'))return Response.json({item:track,is_playing:true,device:{name:'Telefono'}});
 if(url.includes('/search?'))return Response.json({tracks:{items:[track]}});
 if(url.includes('/items?'))return Response.json({items:[{item:track},null,{track:track}]});
 assert.match(url,/offset=3$/);
 return Response.json({items:[{id,name:'Playlist',images}],next:'next'});
}
const app=server(()=>'a'.repeat(32),mock,dir);
app.listen(0,'127.0.0.1');await once(app,'listening');
try{
 const base='http://127.0.0.1:'+app.address().port+'/pair/';
 const post=(route,body)=>fetch(base+route,{method:'POST',body,redirect:'manual',headers:{Origin:'https://srv1397421.hstgr.cloud'}});
 const ticket=await(await post('start','v=6')).text();
 const login=await post('login','pin='+ticket.slice(0,8));
 const params=new URL(login.headers.get('Location')).searchParams;
 for(const permission of ['user-modify-playback-state','user-library-read','user-read-recently-played','user-library-modify','playlist-modify-private','playlist-modify-public'])assert.ok(params.get('scope').includes(permission));
 const headers={Cookie:login.headers.get('Set-Cookie').split(';')[0]};
 const cb=await fetch(base+'callback?state='+params.get('state')+'&code=test',{headers});
 assert.equal(cb.status,200);
 const result=await(await post('check',ticket)).text();
 assert.match(result,/^V3:[\w-]{43}$/);
 const key=result.slice(3);
 const api=async cmd=>post('api',key+'\n'+cmd);
 const home=Buffer.from(await(await api('home\n\n3')).arrayBuffer());
 assert.equal(home.length,4+128+112*112*3+1681);
 assert.deepEqual([...home.subarray(0,4)],[83,53,1,1]);
 assert.equal(home[125],1);assert.equal(home[126],1);
 assert.deepEqual([...home.subarray(132,135)],[255,0,136]);
 assert.equal(refreshed,1);
 const file=readFileSync(join(dir,readdirSync(dir)[0]));
 for(const word of [key,'access','new-refresh'])assert(!file.includes(word));
 const restart=library(dir,mock);
 assert.equal((await restart.run(key+'\nme','id'))[2],1);
 for(const cmd of ['list\n'+id,'search\nprova','now','me','play\n'+id,'pause','next','previous','play'])assert.equal((await api(cmd)).status,200);
 assert.deepEqual(commands,['play','pause','next','previous','play']);
 assert.equal((await api('play\ninvalid')).status,400);
 assert.equal((await api('logout')).status,200);
 assert.equal((await api('me')).status,401);
 assert.equal(readdirSync(dir).length,0);
 console.log('V3 login, refresh, encryption, persistence, pages, search, artwork, QR, Connect and logout OK');
}finally{app.close();if(!readdirSync(dir).length)rmdirSync(dir)}
