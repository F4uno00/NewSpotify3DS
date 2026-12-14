import {createCipheriv,createDecipheriv,createHash,randomBytes} from 'node:crypto';
import {readFileSync,writeFileSync,renameSync,rmSync,readdirSync,statSync} from 'node:fs';
import sharp from 'sharp';
import QRCode from 'qrcode';
sharp.cache(false);
sharp.concurrency(1);
const clean=(text,max)=>String(text||'').normalize('NFKD').replace(/[\u0300-\u036f]/g,'').replace(/[^ -~]/g,' ').replace(/ +/g,' ').trim().slice(0,max);
const idOK=id=>/^[a-zA-Z0-9]{22}$/.test(id);
function fail(status){throw Object.assign(Error(),{status})}
const day=86400000;
export function library(dir,request){
 const filename=k=>dir+'/'+createHash('sha256').update(k).digest('hex');
 const busy=new Set();
 function save(k,obj){
  const iv=randomBytes(12),c=createCipheriv('aes-256-gcm',Buffer.from(k,'base64url'),iv);
  const bytes=Buffer.concat([iv,c.update(JSON.stringify(obj)),c.final(),c.getAuthTag()]);
  const name=filename(k);
  writeFileSync(name+'.tmp',bytes,{mode:0o600});
  renameSync(name+'.tmp',name);
 }
 function load(k){
  try{
   const b=readFileSync(filename(k)),d=createDecipheriv('aes-256-gcm',Buffer.from(k,'base64url'),b.subarray(0,12));
   d.setAuthTag(b.subarray(-16));
   return JSON.parse(Buffer.concat([d.update(b.subarray(12,-16)),d.final()]));
  }catch{fail(401)}
 }
 function issue(token,modern=false,editable=false,manager=false){
  if(!token.access_token||!token.refresh_token)fail(401);
  const key=randomBytes(32).toString('base64url');
  save(key,{stream:token.scope?.split(' ').includes('streaming')===true,manager,editable,modern,access:token.access_token,refresh:token.refresh_token,exp:Date.now()+token.expires_in*1000});
  return key;
 }
 function expire(){
  for(const name of readdirSync(dir))if(/^[a-f0-9]{64}(\.tmp)?$/.test(name)){
   try{if(Date.now()-statSync(dir+'/'+name).mtimeMs>30*day)rmSync(dir+'/'+name)}catch{}
  }
 }
 async function run(body,client_id,audio=false){
  const [k,verb,arg='',start='0']=body.split('\n');
  const walk=/^walk_(picks|history|list|record|search|queue|liked|single)$/.test(verb);
  const cmd=walk?verb.slice(5):verb;
  if(!/^[A-Za-z0-9_-]{43}$/.test(k))fail(401);
  if(busy.has(k))fail(409);
  busy.add(k);
  try{
   if(cmd==='logout'){rmSync(filename(k),{force:true});return 'OK'}
   const session=load(k);
   if(['dashboard','save','unsave'].includes(cmd)&&!session.editable)fail(428);
   if(['picks','history','record','browse','create','rename','append','drop'].includes(cmd)&&!session.manager)fail(428);
   if(cmd==='recent'&&!session.modern)fail(428);
   if(Date.now()>session.exp-60000){
    const r=await request('https://accounts.spotify.com/api/token',{method:'POST',redirect:'error',signal:AbortSignal.timeout(6000),
     body:new URLSearchParams({client_id,grant_type:'refresh_token',refresh_token:session.refresh})});
    if(r.status===400){rmSync(filename(k),{force:true});fail(401)}
    if(!r.ok)fail(r.status);
    const t=await r.json();
    if(!t.access_token)fail(502);
    session.access=t.access_token;session.refresh=t.refresh_token||session.refresh;session.exp=Date.now()+1000*t.expires_in;
    save(k,session);
   }
   if(audio){if(!session.stream)fail(428);return session.access}
   async function api(endpoint,method='GET',data){
    const r=await request('https://api.spotify.com/v1/'+endpoint,{method,signal:AbortSignal.timeout(6500),redirect:'error',
     headers:{Authorization:'Bearer '+session.access,'Content-Type':'application/json'},body:JSON.stringify(data)});
    if(!r.ok)fail(r.status);
    return r.status===204||method!=='GET'?null:r.json();
   }
   if(['create','rename','append','drop'].includes(cmd)){
    const name=cmd==='create'?arg.trim():arg.slice(23).trim();
    if((cmd==='create'||cmd==='rename')&&(!name||name.length>60||/[\x00-\x1f]/.test(name)))fail(400);
    if(cmd==='create'){
     await api('me/playlists','POST',{name,public:false});return 'OK';
    }
    const pid=arg.slice(0,22);
    if(!idOK(pid)||arg[22]!==':'||(cmd!=='rename'&&!idOK(name)))fail(400);
    const path='playlists/'+pid;
    const me=await api('me'),pl=await api(path+'?fields=owner(id),snapshot_id');
    if(!me?.id||pl?.owner?.id!==me.id)fail(403);
    if(cmd==='rename')await api(path,'PUT',{name});
    else if(cmd==='append')await api(path+'/items','POST',{uris:['spotify:track:'+name]});
    else await api(path+'/items','DELETE',{items:[{uri:'spotify:track:'+name}],snapshot_id:pl.snapshot_id});
    return 'OK';
   }
   if(['save','unsave','enqueue'].includes(cmd)){
    if(!idOK(arg))fail(400);
    const uri=encodeURIComponent('spotify:track:'+arg);
    if(cmd==='enqueue')await api('me/player/queue?uri='+uri,'POST');
    else await api('me/library?uris='+uri,cmd==='save'?'PUT':'DELETE');
    return 'OK';
   }
   if(cmd==='ordered'||cmd==='random'){
    if(!idOK(arg))fail(400);
    const mixed=cmd==='random';
    await api('me/player/shuffle?state='+mixed,'PUT');
    const data={context_uri:'spotify:playlist:'+arg};
    if(!mixed)data.offset={position:0};
    await api('me/player/play','PUT',data);
    return 'OK';
   }
   if(['volume','shuffle','repeat','seek','transfer','resumeon'].includes(cmd)){
    if(cmd==='transfer'||cmd==='resumeon'){
     if(!/^[a-zA-Z0-9._:-]{1,96}$/.test(arg))fail(400);
     await api('me/player','PUT',cmd==='resumeon'?{device_ids:[arg],play:true}:{device_ids:[arg]});
    }else{
     const options={
      volume:[/^(100|[1-9]?[0-9])$/,'volume_percent'],
      seek:[/^[0-9]{1,9}$/,'position_ms'],
      repeat:[/^(track|context|off)$/,'state'],
      shuffle:[/^(true|false)$/,'state']
     };
     const [pattern,key]=options[cmd];
     if(!pattern.test(arg))fail(400);
     await api('me/player/'+cmd+'?'+key+'='+arg,'PUT');
    }
    return 'OK';
   }
   if(['pause','play','next','previous'].includes(cmd)){
    if(arg&&(!idOK(arg)||cmd!=='play'))fail(400);
    await api('me/player/'+cmd,['next','previous'].includes(cmd)?'POST':'PUT',arg?{uris:['spotify:track:'+arg]}:undefined);
    return 'OK';
   }
   if(!/^\d{1,7}$/.test(start))fail(400);
   const feed=['picks','history','home','liked','albums'].includes(cmd)&&['ahead','eco'].includes(arg);
   if(feed&&!session.manager)fail(428);
   const count=feed&&arg==='ahead'?6:3;
   let total=0;
   const offset=Number(start),params='limit='+count+'&offset='+offset;
   let rows=[],more=false,extra=Buffer.alloc(0);
   const track=t=>({type:'track',duration:t?.duration_ms,id:t?.id,title:t?.name||'Non disponibile',subtitle:t?.artists?.map(a=>a.name).join(', ')||t?.show?.name,images:t?.album?.images||t?.images,play:t?.type==='track'&&t?.is_playable!==false&&!t?.is_local});
   if(walk&&cmd==='single'&&idOK(arg)){
    rows=[track(await api('tracks/'+arg))];total=1;
   }else if(cmd==='picks'||cmd==='history'){
    const recent=await api('me/player/recently-played?limit=50');
    let all=recent.items.filter(x=>idOK(x.track?.id));
    if(cmd==='picks'){
     let saved=[];
     try{saved=(await api('me/tracks?limit=50')).items.filter(x=>idOK(x.track?.id))}
     catch(e){if(![403,404].includes(e.status))throw e}
     const heard=new Set(all.map(x=>x.track.id));
     const cut=Math.floor(Date.now()/day)%Math.max(saved.length,1);
     const rotated=saved.slice(cut).concat(saved.slice(0,cut));
     // Alternate artists among unplayed saves before returning to recent songs.
     const first=[],rest=[],artists=new Set();
     for(const x of rotated){
      if(heard.has(x.track.id))continue;
      const key=x.track.artists?.[0]?.id||x.track.id;
      (artists.has(key)?rest:first).push(x);
      artists.add(key);
     }
     const unique=new Map();
     for(const x of [...first,...rest,...rotated,...all.slice().reverse()])
      if(!unique.has(x.track.id))unique.set(x.track.id,x);
     all=[...unique.values()];
    }
    total=all.length;rows=all.slice(offset,offset+count).map(x=>{
     const r=track(x.track);
     if(cmd==='history'&&x.played_at)r.subtitle=x.played_at.slice(0,16).replace('T',' ')+' UTC / '+(r.subtitle||'');
     return r;
    });
    more=all.length>offset+count;
   }else if(cmd==='record'&&idOK(arg)){
    const a=await api('albums/'+arg);
    const list=offset+3<=a.tracks.items.length||!a.tracks.next?a.tracks:await api('albums/'+arg+'/tracks?'+params);
    const n=list===a.tracks?offset:0;
    rows=list.items.slice(n,n+3).map(t=>{
     const sec=Math.floor((t.duration_ms||0)/1000);
     return {...track(t),subtitle:(t.disc_number||1)+'.'+t.track_number+' / '+Math.floor(sec/60)+':'+String(sec%60).padStart(2,'0')+' / '+(t.artists||[]).map(x=>x.name).join(', ')};
    });
    total=a.total_tracks||0;more=offset+3<a.total_tracks;
    extra=Buffer.alloc(64);
    extra.write(clean([a.release_date,a.album_type,a.total_tracks+' tracks'].join(' / '),63));
   }else if(cmd==='queue'){
    const p=await api('me/player/queue');
    const entries=p?.queue||[];total=entries.length;
    rows=entries.slice(offset,offset+3).map(track);more=entries.length>offset+3;
   }else if(cmd==='recent'||cmd==='dashboard'||cmd==='browse'){
    const p=await api('me/player/recently-played?limit=50');
    rows=p.items.slice(offset,offset+3).map(x=>track(x.track));
    more=p.items.length>offset+3;
   }else if(cmd==='liked'){
    const p=await api('me/tracks?'+params);total=p.total||0;
    rows=p.items.map(x=>track(x.track));more=!!p.next;
   }else if(cmd==='savedartists'){
    const saved=await api('me/albums?limit=50');
    const unique=new Map();
    for(const entry of saved.items||[]){
     for(const a of entry.album?.artists||[]){
      if(idOK(a?.id)&&!unique.has(a.id))unique.set(a.id,{type:'artist',id:a.id,title:a.name,subtitle:entry.album.name,images:entry.album.images});
     }
    }
    rows=[...unique.values()].slice(offset,offset+count);
    more=offset+count<unique.size;
   }else if(cmd==='albums'){
    const p=await api('me/albums?'+params);total=p.total||0;
    rows=p.items.map(({album:a})=>({type:'album',title:a?.name,id:a?.id,subtitle:a?.artists?.map(x=>x.name).join(', '),images:a?.images}));
    more=!!p.next;
   }else if(cmd==='album'&&idOK(arg)){
    const p=await api('albums/'+arg+'/tracks?'+params);
    rows=p.items.map(track);more=!!p.next;
   }else if(cmd==='devices'){
    const p=await api('me/player/devices');
    rows=p.devices.slice(offset,offset+3).map(d=>({type:'device',title:d.name,subtitle:[d.is_restricted?'Locked':d.is_active?'ON':'',d.type,d.supports_volume===false?'':Number.isInteger(d.volume_percent)?d.volume_percent+'%':''].filter(Boolean).join(' / '),device:d.is_restricted?'':d.id}));
    more=p.devices.length>offset+3;
   }else if(cmd==='home'){
    const p=await api('me/playlists?'+params);total=p.total||0;
    rows=p.items.map(x=>({type:'playlist',id:x?.id,title:x?.name||'Playlist',subtitle:x?.owner?.display_name,images:x?.images}));
    more=!!p.next;
   }else if(cmd==='list'&&idOK(arg)){
    const p=await api('playlists/'+arg+'/items?'+params);
    total=p.total||0;rows=p.items.map(x=>track(x?.item??x?.track));more=!!p.next;
   }else if(['search','artists','discs','mixes'].includes(cmd)&&arg.trim()){
    const type={search:'track',artists:'artist',discs:'album',mixes:'playlist'}[cmd];
    const p=(await api('search?type='+type+'&q='+encodeURIComponent(arg)+'&'+params))[type+'s'];
    total=p.total||0;rows=p.items.filter(Boolean).map(x=>type==='track'?track(x):{type,id:x.id,title:x.name,images:x.images,
     subtitle:type==='album'?x.artists?.map(a=>a.name).join(', '):type==='playlist'?x.owner?.display_name:x.genres?.join(', ')||'Spotify'});
    more=!!p.next;
   }else if(cmd==='discography'&&idOK(arg)){
    const p=await api('artists/'+arg+'/albums?include_groups=album,single&'+params);
    rows=p.items.map(x=>({type:'album',id:x.id,title:x.name,subtitle:[x.release_date?.slice(0,4),x.album_type,x.total_tracks&&x.total_tracks+' tracks'].filter(Boolean).join(' / '),images:x.images}));
    more=!!p.next;
   }else if(cmd==='profile'){
    const p=await api('me');
    const count=async path=>{
     try{const result=await api(path+'?limit=1');return Number.isInteger(result.total)?result.total:'-'}
     catch(e){if(e.status===403||e.status===404)return '-';throw e}
    };
    const [likes,lists]=await Promise.all([count('me/tracks'),count('me/playlists')]);
    rows=[{type:'user',id:p.id,title:p.display_name||p.id,subtitle:'Like '+likes+' / Playlist '+lists,images:p.images}];
   }else if(cmd==='me'){
    const p=await api('me');
    rows=[{type:'user',id:p.id,title:p.display_name||p.id,subtitle:'Profilo Spotify',images:p.images}];
   }else if(cmd==='now'||cmd==='player'){
    const p=await api('me/player');
    if(cmd==='player'){
     extra=Buffer.alloc(12);
     extra.writeUInt32LE(Math.max(0,p?.progress_ms||0),0);
     extra.writeUInt32LE(p?.item?.duration_ms||0,4);
     extra[8]=p?.is_playing?1:0;
     extra[9]=p?.device?.supports_volume===false?255:p?.device?.volume_percent??255;
     extra[10]=p?.shuffle_state?1:0;
     extra[11]=p?.repeat_state==='track'?2:p?.repeat_state==='context'?1:0;
    }
    if(p?.item)rows=[{...track(p.item),subtitle:(p.is_playing?'Play':'Pausa')+' / '+(p.device?.name||'Spotify')}];
   }else fail(400);
   const parts=await Promise.all(rows.slice(0,count).map(async r=>{
    const id=idOK(r.id)?r.id:'';
    const art=await cachedPicture(r.images,request);
    const qr=Buffer.alloc(41*41);
    if(r.id&&/^[\w.-]{1,48}$/.test(r.id)){
     const q=QRCode.create('https://open.spotify.com/'+r.type+'/'+r.id,{version:6,errorCorrectionLevel:'L'});
     qr.set(q.modules.data);
    }
    const meta=Buffer.alloc(128);
    meta.write(id,0);meta.write(clean(r.title,48)||'Spotify',23);meta.write(clean(r.subtitle,47),72);
    meta[120]=r.play&&id?1:0;meta[121]=art?1:0;meta[122]=qr[0];
    if(Number.isInteger(r.duration)&&r.duration>0&&r.duration<=86400000)meta.writeUInt32LE(r.duration,124);
    if(r.type==='device'&&/^[a-zA-Z0-9._:-]{1,96}$/.test(r.device||''))qr.write(r.device,0);
    return Buffer.concat([meta,art||Buffer.alloc(112*112*3),qr]);
   }));
   if(feed||walk){
    extra=Buffer.alloc(4);
    extra.writeUInt32LE(Math.min(10000000,Math.max(total,offset+parts.length+(more?1:0))));
   }
   return Buffer.concat([Buffer.from([83,feed||walk?54:53,parts.length,+more]),...parts,extra]);
  }finally{busy.delete(k)}
 }
 function validSession(k){
  if(!/^[A-Za-z0-9_-]{43}$/.test(k))return false;
  try{return !!load(k).access}catch{return false}
 }
 return {issue,expire,run,validSession};
}
// Bounded RAM-only cache of resized public Spotify CDN images.
const covers=new Map();
async function cachedPicture(images,request){
 if(!images?.length)return;
 const key=images.map(i=>i.url).join('|');
 const cached=covers.get(key);
 if(cached&&cached.until>Date.now())return cached.data;
 if(covers.size>=80)covers.delete(covers.keys().next().value);
 const entry={until:Date.now()+600000};
 entry.data=picture(images,request).then(data=>{
  if(data?.length===112*112*3)return data;
  if(covers.get(key)===entry)covers.delete(key);
 });
 covers.set(key,entry);
 return entry.data;
}
async function picture(images,request){
 try{
  const img=images?.slice().sort((a,b)=>Math.abs(a.width-160)-Math.abs(b.width-160))[0];
  const u=new URL(img.url);
  if(u.protocol!=='https:'||u.port||u.username||u.password||!/(^|\.)(scdn\.co|spotifycdn\.com)$/.test(u.hostname))return;
  const r=await request(u,{redirect:'error',signal:AbortSignal.timeout(3800)});
  if(!r.ok)return;
  let size=0;const chunks=[];
  for await(const data of r.body){size+=data.length;if(size>1500000)return;chunks.push(data)}
  return await sharp(Buffer.concat(chunks),{limitInputPixels:5000000}).resize(112,112,{fit:'contain',background:'#0e1416'}).removeAlpha().toColourspace('srgb').raw().toBuffer();
 }catch{return}
}
