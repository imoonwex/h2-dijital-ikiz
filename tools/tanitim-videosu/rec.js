// node rec.js <lang tr|en> <outDir> [maxSec]  — sayfayı ?record modunda kare kare kaydeder
const http=require("http"),fs=require("fs"),path=require("path"),{spawn}=require("child_process");
const ROOT="C:/Users/ilayda/Documents/h2-dijital-ikiz";
const LANG=process.argv[2]||"tr", OUT=process.argv[3], MAXS=+(process.argv[4]||30), FPS=30;
fs.mkdirSync(OUT,{recursive:true});
const types={".html":"text/html",".js":"text/javascript",".json":"application/json",".mp4":"video/mp4",".jpg":"image/jpeg",".png":"image/png",".svg":"image/svg+xml"};
const srv=http.createServer((q,r)=>{let u=decodeURIComponent(q.url.split("?")[0]);if(u==="/")u="/index.html";const f=path.join(ROOT,u);
 if(!fs.existsSync(f)||fs.statSync(f).isDirectory()){r.statusCode=404;return r.end();}r.writeHead(200,{"Content-Type":types[path.extname(f)]||"application/octet-stream"});fs.createReadStream(f).pipe(r);}).listen(8767);
const ch=spawn("C:/Program Files/Google/Chrome/Application/chrome.exe",["--headless=new","--hide-scrollbars","--remote-debugging-port=9334","--force-device-scale-factor=1","--user-data-dir="+path.join(OUT,"..","prof_"+LANG+"_"+Date.now()),"about:blank"]);
const sleep=ms=>new Promise(r=>setTimeout(r,ms));
const TXT={
 tr:{title:"Güneş-Hidrojen Dijital İkizi",sub:"Dr FuelCell® Professional uzak deney seti",chain:"ışık → güneş paneli → elektrolizör → H₂ deposu → yakıt hücresi → pervane",
  c1:"Işığı artırın: 16 kademe = 16 laboratuvar ölçüm grubu (0,5–2,0 A)",c2:"Panel: tip, sıcaklık ve açı – panel döndükçe ve ısındıkça akım düşer",
  c3:"Yakıt hücresi: seri ya da paralel bağlantı, motor ya da 0,3–100 Ω yük",c4:"⚡ Verim: enerjinin nereye gittiğini gösteren Sankey diyagramı ve adım adım hesap",
  c5:"📘 Konu anlatımı: 8 ders, video dersler, deney föyü ve 13 soruluk quiz",end1:"Tarayıcıda açın, kurulum gerekmez",end2:"📡 ESP32 ile canlı ölçüm · Türkçe / English · açık / koyu tema"},
 en:{title:"Solar Hydrogen Digital Twin",sub:"Dr FuelCell® Professional remote lab",chain:"light → solar panel → electrolyzer → H₂ storage → fuel cell → propeller",
  c1:"Raise the light: 16 levels = 16 lab measurement groups (0.5–2.0 A)",c2:"Panel: type, temperature and angle – turning or heating the panel lowers the current",
  c3:"Fuel cell: series or parallel, a motor or a 0.3–100 Ω load",c4:"⚡ Efficiency: a Sankey diagram of where the energy goes, with step-by-step maths",
  c5:"📘 Lessons: 8 lessons, video lessons, a worksheet and a 13-question quiz",end1:"Runs in the browser, nothing to install",end2:"📡 Live measurements with ESP32 · Türkçe / English · light / dark theme"}}[LANG];
const URLT="imoonwex.github.io/h2-dijital-ikiz";
// sahne sınırları (s)
const SC=[0,3.0,8.6,13.4,17.8,22.2,26.4,30];
(async()=>{let ws;for(let i=0;i<40;i++){try{const l=await (await fetch("http://127.0.0.1:9334/json")).json();const p=l.find(x=>x.type==="page");if(p){ws=new WebSocket(p.webSocketDebuggerUrl);break;}}catch(e){}await sleep(300);}
 await new Promise(r=>ws.onopen=r);let id=0;const pend={},logs=[];
 ws.onmessage=m=>{const d=JSON.parse(m.data);if(d.id&&pend[d.id]){pend[d.id](d);delete pend[d.id];}if(d.method==="Runtime.exceptionThrown")logs.push("EXC "+JSON.stringify(d.params.exceptionDetails).slice(0,400));};
 const cmd=(method,params={})=>new Promise(r=>{const i=++id;pend[i]=r;ws.send(JSON.stringify({id:i,method,params}));});
 const ev=async(expr)=>{const r=await cmd("Runtime.evaluate",{expression:expr,returnByValue:true,awaitPromise:true});if(r.result.exceptionDetails)throw new Error(expr.slice(0,80)+" → "+JSON.stringify(r.result.exceptionDetails).slice(0,300));return r.result.result.value;};
 await cmd("Runtime.enable");await cmd("Page.enable");
 await cmd("Emulation.setDeviceMetricsOverride",{width:1920,height:1080,deviceScaleFactor:1,mobile:false});
 await cmd("Emulation.setEmulatedMedia",{features:[{name:"prefers-color-scheme",value:"light"},{name:"prefers-reduced-motion",value:"no-preference"}]});
 await cmd("Page.navigate",{url:"http://localhost:8767/index.html?record"});await sleep(3500);
 await ev(`document.fonts.ready.then(()=>1)`);
 // hazırlık: dil, tema, başlangıç durumu, kaplamalar
 await ev(`(()=>{const q=s=>document.querySelector(s);
  q('#langSeg [data-lang="${LANG}"]').click(); q('#themeSeg [data-th="light"]').click();
  q('#speedSeg [data-speed="60"]').click(); __twin.setLevel(1); __twin.setAngle(0,true);
  window.scrollTo(0,0);
  const st=document.createElement('style');st.textContent=\`
   #vx-cap{position:fixed;left:0;right:0;bottom:0;height:86px;display:flex;align-items:center;justify-content:center;background:rgba(12,58,42,.93);color:#fff;font:600 31px "Barlow","Segoe UI",sans-serif;letter-spacing:.01em;z-index:99990;opacity:0;padding:0 40px;text-align:center}
   #vx-title{position:fixed;inset:0;z-index:99995;display:flex;flex-direction:column;align-items:center;justify-content:center;gap:18px;background:rgba(12,58,42,.86);backdrop-filter:blur(7px);color:#fff;opacity:0;text-align:center}
   #vx-title h1{margin:0;font:700 92px "Barlow Condensed","Arial Narrow",sans-serif;letter-spacing:.01em}
   #vx-title .s{font:500 36px "Barlow","Segoe UI",sans-serif;opacity:.95}
   #vx-title .c{font:500 28px "Barlow","Segoe UI",sans-serif;color:#bdf3d8}
   #vx-title .u{font:400 34px "Share Tech Mono",monospace;color:#ffc23d;margin-top:10px}
   #vx-title .bar{width:420px;height:5px;border-radius:3px;background:linear-gradient(90deg,#ffc23d,#4cc6ea)}
   #vx-ring{position:fixed;z-index:99980;border:5px solid #ffc23d;border-radius:14px;box-shadow:0 0 0 6px rgba(255,194,61,.28),0 0 26px rgba(255,194,61,.7);pointer-events:none;opacity:0}
   #vx-flash{position:fixed;inset:0;z-index:99998;background:#fff;opacity:0;pointer-events:none}\`;
  document.head.appendChild(st);
  const mk=(id,html)=>{const d=document.createElement('div');d.id=id;d.innerHTML=html||'';document.body.appendChild(d);return d;};
  mk('vx-cap');mk('vx-ring');mk('vx-flash');mk('vx-title');
  return 1;})()`);
 const titleHTML=(end)=>`<div class="bar"></div><h1>${TXT.title}</h1><div class="s">${end?TXT.end1:TXT.sub}</div><div class="c">${end?TXT.end2:TXT.chain}</div>${end?`<div class="u">${URLT}</div>`:""}<div class="bar"></div>`;
 await ev(`document.querySelector('#vx-title').innerHTML=${JSON.stringify(titleHTML(false))};1`);
 // olay listesi: [zaman, js, sesTürü]
 const E=[];const click=(t,sel)=>E.push([t,`(()=>{const e=document.querySelector(${JSON.stringify(sel)});RING=${JSON.stringify(sel)};RT=${t};e.click();})()`,"click"]);
 const js=(t,code,snd)=>E.push([t,code,snd||null]);
 // S1: ışık
 for(let k=0;k<15;k++) click(3.5+k*0.31,"#btnInc");
 // S2: panel
 click(9.2,'#angPre [data-a="45"]'); click(10.7,'#angBar [data-dt="5"]'); click(11.2,'#angBar [data-dt="5"]'); click(11.7,'#angBar [data-dt="5"]');
 js(13.4,`(()=>{__twin.setAngle(0,true);const m=document.querySelector('#angBar [data-dt="-5"]');m.click();m.click();m.click();})()`);
 // S3: yakıt hücresi (aşağı kaydır)
 js(13.4,`SCR={from:scrollY,to:150,t0:13.45,d:0.5}`);
 click(14.4,'#connSeg [data-conn="p"]'); 
 js(15.6,`(()=>{const s=document.querySelector('#loadSel');RING='#loadSel';RT=15.6;s.value=[...s.options].find(o=>o.value==='2')? '2' : s.options[2].value;s.dispatchEvent(new Event('change',{bubbles:true}));})()`,"click");
 click(16.6,'#connSeg [data-conn="s"]');
 js(17.0,`(()=>{const s=document.querySelector('#loadSel');s.value=s.options[0].value;s.dispatchEvent(new Event('change',{bubbles:true}));})()`);
 // S4: verim
 js(17.8,`(()=>{document.querySelector('#tb3').click();const b=document.querySelector('#effSub [data-sp="ov"]');if(b)b.click();window.scrollTo(0,document.querySelector('#tb6').getBoundingClientRect().top+scrollY-12);})()`);
 // S5: konu anlatımı, koyu tema
 js(22.2,`(()=>{document.querySelector('#themeSeg [data-th="dark"]').click();document.querySelector('#tb6').click();document.querySelector('[data-ls="3"]').click();window.scrollTo(0,document.querySelector('#tb6').getBoundingClientRect().top+scrollY-12);})()`);
 js(23.6,`(()=>{RING='.ls-toc .ls-vid';RT=23.6;})()`);
 js(24.9,`(()=>{RING='.ls-vlinks button';RT=24.9;})()`);
 E.sort((a,b)=>a[0]-b[0]);
 const sfx=[];for(const t of SC.slice(1,-1)) sfx.push([t-0.25,"whoosh"]);sfx.push([0.2,"chime"],[SC[6]+0.3,"chime"]);
 await ev(`window.RING=null;window.RT=-9;window.SCR=null;1`);
 const N=Math.round(MAXS*FPS);let ei=0;const t0=Date.now();
 const fl=(t)=>{for(const b of SC.slice(1,-1)){const d=Math.abs(t-b);if(d<0.25)return 0.75*(1-d/0.25);}return 0;};
 const capOf=(t)=>{const i=SC.findIndex((b,k)=>t>=b&&t<SC[k+1]);const txt=[null,TXT.c1,TXT.c2,TXT.c3,TXT.c4,TXT.c5,null][i];if(!txt)return["",0];const a=Math.min(1,(t-SC[i]-0.15)/0.3,(SC[i+1]-t-0.1)/0.3);return[txt,Math.max(0,a)];};
 for(let f=0;f<N;f++){const t=f/FPS;
  while(ei<E.length&&E[ei][0]<=t+1e-9){await ev(E[ei][1]);if(E[ei][2])sfx.push([E[ei][0],E[ei][2]]);ei++;}
  const [cap,ca]=capOf(t);
  const ti= t<SC[1] ? Math.min(1,(SC[1]-0.35-t)/0.35+1, 1) : t>=SC[6] ? Math.min(1,(t-SC[6])/0.4) : 0;
  const tia = t<SC[1] ? (t>SC[1]-0.4 ? (SC[1]-t)/0.4 : 1) : ti;
  if(f===Math.round(SC[6]*FPS)) await ev(`document.querySelector('#vx-title').innerHTML=${JSON.stringify(titleHTML(true))};1`);
  await ev(`(()=>{const t=${t};
   const c=document.querySelector('#vx-cap');c.textContent=${JSON.stringify(cap)};c.style.opacity=${ca.toFixed(3)};
   document.querySelector('#vx-title').style.opacity=${tia.toFixed(3)};
   document.querySelector('#vx-flash').style.opacity=${fl(t).toFixed(3)};
   if(SCR){const k=Math.min(1,Math.max(0,(t-SCR.t0)/SCR.d)),e=k<.5?2*k*k:1-Math.pow(-2*k+2,2)/2;window.scrollTo(0,SCR.from+(SCR.to-SCR.from)*e);if(k>=1)SCR=null;}
   const r=document.querySelector('#vx-ring');const age=t-RT;
   if(RING&&age>=0&&age<1.1){const e=document.querySelector(RING);if(e){const b=e.getBoundingClientRect();const p=8;r.style.left=(b.left-p)+'px';r.style.top=(b.top-p)+'px';r.style.width=(b.width+2*p)+'px';r.style.height=(b.height+2*p)+'px';r.style.opacity=(age<0.15?age/0.15:age>0.8?(1.1-age)/0.3:1).toFixed(3);}}
   else r.style.opacity=0;
   __twin.tick(${1/FPS});return 1;})()`);
  const s=await cmd("Page.captureScreenshot",{format:"jpeg",quality:92,optimizeForSpeed:true});
  fs.writeFileSync(path.join(OUT,String(f).padStart(4,"0")+".jpg"),Buffer.from(s.result.data,"base64"));
  if(f%60===0)process.stdout.write(`${(t).toFixed(0)}s `);
 }
 fs.writeFileSync(path.join(OUT,"sfx.json"),JSON.stringify(sfx));
 console.log("\nbitti",N,"kare",((Date.now()-t0)/1000).toFixed(0),"s", logs.length?"\n"+logs.join("\n"):"| sayfa hatasi yok");
 ch.kill();srv.close();process.exit(0);})().catch(e=>{console.error("HATA",e.message);ch.kill();process.exit(1);});
