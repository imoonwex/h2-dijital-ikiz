// node audio.js sfx.json out.wav [sec] — fon + geçiş/tıklama/çan sesleri (sentetik)
const fs=require("fs");const sfx=JSON.parse(fs.readFileSync(process.argv[2],"utf8"));const SEC=+(process.argv[4]||30),SR=44100,N=SEC*SR;
const L=new Float32Array(N),R=new Float32Array(N);
// fon: yumuşak akorlar (A–F#m–D–E), yavaş dalgalanma
const chords=[[220,277.2,329.6],[185,220,277.2],[146.8,185,220],[164.8,207.7,246.9]];
for(let i=0;i<N;i++){const t=i/SR,ci=Math.floor(t/3.75)%4,ch=chords[ci];let v=0;
 const lt=(t%3.75)/3.75, env=Math.min(1,lt*6)*Math.min(1,(1-lt)*6)*0.6+0.4;
 for(const f of ch){v+=Math.sin(2*Math.PI*f*t)*0.5+Math.sin(2*Math.PI*f*2*t+0.3)*0.12;}
 const fade=Math.min(1,t/1.2,(SEC-t)/2.0);v*=0.045*env*fade*(1+0.15*Math.sin(2*Math.PI*0.2*t));L[i]+=v;R[i]+=v*0.96;}
let seed=1;const rnd=()=>{seed=(seed*16807)%2147483647;return seed/2147483647*2-1;};
function add(t0,fn,dur,pan=0){const s=Math.floor(t0*SR);for(let k=0;k<dur*SR;k++){const i=s+k;if(i<0||i>=N)continue;const v=fn(k/SR);L[i]+=v*(1-pan);R[i]+=v*(1+pan);}}
for(const [t,kind] of sfx){
 if(kind==="whoosh"){let lp=0,lp2=0;add(t,(x)=>{const d=0.55,p=x/d,a=Math.sin(Math.PI*Math.min(1,p))**2;const c=0.02+0.25*p;const n=rnd();lp+=c*(n-lp);lp2+=c*(lp-lp2);return lp2*a*0.55;},0.6);}
 else if(kind==="click"){add(t,(x)=>Math.sin(2*Math.PI*1900*x)*Math.exp(-x*90)*0.22+Math.sin(2*Math.PI*950*x)*Math.exp(-x*60)*0.1,0.08);}
 else if(kind==="chime"){for(const [f,a,dl] of [[880,0.16,0],[1318.5,0.12,0.09],[1760,0.08,0.18]])add(t+dl,(x)=>Math.sin(2*Math.PI*f*x)*Math.exp(-x*2.2)*a*Math.min(1,x*200),2.2);}
}
let pk=0;for(let i=0;i<N;i++)pk=Math.max(pk,Math.abs(L[i]),Math.abs(R[i]));const g=pk>0.9?0.9/pk:1;
const b=Buffer.alloc(44+N*4);b.write("RIFF",0);b.writeUInt32LE(36+N*4,4);b.write("WAVEfmt ",8);b.writeUInt32LE(16,16);b.writeUInt16LE(1,20);b.writeUInt16LE(2,22);b.writeUInt32LE(SR,24);b.writeUInt32LE(SR*4,28);b.writeUInt16LE(4,32);b.writeUInt16LE(16,34);b.write("data",36);b.writeUInt32LE(N*4,40);
for(let i=0;i<N;i++){b.writeInt16LE(Math.round(Math.max(-1,Math.min(1,L[i]*g))*32767),44+i*4);b.writeInt16LE(Math.round(Math.max(-1,Math.min(1,R[i]*g))*32767),46+i*4);}
fs.writeFileSync(process.argv[3],b);console.log("ses tamam, tepe",pk.toFixed(2),"olaylar",sfx.length);
