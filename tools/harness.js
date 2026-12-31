// harness.js - REFERENCE CODE, not a stand-alone program.
//
// These are the functions that advanced the game frame by frame, sent keyboard events for the two
// characters and dragged the fairies, copied out of the running game page. They depend on objects that
// were set up inside that page and are not reproduced here:
//   g      the Phaser game object            S      a helper object (methods listed below)
//   w/WIN  the game window                   B      the page's Box2D library
//   PL     table of platform objects         G, NX, NY, R   constants of the fairy path grid
//   inside, segd   point-in-polygon and point-segment distance helpers
//   window.__Lv    the game's level-state constructor, window.__data  the data of Level 1
//
// A replay loads the level with window.__load(7), creates mkDirector(params, log) and then, for every
// tick, calls director.step(t), sets the keys from data/run_inputs.json and calls window.__T2().
// Parameters (director_params) are in data/run_inputs.json.
//
// This is tool-assisted play. Do not submit runs made this way anywhere as human runs.

// ---- page helpers -------------------------------------------------------------------------------
S.L = ()=>g.state.states.level;
S.ob = i=>Object.values(S.L().objects)[i];
S.fp = i=>{const f=S.L().fairies[i]; const p=f.body.data.GetPosition(), v=f.body.data.GetLinearVelocity(); return {x:-p.x*32,y:-p.y*32,vx:-v.x*32,vy:-v.y*32,f};};
S.ev = (wx,wy)=>{const L=S.L(), r=L.root, c=g.camera.scale; const W=WIN.innerWidth,H=WIN.innerHeight; let cx=(wx*r.scale.x+r.x+g.realWidth/2)*c.x, cy=(wy*r.scale.y+r.y+g.realHeight/2)*c.y; return {clientX:Math.max(1,Math.min(W-1,cx)), clientY:Math.max(1,Math.min(H-1,cy))};};
S.mouse = (type,wx,wy)=>window.__m(type,S.ev(wx,wy));
S.key = (who,k,on)=>{const c=who==='fb'?S.L().pers1:S.L().pers2; const n={l:'left',r:'right',u:'up'}[k]; if(c.cursors[n].isDown===on) return; const M={fb:{l:['ArrowLeft',37,'ArrowLeft'],r:['ArrowRight',39,'ArrowRight'],u:['ArrowUp',38,'ArrowUp']},wg:{l:['KeyA',65,'a'],r:['KeyD',68,'d'],u:['KeyW',87,'w']}}; window.__k(on?'keydown':'keyup',...M[who][k]);};
window.__mul = a=>()=>{a|=0;a=a+0x6D2B79F5|0;let t=Math.imul(a^a>>>15,1|a);t=t+Math.imul(t^t>>>7,61|t)^t;return((t^t>>>14)>>>0)/4294967296;};
window.__k = (type,code,keyCode,key)=>{const e=new w.KeyboardEvent(type,{key,code,keyCode,which:keyCode,bubbles:true,cancelable:true}); w.document.body.dispatchEvent(e);};
window.__m = (type,p)=>{const e=new w.MouseEvent(type,{clientX:p.clientX,clientY:p.clientY,button:0,buttons:type==='mouseup'?0:1,bubbles:true,cancelable:true}); w.document.getElementById('hammer').dispatchEvent(e);};
window.__T2 = ()=>{window.__T+=1000/60;const t=g.time;t.time=t.now=window.__T;t.elapsed=t.elapsedMS=1000/60;t.physicsElapsed=1/60;t.physicsElapsedMS=1000/60;g._paused=false;g.updateLogic(t.desiredFpsMult);};
window.__clean = ()=>{ w.$('#hammer').off('mousemove touchmove'); const ev=g.TouchManager.events||{}; Object.keys(ev).forEach(k=>ev[k]=[]); const a=g.sound._sounds; if(a.length>60) a.splice(30,a.length-60); [g.onPause,g.onResume].forEach(s=>{const b=s&&s._bindings; if(b&&b.length>6) b.splice(3,b.length-6);}); };
window.__load = async(seed=7)=>{g.raf.stop();const o=S.L();try{['fb','wg'].forEach(x=>['l','r','u'].forEach(k=>S.key(x,k,false)))}catch(e){}
 try{o.ui&&o.ui.clock&&o.ui.clock.destroy(true)}catch(e){}try{g.AdManager.unregisterTimedAdListener(o.showPauseMenu)}catch(e){}
 window.__clean();window.__T=1e7;g.time.time=g.time.now=1e7;
 const Lv=new window.__Lv();const orig=Lv.loadComplete;let created=0;
 Lv.loadComplete=function(){w.Math.random=window.__mul(seed);g.rnd.sow([seed]);window.__T=2e7;g.time.time=g.time.now=2e7;created++;return orig.apply(this,arguments);};
 g.state.add('level',Lv);g._paused=false;g.state.start('level',true,false,window.__data);
 const sleep=()=>new Promise(r=>setTimeout(r,4));const t0=performance.now();
 while(!(g.state.current==='level'&&S.L()===Lv&&Lv.loadCompleted&&Lv.pers1&&Lv.levelStarted)){window.__T2();await sleep();if(performance.now()-t0>15000)throw new Error('load timeout');}
 Lv.gameOver=()=>{Lv.__dead=true};g.sound.mute=true;Lv.camManager.camFreeze=false;g.physics.box2d.paused=false;window.__T=3e7;g.time.time=g.time.now=3e7;return created;};
window.__plats = ()=>{const o={};for(const [n,p] of Object.entries(PL)){const b=S.ob(p.ob).body.data;const cy=-b.GetPosition().y*32,vy=-b.GetLinearVelocity().y*32;o[n]={off:cy-(p.top+p.h/2),v:Math.abs(vy)<8?0:vy};}return o;};
window.__polys = ()=>{const gw=S.L().pers1.body.data.GetWorld();const skip=new Set([S.L().pers1.body.data,S.L().pers2.body.data]);const out=[];for(let b=gw.GetBodyList();b;b=b.GetNext()){if(skip.has(b))continue;for(let f=b.GetFixtureList();f;f=f.GetNext()){if(f.IsSensor())continue;const fl=f.GetFilterData();if(!((fl.categoryBits&257)&&(fl.maskBits&4112)))continue;const sh=f.GetShape();if(sh.GetType()!==2)continue;const cnt=sh.m_count??sh.m_vertexCount;const pts=[];for(let i=0;i<cnt;i++){const p=b.GetWorldPoint(sh.m_vertices[i],new B.b2Vec2(0,0));pts.push([-p.x*32,-p.y*32]);}out.push(pts);}}return out;};
window.__gridRaw = (r=R)=>{const bl=new Uint8Array(NX*NY);for(const P of window.__polys()){const xs=P.map(p=>p[0]),ys=P.map(p=>p[1]);const x0=Math.max(0,Math.floor((Math.min(...xs)-r)/G)),x1=Math.min(NX-1,Math.ceil((Math.max(...xs)+r)/G)),y0=Math.max(0,Math.floor((Math.min(...ys)-r)/G)),y1=Math.min(NY-1,Math.ceil((Math.max(...ys)+r)/G));for(let i=x0;i<=x1;i++)for(let j=y0;j<=y1;j++){const px=i*G,py=j*G;if(bl[j*NX+i])continue;if(inside(px,py,P)){bl[j*NX+i]=1;continue;}for(let k=0;k<P.length;k++)if(segd(px,py,P[k],P[(k+1)%P.length])<r){bl[j*NX+i]=1;break;}}}return bl;};
window.__grid = r=>{const bl=window.__gridRaw(r);const goal=window.__avoidGoal;for(const [x,y] of [[784,501],[928,213],[96,213],[896,875]]){if(goal&&Math.hypot(goal[0]-x,goal[1]-y)<60)continue;for(let i=0;i<NX;i++)for(let j=0;j<NY;j++)if(Math.hypot(i*G-x,j*G-y)<72)bl[j*NX+i]=1;}return bl;};
window.__pathRaw = (from,to,r=R)=>{const bl=window.__grid(r);const cell=p=>{let bi=Math.round(p[0]/G),bj=Math.round(p[1]/G);if(!bl[bj*NX+bi])return bj*NX+bi;let best=-1,bd=1e9;for(let di=-8;di<=8;di++)for(let dj=-8;dj<=8;dj++){const i=bi+di,j=bj+dj;if(i<0||j<0||i>=NX||j>=NY||bl[j*NX+i])continue;const d=Math.hypot(i*G-p[0],j*G-p[1]);if(d<bd){bd=d;best=j*NX+i;}}return best;};
 const s=cell(from),t=cell(to);const g=new Float64Array(NX*NY).fill(1e18),par=new Int32Array(NX*NY).fill(-1),open=[[0,s]];g[s]=0;const h=c=>Math.hypot(c%NX-t%NX,(c/NX|0)-(t/NX|0));
 while(open.length){let bi=0;for(let k=1;k<open.length;k++)if(open[k][0]<open[bi][0])bi=k;const c=open[bi][1];open[bi]=open[open.length-1];open.pop();if(c===t)break;const ci=c%NX,cj=c/NX|0;for(let di=-1;di<=1;di++)for(let dj=-1;dj<=1;dj++){if(!di&&!dj)continue;const i=ci+di,j=cj+dj;if(i<0||j<0||i>=NX||j>=NY||bl[j*NX+i])continue;if(di&&dj&&(bl[cj*NX+i]||bl[j*NX+ci]))continue;const n=j*NX+i,v=g[c]+Math.hypot(di,dj);if(v<g[n]){g[n]=v;par[n]=c;open.push([v+h(n),n]);}}}
 if(par[t]<0&&s!==t)return null;const raw=[];for(let c=t;c>=0;c=par[c]){raw.push([(c%NX)*G,(c/NX|0)*G]);if(c===s)break;}raw.reverse();
 const los=(a,b)=>{const n=Math.ceil(Math.hypot(b[0]-a[0],b[1]-a[1])/4);for(let k=0;k<=n;k++){const x=a[0]+(b[0]-a[0])*k/n,y=a[1]+(b[1]-a[1])*k/n;if(bl[Math.round(y/G)*NX+Math.round(x/G)])return false;}return true;};
 const out=[raw[0]];let i=0;while(i<raw.length-1){let j=raw.length-1;while(j>i+1&&!los(raw[i],raw[j]))j--;out.push(raw[j]);i=j;}return out.slice(1);};
window.__path = (a,b,r)=>{window.__avoidGoal=b;return window.__pathRaw(a,b,r);};
window.__steer = (i,o)=>{const p=S.fp(i);const pts=o.pts;while(pts.length>1&&Math.hypot(pts[0][0]-p.x,pts[0][1]-p.y)<(o.sw??28))pts.shift();const [tx,ty]=pts[0];const K=o.K??4,D=o.D??0.3;let mx=p.x+K*(tx-p.x)-D*p.vx,my=p.y+K*(ty-p.y)-D*p.vy;S.mouse('mousemove',Math.max(8,Math.min(1016,mx)),Math.max(100,Math.min(1040,my)));return pts.length===1&&Math.hypot(tx-p.x,ty-p.y)<(o.sw??28);};
window.__grab = i=>{window.__g.stage.updateTransform();window.__gr0(i);};
window.__gr0 = i=>{const p=S.fp(i);S.mouse('mousedown',p.x,p.y);};
window.__drop = i=>{const p=S.fp(i);S.mouse('mouseup',p.x,p.y);};
window.__cup = i=>!!S.ob(i).state;

// ---- reading the character state --------------------------------------------------------------
const real = who=>{const c=who==='fb'?S.L().pers1:S.L().pers2;const b=c.body.data,p=b.GetPosition(),v=b.GetLinearVelocity();const gate=S.ob(12).body.data;let n=0,nx=0,ny=-2;
 for(let e=b.GetContactList();e;e=e.next){const ct=e.contact;if(!ct.IsTouching())continue;const fa=ct.GetFixtureA(),fb=ct.GetFixtureB();if(fa!==c.feetSensor&&fb!==c.feetSensor)continue;if(fa.GetBody()===gate||fb.GetBody()===gate)continue;if(fa.IsSensor()||fb.IsSensor())continue;const m=ct.GetManifold();if(!(m.localNormal.x||m.localNormal.y))continue;n++;if(m.localNormal.y>ny){ny=m.localNormal.y;nx=m.localNormal.x;}}
 return{x:-p.x*32,y:-p.y*32,vx:-v.x*32,vy:-v.y*32,run:c.currentRunForce,lock:!!c.prohibitJump,n,nx:n?nx:0,ny:n?ny:0};};

// ---- fairy director ---------------------------------------------------------------------------
const mkDirector = (P,log)=>{const S=window.__S;let phase='gate',o=null,held=null;const ev=(t,m)=>log.push(t+' '+m);
 const grab=i=>{window.__grab(i);held=i;},drop=()=>{if(held!==null){window.__drop(held);held=null;}};
 const way=(pts,extra={})=>{o={pts:pts.map(a=>a.slice()),...extra};};const nav=(i,goal,extra)=>{const p=S.fp(i);way(window.__path([p.x,p.y],goal)||[goal],extra);};
 let prev={};
 return {step(t){
  for(const c of [11,1,3,2]){const s=!!S.ob(c).state;if(s!==!!prev[c]){ev(t,'cup'+c+(s?' on':' off'));prev[c]=s;}}
  if(phase==='gate'){if(t===0){grab(0);nav(0,[896,880],{K:4,D:0.12});}if(held===0){window.__steer(0,o);if(S.ob(11).state){drop();phase='lever0';}}}
  else if(phase==='lever0'){if(held===null){grab(1);nav(1,P.levHover,{K:4,D:0.3,sw:28});}window.__steer(1,o);if(t>=P.levDash){phase='lever';way([P.levEnd],{K:12,D:0.1});}}
  else if(phase==='lever'){window.__steer(1,o);if(window.__cup(13)){phase='lift0';way(P.liftPath,{K:4,D:0.3,sw:36});}}
  else if(phase==='lift0'){window.__steer(1,o);if(t>=P.liftDash){phase='lift';way(P.liftIn,{K:8,D:0.15,sw:28});}}
  else if(phase==='lift'){if(held===1){window.__steer(1,o);if(S.ob(1).state)drop();}if(t>=P.liftLeave){phase='red0';if(held===null)grab(1);nav(1,P.redHover,{K:P.r0K??6,D:P.r0D??0.2});}}
  else if(phase==='red0'){window.__steer(1,o);if(t>=P.redDash){phase='red';way(P.redIn,{K:8,D:0.15});}}
  else if(phase==='red'){if(held===1){window.__steer(1,o);if(S.ob(3).state)drop();}if(t>=P.redLeave){phase='blue0';if(held===null)grab(1);nav(1,P.blueHover,{K:P.bK??7,D:P.bD??0.1,sw:40});}}
  else if(phase==='blue0'){window.__steer(1,o);if(t>=P.blueDash){phase='blue';way(P.blueIn,{K:8,D:0.15});}}
  else if(phase==='blue'){if(held===1){window.__steer(1,o);if(S.ob(2).state)drop();}if(t>=P.blueLeave){phase='end';if(held===null)grab(1);way([P.blueAway],{K:8,D:0.15});}}
  else if(phase==='end'){if(held===1){window.__steer(1,o);if(!S.ob(2).state)drop();}}
 }};};

