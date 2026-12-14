import {playAudio} from './audio.mjs';
import {library} from './library.mjs';
import http from 'node:http';
import {spawn} from 'node:child_process';
import {fileURLToPath} from 'node:url';
let recognizing=false;
function recognize(pcm,lang){
 return new Promise(resolve=>{
  const child=spawn('/usr/bin/python3',['-I',fileURLToPath(new URL('./voice.py',import.meta.url)),lang],
    {stdio:['pipe','pipe','ignore'],timeout:12000,env:{OPENBLAS_NUM_THREADS:'1',LANG:'C.UTF-8'}});
  let text='';
  child.stdout.setEncoding('utf8');
  child.stdout.on('data',s=>{if(text.length<256)text+=s});
  child.stdin.on('error',()=>{});
  child.on('error',()=>resolve(null));
  child.on('close',code=>resolve(code===0?text.trim().replace(/[\r\n]/g,' ').slice(0,48):null));
  child.stdin.end(pcm);
 });
}
import {randomBytes,randomInt,createHash} from 'node:crypto';
import {readFileSync} from 'node:fs';
const base='https://srv1397421.hstgr.cloud/pair/', redirect_uri=base+'callback';
const random=()=>randomBytes(32).toString('base64url');
const hash=s=>createHash('sha256').update(s).digest('base64url');
const page=(title,body)=>`<!doctype html><html lang="it"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>NewSpotify3DS · Pair</title>
<style>body{margin:0;background:#0b1111;color:#f6faf8;font:17px/1.5 system-ui;display:grid;min-height:100svh;place-items:center}main{max-width:380px;padding:26px}b{color:#43eba1;font-size:15px}h1{font-size:35px;line-height:1.15;letter-spacing:-1px;margin:32px 0 16px}p,small{color:#aec0b9}input,button{box-sizing:border-box;width:100%;border-radius:16px;border:0;padding:16px;text-align:center}input{font:26px monospace;letter-spacing:5px;background:#1a2826;color:white}button{background:#43eba1;color:#071812;font:bold 17px system-ui;margin:16px 0}small{font-size:13px}</style>
<main><b>● &nbsp; NewSpotify3DS</b><h1>${title}</h1>${body}</main></html>`;
function configured(){
 try{return readFileSync('/etc/newspotify3ds/client-id','utf8').trim()}catch{return ''}
}
export function server(client=configured,request=fetch,dir='/var/lib/newspotify3ds'){
 const lib=library(dir,request);
 if(client===configured)setInterval(lib.expire,3600000).unref();
 const sessions=new Map();
 return http.createServer(async(req,res)=>{
  res.setHeader('Cache-Control','no-store');
  res.setHeader('Referrer-Policy',req.method==='GET' && req.url.split('?')[0]==='/pair/'?'same-origin':'no-referrer');
  res.setHeader('Content-Security-Policy',"default-src 'none'; style-src 'unsafe-inline'; frame-ancestors 'none'; base-uri 'none'");
  res.setHeader('X-Content-Type-Options','nosniff');
  function reply(status,text){
   if(Buffer.isBuffer(text))res.setHeader('Content-Length',text.length);
   res.writeHead(status,{'Content-Type':Buffer.isBuffer(text)?'application/octet-stream':(text.startsWith('<')?'text/html':'text/plain')+'; charset=utf-8'});
   res.end(text);
  }
  const now=Date.now();
  for(const [pin,s] of sessions)if(s.until<=now)sessions.delete(pin);
  const u=new URL(req.url,base), path=u.pathname, post=req.method==='POST';
  const client_id=client(),ready=/^[A-Za-z0-9]{32}$/.test(client_id);
  if(!post&&path==='/pair/')return reply(200,page('Collega il tuo 3DS',ready?
   '<p>Inserisci il codice mostrato dalla tua console. Autorizza solo un dispositivo che hai davanti.</p><form action="/pair/login" method="post"><input aria-label="Codice della console" name="pin" inputmode="numeric" pattern="[0-9]{8}" maxlength="8" required placeholder="00000000" autocomplete="off"><button>Continua con Spotify</button></form><small>Progetto indipendente. La versione 2.0.0 chiede anche streaming e accesso email per il lettore web Premium su Hostinger. Il flusso audio passa al 3DS tramite HTTPS. L’app legge profilo, ascolti recenti, libreria e playlist. Consente di creare e modificare playlist e preferiti e controllare Spotify Connect e la coda. I token restano cifrati sul server fino alla disconnessione o alla scadenza. La chiave sulla SD permette di usare la sessione. Associa solo la tua console. Nessuna password viene richiesta qui.</small>':
   '<p>Configurazione Spotify in attesa del Client ID. Riprova dopo l’attivazione sul server.</p>'));
  if(post&&path==='/pair/voice'){
   const size=Number(req.headers['content-length']);
   if(!Number.isInteger(size)||size<8236||size>196652||size%2)return reply(400,'size');
   if(recognizing)return reply(429,'busy');
   const parts=[];let bytes=0;
   try{for await(const data of req){bytes+=data.length;if(bytes>size)return reply(413,'limit');parts.push(data)}}
   catch{return res.destroy()}
   const buf=Buffer.concat(parts);
   if(bytes!==size||!lib.validSession(buf.subarray(0,43).toString()))return reply(401,'session');
   if(recognizing)return reply(429,'busy');
   recognizing=true;
   try{
    const text=await recognize(buf.subarray(44),buf[43]===1?'en':'it');
    return text===null?reply(503,'unavailable'):text?reply(200,text):reply(422,'empty');
   }finally{buf.fill(0);recognizing=false}
  }
  let body='';
  if(post)for await(const chunk of req){body+=chunk;if(body.length>256)return reply(413,'limit')}
  if(post&&(path==='/pair/lyrics'||path==='/pair/cover')){
   if(!/^[a-f0-9]{64}$/.test(body))return reply(400,'invalid');
   try{
    if(path==='/pair/cover'){
     const art=readFileSync('/etc/newspotify3ds/lyrics/'+body+'.rgb');
     return art.length===112*112*3?reply(200,art):reply(404,'missing');
    }
    const lrc=readFileSync('/etc/newspotify3ds/lyrics/'+body+'.lrc');
    if(lrc.length<=65536&&/\[\d{1,3}:\d{2}/.test(lrc.toString()))return reply(200,lrc);
   }catch{}
   return reply(404,'missing');
  }
  if(post&&path==='/pair/build'){
   try{return reply(200,readFileSync('/etc/newspotify3ds/update.bin'))}catch{return reply(404,'missing')}
  }
  if(post&&path==='/pair/version'){
   let version='0.7.0';
   try{const v=readFileSync('/etc/newspotify3ds/release','utf8').trim();if(/^\d{1,3}\.\d{1,3}\.\d{1,3}$/.test(v))version=v}catch{}
   return reply(200,version);
  }
  if(post&&path==='/pair/text'){
   if(!/^[A-Za-z0-9_-]{43}[A-Za-z0-9]{22}$/.test(body)||!lib.validSession(body.slice(0,43)))return reply(401,'session');
   try{
    const text=readFileSync('/etc/newspotify3ds/lyrics/'+body.slice(43)+'.lrc');
    if(text.length<=65536&&!text.includes(0)&&/\[\d{1,3}:\d{2}/.test(text.toString()))return reply(200,text);
   }catch{}
   return reply(404,'missing');
  }
  if(post&&path==='/pair/audio'){
   const params=/^[A-Za-z0-9_-]{43}([A-Za-z0-9]{22})(?::([0-9]{1,8})(?::(16000|24000|32000))?)?$/.exec(body);
   if(!params||Number(params[2])>86400000)return reply(400,'invalid');
   try{
    const access=await lib.run(body.slice(0,43),client_id,true);
    if(!res.destroyed)await playAudio(res,access,params[1],false,params[2]===undefined?null:Number(params[2]),body.slice(0,43),Number(params[3]||24000));
   }catch(e){if(!res.headersSent)reply(e.status||503,'audio');else res.destroy()}
   return;
  }
  if(post&&path==='/pair/api'){
   try{return reply(200,await lib.run(body,client_id))}catch(e){return reply(e.status||502,'error')}
  }
  if(post&&path==='/pair/start'){
   if(!ready)return reply(503,'setup');
   if(sessions.size>=500)return reply(429,'busy');
   let pin;do{pin=String(randomInt(10000000,100000000))}while(sessions.has(pin));
   const key=random();
   sessions.set(pin,{key,stream:body==='v=7',manager:['v=6','v=7'].includes(body),editable:['v=5','v=6','v=7'].includes(body),modern:['v=4','v=5','v=6','v=7'].includes(body),full:['v=3','v=4','v=5','v=6','v=7'].includes(body),details:body==='v=2',until:now+300000});
   return reply(200,pin+':'+key);
  }
  if(post&&path==='/pair/check'){
   const s=sessions.get(body.slice(0,8));
   if(!s||body!==body.slice(0,8)+':'+s.key)return reply(410,'expired');
   if(!s.result)return reply(202,'wait');
   sessions.delete(body.slice(0,8));
   return reply(200,s.result);
  }
  if(post&&path==='/pair/login'){
   const s=sessions.get(new URLSearchParams(body).get('pin'));
   if(req.headers.origin!==new URL(base).origin)return reply(403,page('Browser non riconosciuto','<p>Riapri <a href="/pair/">Pair</a> in Chrome o Safari e riprova.</p>'));
   if(!ready)return reply(503,page('Servizio non configurato','<p>Controlla il Client ID sul server.</p>'));
   if(s&&(s.state||s.used))return reply(409,page('Codice già utilizzato','<p>Completa la prima autorizzazione oppure tocca Wi-Fi sul 3DS per un nuovo codice.</p>'));
   if(!s)return reply(400,page('Codice errato o scaduto','<p>Apri di nuovo Wi-Fi sulla console e riprova con un codice nuovo.</p>'));
   const cookie=random();
   Object.assign(s,{cookie:hash(cookie),state:random(),verifier:random()});
   const params=new URLSearchParams({response_type:'code',client_id,redirect_uri,scope:s.full?'playlist-read-private playlist-read-collaborative user-read-private user-read-playback-state user-modify-playback-state'+(s.modern?' user-library-read user-read-recently-played':'')+(s.editable?' user-library-modify':'')+(s.manager?' playlist-modify-private playlist-modify-public':'')+(s.stream?' streaming user-read-email':''):'playlist-read-private',state:s.state,code_challenge:hash(s.verifier),code_challenge_method:'S256'});
   res.setHeader('Set-Cookie','__Secure-ns3='+cookie+'; Path=/pair/; Max-Age=300; HttpOnly; Secure; SameSite=Lax');
   res.setHeader('Location','https://accounts.spotify.com/authorize?'+params);
   return reply(303,'');
  }
  if(!post&&path==='/pair/callback'){
   const cookie=(req.headers.cookie||'').match(/(?:^|; *)__Secure-ns3=([A-Za-z0-9_-]+)/)?.[1];
   const s=[...sessions.values()].find(x=>x.state&&x.state===u.searchParams.get('state'));
   if(!cookie||!s||s.used||s.cookie!==hash(cookie))return reply(400,page('Sessione non valida','<p>Ricomincia dalla console.</p>'));
   s.used=true;
   res.setHeader('Set-Cookie','__Secure-ns3=; Path=/pair/; Max-Age=0; HttpOnly; Secure; SameSite=Lax');
   try{
    const code=u.searchParams.get('code');
    if(!code)throw Error();
    const token=await request('https://accounts.spotify.com/api/token',{method:'POST',redirect:'error',signal:AbortSignal.timeout(10000),body:new URLSearchParams({grant_type:'authorization_code',code,client_id,redirect_uri,code_verifier:s.verifier})});
    if(!token.ok)throw Error();
    const grant=await token.json();
    if(s.full){
     if(Date.now()>=s.until)throw Error();
     s.result='V3:'+lib.issue(grant,s.modern,s.editable,s.manager);
     s.until=Date.now()+90000;
     return reply(200,page('Console collegata','<p>Premi Y sul 3DS entro 90 secondi. Poi puoi chiudere questa pagina.</p>'));
    }
    const {access_token}=grant;
    if(!access_token)throw Error();
    const r=await request('https://api.spotify.com/v1/me/playlists?limit=3',{headers:{Authorization:'Bearer '+access_token},redirect:'error',signal:AbortSignal.timeout(10000)});
    if(!r.ok||Date.now()>=s.until)throw Error();
    const lists=(await r.json()).items.filter(Boolean).slice(0,3);
    const clean=(text,max)=>String(text||'').normalize('NFKD').replace(/[\u0300-\u036f]/g,'').replace(/[^ -~]/g,' ').replace(/ +/g,' ').trim().slice(0,max);
    const names=lists.map((p,i)=>clean(p.name,31)||'Playlist '+(i+1));
    if(!s.details)s.result='OK\n'+(names.join('\n')||'Nessuna playlist');
    else{
     const groups=await Promise.all(lists.map(async(p,i)=>{
      const header='P'+names[i];
      try{
       if(!/^[a-zA-Z0-9]{22}$/.test(p.id))throw Error();
       const tracks=await request('https://api.spotify.com/v1/playlists/'+p.id+'/items?limit=20',{
        headers:{Authorization:'Bearer '+access_token},redirect:'error',signal:AbortSignal.timeout(6000)});
       if(!tracks.ok)throw Error();
       const rows=(await tracks.json()).items.slice(0,20).map(x=>x?.item??x?.track).filter(Boolean)
        .map(t=>'T'+(clean(t.name,40)||'Senza titolo')+'\t'+clean(t.artists?.[0]?.name||t.show?.name,30));
       return [header,...rows].join('\n');
      }catch{return header+'\nE'}
     }));
     if(Date.now()>=s.until)throw Error();
     s.result='V2\n'+groups.join('\n');
    }
    s.until=Date.now()+90000;
    return reply(200,page('Accesso riuscito','<p>Premi Y sul 3DS entro 90 secondi per ricevere le playlist. Puoi chiudere questa pagina.</p>'));
   }catch{
    s.result='failed';
    return reply(400,page('Accesso non completato','<p>Controlla le autorizzazioni e riprova dalla console.</p>'));
   }finally{delete s.verifier;delete s.cookie}
  }
  reply(404,'missing');
 });
}
