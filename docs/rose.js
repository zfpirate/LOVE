// Japanese strokes from KanjiVG (c) Ulrich Apel, CC BY-SA 3.0
const japaneseGlyphs = {"AI":{"adv":1,"strokes":[[[0.545,0.08],[0.54,0.091],[0.531,0.1],[0.499,0.119],[0.45,0.14],[0.387,0.162],[0.317,0.182]],[[0.295,0.214],[0.341,0.248],[0.371,0.287]],[[0.442,0.205],[0.484,0.236],[0.512,0.271]],[[0.696,0.169],[0.695,0.179],[0.69,0.188],[0.664,0.217],[0.624,0.252],[0.571,0.289]],[[0.165,0.351],[0.16,0.395],[0.15,0.445],[0.14,0.48]],[[0.168,0.364],[0.236,0.356],[0.311,0.347],[0.393,0.338],[0.477,0.328],[0.563,0.318],[0.646,0.31],[0.726,0.303],[0.799,0.299],[0.85,0.304],[0.861,0.32],[0.846,0.343],[0.819,0.366],[0.792,0.384]],[[0.271,0.43],[0.261,0.475],[0.239,0.527]],[[0.365,0.414],[0.395,0.452],[0.43,0.482],[0.474,0.504],[0.528,0.519],[0.598,0.526],[0.686,0.525],[0.725,0.51],[0.708,0.483]],[[0.487,0.392],[0.515,0.425],[0.539,0.421]],[[0.669,0.373],[0.709,0.401],[0.743,0.442]],[[0.383,0.555],[0.383,0.57],[0.379,0.584],[0.358,0.622],[0.324,0.667],[0.277,0.713],[0.221,0.755]],[[0.391,0.623],[0.403,0.623],[0.42,0.622],[0.476,0.615],[0.534,0.603],[0.594,0.589],[0.628,0.595],[0.624,0.628],[0.6,0.66],[0.565,0.699],[0.519,0.742],[0.463,0.785],[0.4,0.827],[0.331,0.865],[0.257,0.895],[0.179,0.915]],[[0.359,0.672],[0.396,0.684],[0.442,0.705],[0.492,0.733],[0.545,0.765],[0.598,0.797],[0.648,0.828],[0.693,0.854],[0.741,0.877],[0.792,0.89]]]},"SHI":{"adv":1,"strokes":[[[0.359,0.161],[0.367,0.206],[0.362,0.255],[0.354,0.316],[0.347,0.377],[0.341,0.437],[0.338,0.497],[0.336,0.555],[0.335,0.613],[0.343,0.697],[0.367,0.761],[0.405,0.805],[0.455,0.831],[0.517,0.84],[0.588,0.832],[0.667,0.809],[0.752,0.772]]]},"TE":{"adv":1,"strokes":[[[0.188,0.242],[0.219,0.256],[0.263,0.255],[0.333,0.243],[0.397,0.233],[0.454,0.224],[0.508,0.215],[0.56,0.207],[0.612,0.198],[0.666,0.188],[0.722,0.178],[0.787,0.168],[0.81,0.168],[0.79,0.177],[0.726,0.19],[0.665,0.207],[0.608,0.233],[0.556,0.268],[0.509,0.31],[0.471,0.359],[0.441,0.414],[0.423,0.473],[0.416,0.536],[0.423,0.601],[0.444,0.658],[0.476,0.706],[0.518,0.745],[0.567,0.775],[0.621,0.796],[0.679,0.809],[0.739,0.813]]]},"RU":{"adv":1,"strokes":[[[0.315,0.187],[0.346,0.202],[0.393,0.201],[0.433,0.19],[0.482,0.176],[0.536,0.158],[0.577,0.151],[0.591,0.165],[0.576,0.197],[0.557,0.223],[0.527,0.262],[0.49,0.31],[0.447,0.363],[0.403,0.417],[0.36,0.467],[0.322,0.509],[0.28,0.552],[0.254,0.578],[0.249,0.587],[0.272,0.574],[0.329,0.539],[0.387,0.51],[0.451,0.489],[0.516,0.48],[0.58,0.483],[0.636,0.502],[0.682,0.536],[0.712,0.589],[0.723,0.662],[0.707,0.731],[0.664,0.782],[0.604,0.818],[0.536,0.838],[0.467,0.843],[0.407,0.835],[0.364,0.812],[0.348,0.778],[0.361,0.736],[0.393,0.714],[0.438,0.708],[0.488,0.718],[0.535,0.741],[0.572,0.774]]]}};
// Geometry and timing adapted from main.cpp.
// Japanese strokes from KanjiVG (c) Ulrich Apel, CC BY-SA 3.0
// https://kanjivg.tagaini.net/  https://creativecommons.org/licenses/by-sa/3.0/
const canvas = document.querySelector('#rose');
const ctx = canvas.getContext('2d');
const reduced = matchMedia('(prefers-reduced-motion: reduce)');
const TAU = Math.PI * 2;
const FLOWER_START = 2.2, FLOWER_OPEN_DURATION = 7;
const clamp = x => Math.max(0, Math.min(1, x));
const smooth = (a,b,x) => { const t = clamp((x-a)/(b-a)); return t*t*(3-2*t); };
const progress = (t,a,b) => clamp((t-a)/b);
const sin = Math.sin, cos = Math.cos;
const latin = {
  I: [.32, [[[.16,0],[.16,1]],[[.04,0],[.28,0]],[[.04,1],[.28,1]]]],
  L: [.72, [[[0,0],[0,1],[.52,1]]]],
  O: [.84, [Array.from({length:15},(_,i)=>[.34+.34*cos(TAU*i/14),.5+.5*sin(TAU*i/14)])]],
  V: [.86, [[[0,0],[.36,1],[.72,0]]]],
  E: [.74, [[[.54,0],[0,0],[0,1],[.54,1]],[[0,.5],[.42,.5]]]],
  Y: [.86, [[[0,0],[.36,.52],[.72,0]],[[.36,.52],[.36,1]]]],
  U: [.82, [[[0,0],...Array.from({length:9},(_,i)=>[.34+.34*cos(Math.PI-Math.PI*i/8),.7+.3*sin(Math.PI-Math.PI*i/8)]),[.68,0]]]],
  ' ': [.42, []]
};
function phrase(glyphs) {
  let width=0, segments=0;
  for (const g of glyphs) {
    g.offset=width; width+=g.adv;
    g.segments=g.strokes.reduce((n,s)=>n+s.length-1,0); segments+=g.segments;
  }
  return {glyphs,width,segments};
}
const en = phrase(Array.from('I LOVE YOU', c=>({adv:latin[c][0],strokes:latin[c][1]})));
const ja = phrase(['AI','SHI','TE','RU'].map(k=>({...japaneseGlyphs[k]})));
const colors = {dark:'#700528', deep:'#a81148', light:'#d33b70', blue:'#177136', bright:'#43c163', backgroundBlue:'#2874cd', bg:'#100b12'};
const palettes = [
  {blue:'#103496', bright:'#2874cd', backgroundBlue:'#2874cd'},
  {blue:'#177136', bright:'#43c163', backgroundBlue:'#43c163'},
  {blue:'#177136', bright:'#43c163', backgroundBlue:'#2874cd'}
];
let animationStyle=0;
const flowerStart=()=>animationStyle===1?0:FLOWER_START;
const flowerDuration=()=>animationStyle===1?4:FLOWER_OPEN_DURATION;
function path(points) {
  const len=[0];
  for(let i=1;i<points.length;i++) len.push(len[i-1]+Math.hypot(points[i][0]-points[i-1][0],points[i][1]-points[i-1][1]));
  return {points,len,total:len[len.length-1]};
}
function at(p,d) {
  let lo=1, hi=p.len.length-1;
  while(lo<hi) { const mid=(lo+hi)>>1; if(p.len[mid]<d) lo=mid+1; else hi=mid; }
  const a=p.points[lo-1], b=p.points[lo], l=Math.max(.0001,p.len[lo]-p.len[lo-1]);
  const f=(d-p.len[lo-1])/l;
  return [a[0]+(b[0]-a[0])*f,a[1]+(b[1]-a[1])*f,-(b[1]-a[1])/l,(b[0]-a[0])/l];
}
function shape(sc,poly,draw) {
  const box=[Infinity,Infinity,-Infinity,-Infinity];
  for(const [x,y] of poly) { box[0]=Math.min(box[0],x); box[1]=Math.min(box[1],y); box[2]=Math.max(box[2],x); box[3]=Math.max(box[3],y); }
  sc.shapes.push({poly,box,draw}); return sc.shapes.length-1;
}
function cover(sc,x,y,index) {
  let result=0;
  for(let i=index+1;i<sc.shapes.length;i++) {
    const {poly,box,draw}=sc.shapes[i];
    if(draw<=result || x<box[0] || y<box[1] || x>box[2] || y>box[3]) continue;
    let inside=false;
    for(let a=0,b=poly.length-1;a<poly.length;b=a++) {
      const p=poly[a], q=poly[b];
      if((p[1]>y)!==(q[1]>y) && x<(q[0]-p[0])*(y-p[1])/(q[1]-p[1])+p[0]) inside=!inside;
    }
    if(inside) result=draw;
    if(result>=1) break;
  }
  return result;
}
function along(sc,ph,line,flip,h,color,index,start,spread,t,alpha=1) {
  if(line.length<2) return;
  const full=path(line), L=full.total, W=ph.width*h, gap=.6*h;
  if(L<.45*W) return;
  const count=Math.max(1,Math.floor((L+gap)/(W+gap)));
  const wl=(L-gap*(count-1))/count, size=Math.min(h,1.15*wl/ph.width);
  for(let m=0;m<count;m++) {
    const reveal=progress(t,start+spread*m/count,.6);
    if(reveal<=0) continue;
    const pts=Array.from({length:11},(_,k)=>at(full,m*(wl+gap)+wl*k/10).slice(0,2));
    if(flip) pts.reverse();
    sc.words.push({ph,p:path(pts),size,color,index,reveal,alpha});
  }
}
function stemPoint(s,t) {
  return [38*sin(s*3+.5)*s+6*sin(t*.8+s*2)*s,120+440*s];
}
function leaf(sc,base,a0,length,halfW,bend,h,start,t,synchronized=false) {
  const N=28, axis=[base], normals=[];
  for(let i=0;i<=N;i++) {
    const a=a0+bend*i/N;
    normals.push([-sin(a),cos(a)]);
    if(i<N) axis.push([axis[i][0]+cos(a)*length/N,axis[i][1]+sin(a)*length/N]);
  }
  const width=i=>halfW*Math.pow(Math.max(0,sin(Math.PI*Math.pow(i/N,.8))),.75);
  const side=(i,v)=>[axis[i][0]+normals[i][0]*v,axis[i][1]+normals[i][1]*v];
  const poly=[];
  for(let i=0;i<=N;i++) poly.push(side(i,width(i)));
  for(let i=N;i>=0;i--) poly.push(side(i,-width(i)));
  const index=shape(sc,poly,progress(t,start,synchronized?1.8:1.2)), flip=cos(a0)<0;
  const spread=synchronized?1.6:1.5;
  for(const v of [-.9,.9]) {
    const line=[]; for(let i=1;i<N;i++) line.push(side(i,v*width(i)));
    along(sc,ja,line,flip,h,colors.blue,index,start,spread,t);
  }
  const spacing=1.25*h, max=Math.floor(halfW/spacing);
  for(let r=-max;r<=max;r++) {
    const line=[];
    for(let i=0;i<=N;i++) if(width(i)*.9-1.1*h>=Math.abs(r*spacing)) line.push(side(i,r*spacing));
    along(sc,ja,line,flip,h,colors.bright,index,start+(synchronized?0:.3),spread,t);
  }
}
function build(sc,t) {
  const bloom=progress(t,flowerStart(),flowerDuration()), breath=1+.012*sin(t*1.3);
  const poly=[];
  for(let i=0;i<=30;i++) { const s=i/30,p=stemPoint(s,t); poly.push([p[0]+17-4*s,p[1]]); }
  for(let i=30;i>=0;i--) { const s=i/30,p=stemPoint(s,t); poly.push([p[0]-17+4*s,p[1]]); }
  const stem=shape(sc,poly,progress(t,0,1.8));
  for(let col=-1;col<=1;col++) {
    const line=[];
    for(let i=30;i>=0;i--) { const s=i/30,p=stemPoint(s,t); line.push([p[0]+col*.72*(17-4*s),p[1]]); }
    along(sc,ja,line,false,7,col===0?colors.bright:colors.blue,stem,0,1.6,t);
  }
  const leaves=[[.4,-.21,215,44,.8],[.62,3.35,190,40,-.8],[.84,-.14,130,30,.7]];
  leaves.forEach(([s,a,l,w,b],i)=>leaf(sc,stemPoint(s,t),a+.04*sin(t*.9+i),l,w,b,8,0,t,true));
  const outer=272*(.4+.6*smooth(.18,.96,bloom))*breath;
  [45,67.5,90,112.5,135].forEach((deg,i)=>{
    const a=deg*Math.PI/180, l=outer*.55;
    leaf(sc,[cos(a)*outer*.6,sin(a)*outer*.6],a,l,.17*l,deg<85?-.55:deg>95?.55:0,6,flowerStart(),t,true);
  });
  const counts=[10,8,7,6,5,4], tips=[272,226,184,146,110,78], sizes=[6.9,6.7,6.4,6,5.6,5.2];
  for(let r=0;r<6;r++) {
    const n=counts[r], open=smooth(0,.78,bloom);
    const Te=tips[r]*(.4+.6*open)*breath, b=.12*Te, span=Te-b;
    const hw=Math.min(1.22*Math.PI*(b+span*.62)/n,.62*Te)*(.62+.38*open), h=.9*sizes[r];
    for(let j=0;j<n;j++) {
      const theta0=.31+.57*r+TAU*j/n+t*.12, theta=theta0+.012*sin(t*.7+j*1.9+r);
      const d=[cos(theta),sin(theta)], nr=[-d[1],d[0]];
      const center=u=>[d[0]*(b+span*u)+nr[0]*.1*Te*u*u,d[1]*(b+span*u)+nr[1]*.1*Te*u*u];
      const edge=(u,v)=>{
        const c=center(u), w=v*hw*Math.pow(Math.max(0,sin(Math.PI*Math.pow(clamp(u),.75))),.55)*(1+.1*v);
        return [c[0]+nr[0]*w,c[1]+nr[1]*w];
      };
      const poly=[], K=16;
      for(let q=0;q<=K;q++) poly.push(edge(.5-.5*cos(Math.PI*q/K),-1));
      for(let q=K-1;q>=1;q--) poly.push(edge(.5-.5*cos(Math.PI*q/K),1));
      const start=flowerStart()+(animationStyle===2?1.25*r+.09*j:0), index=shape(sc,poly,progress(t,start,5.5)), rim=[];
      for(let q=2;q<=2*K-2;q++) {
        const first=q<=K;
        rim.push(edge(.5-.5*cos(Math.PI*(first?q:2*K-q)/K),first?-.9:.9));
      }
      const flip=sin(theta0)>0;
      along(sc,en,rim,flip,h,colors.dark,index,start,5.5,t);
      for(let s=.2*span;s<.9*span;s+=1.25*h) {
        const u=s/span, half=hw*Math.pow(Math.max(0,sin(Math.PI*Math.pow(u,.75))),.55)*.9-1.1*h;
        if(half<=0) continue;
        const c=center(u), R=Math.max(1,Math.hypot(...c)), phi=Math.atan2(c[1],c[0]), arc=[];
        for(let q=0;q<=8;q++) { const a=phi+half*(q/4-1)/R; arc.push([R*cos(a),R*sin(a)]); }
        along(sc,en,arc,flip,h,r%2===0?colors.deep:colors.light,index,start,5.5,t);
      }
    }
  }
  const appear=progress(t,16,3);
  if(appear>0) for(let i=0;i<24;i++) {
    const fr=(i*.6180339)%1, life=((t-16)*(.05+.04*fr)+i*.291)%1;
    const x=((i*.7548777)%1*2-1)*460+40*sin(t*.8+i), y=-360+life*960;
    const spin=.6*sin(t*(.6+fr)+i), line=[];
    for(let q=0;q<=8;q++) { const a=spin-2.2+1.3*q/8; line.push([x+38*cos(a),y+38*sin(a)]); }
    along(sc,en,line,false,6.5,colors.deep,sc.shapes.length-1,16,0,t,appear);
  }
}
function compileWords(sc) {
  const batches=new Map();
  for(const w of sc.words) {
    const ph=w.ph, sx=w.p.total/ph.width;
    let left=w.reveal*ph.segments;
    for(const g of ph.glyphs) {
      if(left<=0) break;
      if(!g.segments) continue;
      const mid=at(w.p,(g.offset+.45*g.adv)*sx);
      const hidden=cover(sc,mid[0],mid[1],w.index);
      const alpha=Math.round((1-hidden)*w.alpha*8)/8;
      if(alpha<=0) { left-=g.segments; continue; }
      const key=w.color+'|'+alpha;
      let batch=batches.get(key);
      if(!batch) { batch=new Path2D(); batches.set(key,batch); }
      // Map each small glyph to the tangent of its baseline.
      const tx=mid[3], ty=-mid[2];
      function project(x,y) {
        const dx=(x-.45*g.adv)*sx, dy=(y-.5)*w.size;
        return [mid[0]+tx*dx+mid[2]*dy,mid[1]+ty*dx+mid[3]*dy];
      }
      for(const stroke of g.strokes) {
        if(left<=0) break;
        const first=project(stroke[0][0],stroke[0][1]);
        batch.moveTo(first[0],first[1]);
        for(let i=1;i<stroke.length && left>0;i++) {
          const a=stroke[i-1], b=stroke[i], k=Math.min(1,left);
          left-=1;
          const p=project(a[0]+(b[0]-a[0])*k,a[1]+(b[1]-a[1])*k);
          batch.lineTo(p[0],p[1]);
        }
      }
    }
  }
  return batches;
}
function paintBatches(batches) {
  for(const [key,batch] of batches) {
    const [color,alpha]=key.split('|');
    ctx.strokeStyle=color; ctx.globalAlpha=Number(alpha); ctx.stroke(batch);
  }
  ctx.globalAlpha=1;
}
// Cache the rotating background as vector paths.
const backgroundRings=[];
function prepareBackground() {
  let ring=0;
  for(let R=315;R<900;R+=34,ring++) {
    const japanese=ring%2===1, sc={shapes:[],words:[]};
    for(let a=0;a<12;a++) {
      const line=[];
      for(let q=0;q<=10;q++) {
        const ang=TAU*(a+.95*q/10)/12;
        line.push([R*cos(ang),R*sin(ang)]);
      }
      along(sc,japanese?ja:en,line,sin(TAU*(a+.5)/12)>0,10,
        japanese?colors.backgroundBlue:colors.light,-1,0,0,20);
    }
    backgroundRings.push({batches:compileWords(sc),direction:japanese?-1:1,start:.15*ring});
  }
}
function drawBackground(t) {
  if(!backgroundRings.length) prepareBackground();
  for(const ring of backgroundRings) {
    const opacity=progress(t,ring.start,1.5);
    if(!opacity) continue;
    ctx.save(); ctx.rotate(reduced.matches ? 0 : t*.012*ring.direction);
    for(const [key,batch] of ring.batches) {
      const [color,alpha]=key.split('|');
      ctx.strokeStyle=color; ctx.globalAlpha=Number(alpha)*.45*opacity; ctx.stroke(batch);
    }
    ctx.restore();
  }
}

let time=0, last=0, frame=0, paused=false, zoom=1, panX=0, panY=0;
let viewWidth=0, viewHeight=0, ratio=1;
const stars=Array.from({length:110},(_,i)=>[((i+1)*.6180339)%1,((i+1)*.7548777)%1]);
function resize() {
  const rect=canvas.getBoundingClientRect();
  viewWidth=rect.width; viewHeight=rect.height;
  ratio=Math.min(devicePixelRatio||1,2);
  canvas.width=Math.round(viewWidth*ratio);
  canvas.height=Math.round(viewHeight*ratio);
  render();
}
function render() {
  if(!viewWidth || !viewHeight) return;
  ctx.setTransform(ratio,0,0,ratio,0,0);
  ctx.fillStyle=colors.bg; ctx.fillRect(0,0,viewWidth,viewHeight);
  ctx.fillStyle='#fff';
  stars.forEach(([x,y],i)=>{
    ctx.globalAlpha=reduced.matches ? .7 : .6+.4*(.5+.5*sin(time*2+i*2.4));
    ctx.beginPath(); ctx.arc(x*viewWidth,y*viewHeight,i%9===0? .9:.5,0,TAU); ctx.fill();
  });
  ctx.globalAlpha=1;
  const scale=Math.min(viewWidth,viewHeight)/1000*zoom;
  ctx.save();
  ctx.translate(viewWidth*.5,viewHeight*.36);
  ctx.scale(scale,scale); ctx.translate(panX,panY);
  ctx.lineWidth=scale>1.04?1.25:Math.max(1,.62/scale);
  drawBackground(time);
  const sc={shapes:[],words:[]};
  build(sc,time);
  // Hide the background behind each silhouette, as in the desktop version.
  ctx.fillStyle=colors.bg;
  for(const s of sc.shapes) {
    if(!s.draw) continue;
    ctx.globalAlpha=s.draw;
    ctx.beginPath(); ctx.moveTo(s.poly[0][0],s.poly[0][1]);
    for(let i=1;i<s.poly.length;i++) ctx.lineTo(s.poly[i][0],s.poly[i][1]);
    ctx.closePath(); ctx.fill();
  }
  ctx.globalAlpha=1;
  paintBatches(compileWords(sc));
  ctx.restore();
}
function tick(timestamp) {
  frame=0;
  if(paused) return;
  // Limit the expensive geometry calculation while keeping input available.
  if(!last || timestamp-last>=66) {
    if(last) time+=Math.min((timestamp-last)/1000,.25)*1.35;
    last=timestamp; render();
  }
  if(reduced.matches && time>=20) return;
  frame=requestAnimationFrame(tick);
}
function schedule() {
  if(frame) cancelAnimationFrame(frame);
  frame=0; last=0;
  if(!paused && !(reduced.matches && time>=20)) frame=requestAnimationFrame(tick);
}
function replay() {
  time=0; paused=false; zoom=1; panX=0; panY=0;
  pauseButton.textContent='Pause';
  render(); schedule();
}
document.querySelector('#replay').addEventListener('click',replay);
const pauseButton=document.querySelector('#pause');
function togglePause() {
  paused=!paused;
  if(!paused && reduced.matches && time>=20) time=0;
  pauseButton.textContent=paused?'Reprendre':'Pause';
  schedule();
}
pauseButton.addEventListener('click',togglePause);
document.querySelector('#replay').addEventListener('click',()=>{ pauseButton.textContent='Pause'; });
let drag=null;
canvas.addEventListener('pointerdown',e=>{
  drag=[e.clientX,e.clientY]; canvas.setPointerCapture(e.pointerId);
});
canvas.addEventListener('pointermove',e=>{
  if(!drag) return;
  const scale=Math.min(viewWidth,viewHeight)/1000*zoom;
  panX+=(e.clientX-drag[0])/scale; panY+=(e.clientY-drag[1])/scale;
  drag=[e.clientX,e.clientY]; if(paused) render();
});
for(const name of ['pointerup','pointercancel','lostpointercapture']) canvas.addEventListener(name,()=>{drag=null;});
canvas.addEventListener('wheel',e=>{
  e.preventDefault(); zoom=Math.max(.45,Math.min(8,zoom*Math.exp(-e.deltaY*.001)));
  if(paused) render();
},{passive:false});
window.addEventListener('keydown',e=>{
  if(e.target instanceof HTMLElement && ['BUTTON','A','INPUT','SELECT'].includes(e.target.tagName)) return;
  if(e.code==='Space') { e.preventDefault(); togglePause(); }
  if(e.key.toLowerCase()==='r') replay();
});
reduced.addEventListener('change',()=>{
  render();
  schedule();
});
document.querySelector('#palette').addEventListener('change',e=>{
  Object.assign(colors,palettes[Number(e.target.value)] || palettes[2]);
  backgroundRings.length=0;
  render();
});
document.querySelector('#style').addEventListener('change',e=>{
  animationStyle=Number(e.target.value);
  replay();
});
document.addEventListener('visibilitychange',()=>{
  if(!document.hidden) schedule();
});
window.addEventListener('resize',resize);
resize(); schedule();
