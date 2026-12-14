import {playAudio} from './audio.mjs';
import {createServer} from 'node:http';
const sdk=process.argv.includes("--sdk");
const s=createServer((req,res)=>playAudio(res,null,null,sdk?"sdk":true,!sdk&&req.url==="/"?0:null,"test",req.url==="/"?16000:32000));
s.listen(0,'127.0.0.1',async()=>{
 const r=await fetch('http://127.0.0.1:'+s.address().port);
 const pcm=new Int16Array(await r.arrayBuffer());
 let peaks=0;
 for(let i=2;i<pcm.length;i+=2)if(pcm[i]>0&&pcm[i-2]<=0)peaks++;
 console.log('Audio test',r.status,pcm.length*2,'bytes',peaks,'cycles');
 if(sdk?r.status!==204:r.status!==200||peaks<600)process.exitCode=1;
 if(!sdk){
  const next=await fetch('http://127.0.0.1:'+s.address().port+'/second');
  const bytes=(await next.arrayBuffer()).byteLength;
  console.log('Second stream',bytes,next.headers.get('x-probe-reused'));
  if(bytes<96000||next.headers.get('x-probe-reused')!=='yes')process.exitCode=1;
 }
 s.close();
});
