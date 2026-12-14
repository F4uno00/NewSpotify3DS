import {server} from './server.mjs';
import assert from 'node:assert/strict';
import {once} from 'node:events';
import {createHash} from 'node:crypto';
let id='',challenge;
const app=server(()=>id,async(url,o)=>{
 if(url.endsWith('/token')){
  assert.equal(createHash('sha256').update(o.body.get('code_verifier')).digest('base64url'),challenge);
  return Response.json({access_token:'mock'});
 }
 assert.equal(o.headers.Authorization,'Bearer mock');
 if(url.includes('/items?'))return Response.json({items:[{item:{name:'Caffè',artists:[{name:'Band'}]}},null,{track:{name:'Track'}}]});
 return Response.json({items:[{name:'Città',id:'a'.repeat(22)},{name:'Mix'}]});
});
app.listen(0,'127.0.0.1');
await once(app,'listening');
try{
 const baseUrl='http://127.0.0.1:'+app.address().port+'/pair/';
 const postBody=(path,body)=>fetch(baseUrl+path,{method:'POST',body});
 for(const suffix of ['',':100',':100:16000',':100:24000',':100:32000']){
  assert.equal((await postBody('audio','a'.repeat(65)+suffix)).status,401);
 }
 assert.equal((await postBody('audio','a'.repeat(65)+':0:99000')).status,400);
 assert.equal((await postBody('text','a'.repeat(65))).status,401);
 const base='http://127.0.0.1:'+app.address().port+'/pair/';
 const post=(path,body='')=>fetch(base+path,{method:'POST',body,redirect:'manual',headers:{Origin:'https://srv1397421.hstgr.cloud'}});
 assert.equal((await post('voice','short')).status,400);
 assert.equal((await post('voice',Buffer.alloc(8300))).status,401);
 assert.equal((await post('lyrics','../invalid')).status,400);
 assert.equal((await post('start')).status,503);
 id='a'.repeat(32);
 for(const version of ['', 'v=2']){
 const ticket=await(await post('start',version)).text();
 assert.equal(ticket.length,52);
 assert.equal((await post('check',ticket)).status,202);
 assert.equal((await post('check',ticket+'x')).status,410);
 assert.equal((await fetch(base)).headers.get('referrer-policy'),'same-origin');
 const rejected=await fetch(base+'login',{method:'POST',headers:{Origin:'null'},body:'pin='+ticket.slice(0,8)});
 assert.equal(rejected.status,403);
 assert.equal((await post('login','pin=00000000')).status,400);
 const login=await post('login','pin='+ticket.slice(0,8));
 assert.equal(login.status,303);
 assert.equal(login.headers.get('referrer-policy'),'no-referrer');
 assert.equal((await post('login','pin='+ticket.slice(0,8))).status,409);
 const params=new URL(login.headers.get('Location')).searchParams;
 challenge=params.get('code_challenge');
 const callback=base+'callback?code=demo&state='+params.get('state');
 const headers={Cookie:login.headers.get('Set-Cookie').split(';')[0]};
 assert.equal((await fetch(callback)).status,400);
 assert.equal((await fetch(callback,{headers})).status,200);
 assert.equal((await fetch(callback,{headers})).status,400);
 assert.equal(await(await post('check',ticket)).text(),version?'V2\nPCitta\nTCaffe\tBand\nTTrack\t\nPMix\nE':'OK\nCitta\nMix');
 assert.equal((await post('check',ticket)).status,410);
 }
 console.log('PKCE, state, cookie, session and replay checks OK');
}finally{app.close()}
