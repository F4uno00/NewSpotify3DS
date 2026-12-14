import {spawn} from 'node:child_process';
import {mkdtempSync,existsSync,rmSync} from 'node:fs';
import {setTimeout as delay} from 'node:timers/promises';
import {tmpdir} from 'node:os';
import {join} from 'node:path';

let active=false,warm;
async function dispose(ctx){
 if(!ctx)return;
 clearTimeout(ctx.timer);
 if(ctx.browser)await ctx.browser.close().catch(()=>{});
 ctx.pulse?.kill();
 try{rmSync(ctx.dir,{recursive:true,force:true,maxRetries:3})}catch{}
}
export function audioBody(track,position){
 const body={uris:['spotify:track:'+track]};
 if(position>0)body.position_ms=position;
 return body;
}
const base='/opt/newspotify3ds/audio-probe';
const modules=base+'/usr/lib/pulse-17.0+dfsg1/modules';
const libs=base+'/usr/lib/x86_64-linux-gnu';
const origin='http://127.0.0.1/';
export async function playAudio(res,access,track,test=false,position=null,owner=null,rate=24000){
 if(![16000,24000,32000].includes(rate))throw Error("rate");
 for(let i=0;active&&i<20&&owner;i++)await delay(100);
 if(res.destroyed)return;
 if(active){res.writeHead(429);res.end();return}
 active=true;
 let saved=warm;warm=null;
 if(saved)clearTimeout(saved.timer);
 if(saved&&(!owner||owner!==saved.owner||access!==saved.access||!saved.browser.connected||saved.pulse.exitCode!==null||Date.now()-saved.created>1800000)){
  await dispose(saved);saved=null;
 }
 let dir;
 try{dir=saved?.dir||mkdtempSync(join(tmpdir(),'ns-audio-'))}catch(e){active=false;throw e}
 const created=saved?.created||Date.now();
 const env={PATH:'/usr/bin:/bin',HOME:dir,XDG_RUNTIME_DIR:dir,PULSE_SERVER:'unix:'+dir+'/sock',
  LD_LIBRARY_PATH:[libs,libs+'/pulseaudio',modules].join(':')};
 let browser,pulse,page,device,monitor,done=false,status=503,audible=false;
 const stopped=()=>done||res.destroyed;
 const stop=()=>{done=true};
 res.once('close',stop);
 const spawnAudio=(bin,args)=>{
  const child=spawn(base+'/usr/bin/'+bin,args,{env,stdio:['ignore','pipe','ignore']});
  child.on('error',stop);child.on('exit',stop);return child;
 };
 try{
  if(saved){
   ({browser,pulse,page,device}=saved);
   saved.events.stop=stop;pulse.on('exit',stop);pulse.on('error',stop);
  }else{
  const {default:puppeteer}=await import('puppeteer-core');
  pulse=spawnAudio('pulseaudio',['-n','--daemonize=no','--exit-idle-time=-1','--use-pid-file=no','--dl-search-path='+modules,
   '-L','module-null-sink sink_name=console rate=44100 channels=2','-L','module-native-protocol-unix socket='+dir+'/sock auth-anonymous=1']);
  for(let i=0;i<60&&!stopped()&&!existsSync(dir+'/sock');i++)await delay(50);
  if(stopped()||!existsSync(dir+'/sock'))throw Error('sink');
  browser=await puppeteer.launch({executablePath:base+'/opt/google/chrome/chrome',env,pipe:true,
   userDataDir:dir+'/profile',headless:true,ignoreDefaultArgs:['--mute-audio'],
   args:['--disable-gpu','--disable-dev-shm-usage','--autoplay-policy=no-user-gesture-required'],timeout:12000});
  page=await browser.newPage();
  await page.setRequestInterception(true);
  page.on('request',req=>{
   const url=req.url();
   const action=url===origin?req.respond({status:200,contentType:'text/html',body:'<!DOCTYPE html><body>NewSpotify3DS</body>'}):
    /^(https:\/\/([\w-]+\.)*(spotify\.com|scdn\.co|spotifycdn\.com|spotifycdn\.net|spotify\.net)\/|blob:|data:)/.test(url)?req.continue():req.abort();
   action.catch(()=>{});
  });
  await page.goto(origin,{timeout:5000});
  const events={stop};page.audioEvents=events;
  await page.exposeFunction('endSession',()=>events.stop());
  if(stopped())return;
  if(test===true){
   device='probe';
   await page.evaluate(()=>{window.player={pause:async()=>{},removeListener:()=>{}}});
  }else{
   await page.evaluate(()=>{window.onSpotifyWebPlaybackSDKReady=()=>window.loaded=true});
   await page.addScriptTag({url:'https://sdk.scdn.co/spotify-player.js'});
   await page.waitForFunction(()=>window.loaded,{timeout:8000});
   if(test==='sdk'){
    await page.evaluate(()=>new Promise((resolve,reject)=>{
     const p=new Spotify.Player({name:'NewSpotify3DS probe',getOAuthToken:()=>resolve()});
     p.addListener('initialization_error',()=>reject(Error('SDK')));
     p.connect();setTimeout(()=>reject(Error('init timeout')),12000);
    }));
    res.writeHead(204);res.end();return;
   }
   device=await page.evaluate(token=>new Promise(resolve=>{
    const player=window.player=new Spotify.Player({name:'NewSpotify3DS',getOAuthToken:cb=>cb(token),volume:0.8});
    const timeout=setTimeout(()=>resolve(null),15000);
    player.addListener('ready',({device_id})=>{clearTimeout(timeout);resolve(device_id)});
    for(const ev of ['initialization_error','authentication_error','account_error','playback_error','not_ready'])
     player.addListener(ev,()=>{resolve(null);window.endSession()});
    player.connect().catch(()=>resolve(null));
   }),access);
   if(!device||stopped()){status=424;return}
  }
  }
  if(test===true){
   await page.evaluate(()=>{const ctx=new AudioContext(),osc=ctx.createOscillator();osc.connect(ctx.destination);osc.start();osc.stop(4)});
   res.setHeader('X-Probe-Reused',saved?'yes':'no');
  }
  if(!test){
   if(stopped())return;
   const r=await fetch('https://api.spotify.com/v1/me/player/play?device_id='+encodeURIComponent(device),{
    method:'PUT',headers:{Authorization:'Bearer '+access,'Content-Type':'application/json'},
    body:JSON.stringify(audioBody(track,position)),redirect:'error',signal:AbortSignal.timeout(6000)});
   if(!r.ok){status=r.status;return}
   await page.evaluate(id=>{
    let playing=false;
    const timeout=window.trackTimeout=setTimeout(()=>{if(!playing)window.endSession()},16000);
    window.player.addListener('player_state_changed',window.trackListener=state=>{
     if(!state)return;
     if(state.track_window.current_track.id!==id){if(playing)window.endSession();return}
     if(!state.paused){playing=true;clearTimeout(timeout)}
     else if(playing)window.endSession();
    });
    window.player.getCurrentState().then(s=>{if(s&&!s.paused&&s.track_window.current_track.id===id)playing=true});
   },track);
  }
  if(stopped())return;
  monitor=spawnAudio('parec',['--raw','--format=s16le','--rate='+rate,'--channels=2','--latency-msec=100','-d','console.monitor']);
  const start=Date.now();let blocked=0;
  monitor.stdout.on('data',buf=>{
   if(stopped())return;
   if(!audible){
    if(!buf.some(v=>v!==0))return;
    audible=true;res.writeHead(200,{'Content-Type':'application/octet-stream','Cache-Control':'no-store','X-Accel-Buffering':'no'});
   }
   if(!res.write(buf)){monitor.stdout.pause();blocked=Date.now();res.once('drain',()=>{blocked=0;monitor.stdout.resume()})}
  });
  while(!stopped()&&Date.now()-start<(test?4500:1200000)){
   if((!audible&&Date.now()-start>16000)||(blocked&&Date.now()-blocked>4000))break;
   await delay(100);
  }
 }catch(e){if(test)console.error(e.message)}
 finally{
  done=true;
  monitor?.kill();
  if(pulse){pulse.removeListener('exit',stop);pulse.removeListener('error',stop)}
  if(!res.destroyed){if(!res.headersSent)res.writeHead(status);res.end()}
  if(position!==null&&owner&&audible&&page&&device&&browser.connected){
   try{
    page.audioEvents.stop=()=>{};
    await Promise.race([page.evaluate(async()=>{
     clearTimeout(window.trackTimeout);
     window.player.removeListener('player_state_changed',window.trackListener);
     await window.player.pause();
    }),delay(1600).then(()=>{throw Error('timeout')})]);
    const ctx={dir,pulse,browser,page,device,access,owner,created,events:page.audioEvents};
    ctx.timer=setTimeout(()=>{if(warm===ctx){warm=null;void dispose(ctx)}},20000);
    warm=ctx;
   }catch{}
  }
  if(!warm)await dispose({dir,pulse,browser});
  active=false;
 }
}
