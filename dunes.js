// Subject anchors in the source artwork, shared by thumbnails and the panorama.
const anchors={
 atreides:[[52,44],[50,34],[52,42],[60,47],[47,49],[50,45]],
 emperor:[[44,53],[34,59],[53,45],[50,47],[39,53],[30,44]],
 harkonnen:[[58,41],[52,49],[53,40],[55,45],[46,43],[56,55]],
 ordos:[[66,53],[51,52],[48,55],[31,49],[65,43],[37,45]],
 fremen:[[23,36],[50,42],[27,38],[53,49],[48,55],[39,49],[30,36],[35,35],[50,33],[51,56],
 [50,42],[40,39],[32,53],[69,36],[70,38],[48,64],[67,32],[29,43],[27,62],[46,47],
 [31,61],[40,58],[60,49],[47,53],[50,37],[48,69],[54,38],[39,47],[35,44],[50,43]],
 gallery:{2:[39, 34],4:[46, 33],5:[56, 54],6:[56, 43],7:[57, 56],8:[52, 52],10:[53, 29],13:[42, 34],14:[58, 30],15:[42, 34],16:[50, 52],17:[34, 49],20:[37, 36],21:[47, 31],23:[51, 32],24:[39, 36],25:[54, 38],27:[42, 38],28:[67, 42],29:[49, 37],30:[52, 51],31:[48, 37],32:[46, 58],33:[41, 52],34:[54, 56],35:[52, 41],36:[54, 57],37:[56, 41],38:[49, 55],39:[50, 44],40:[58, 56],41:[54, 55],42:[56, 50],43:[48, 50],44:[40, 50],45:[55, 48],46:[45, 45],47:[51, 49],48:[52, 31],49:[47, 51],50:[54, 45],51:[52, 45],52:[53, 49],53:[48, 56],54:[53, 43],55:[46, 47],56:[52, 57],57:[48, 49],58:[53, 58],59:[49, 55],60:[52, 39],61:[50, 37],62:[54, 54],63:[48, 49],64:[51, 51],65:[53, 54],66:[55, 49],67:[49, 59],68:[50, 50],69:[37, 42],70:[48, 47],71:[49, 50],74:[16,46],75:[75,40],76:[66,61],77:[66,48],78:[48,45],79:[75,31],80:[62,40],
 81:[38,58],82:[33,36],83:[36,43],84:[50,47],85:[51,39],86:[41,46],87:[63,44],88:[52,48],
 90:[38,45],91:[64,30],92:[27,50],93:[42,48],94:[62,48],95:[33,47],117:[78,32],
 118:[65,29],119:[56,35],123:[28,48],124:[33,45],125:[31,45],126:[29,35],178:[50,46],
 180:[66,52],181:[51,71],185:[54,54]}
}
function artFocus(src){
 const file=src.split('?')[0].replace(/(-sm)?\.webp$/,'')
 const house=file.match(/houses\/(\w+)-(\d+)$/)
 if(house)return anchors[house[1]]?.[house[2]-1]||[50,50]
 const name=file.split('/').pop()
 if(name.startsWith('sietch-'))return [[27,45],[39,40],[72,36],[49,60],[45,42],[52,60],[42,51],[48,52],[57,51],[54,38],[50,44],[50,51],[40,61],[50,42],[51,50],[31,42],[55,44],[55,55],[50,48],[51,55],[24,32],[31,36],[43,45],[53,49],[29,49],[50,53],[58,50],[45,42],[49,55],[45,54],[62,45],[49,50],[50,42],[44,50],[49,56],[51,47],[56,49]][Number(name.slice(7))-1]||[50,50]
 if(name==='choice')return [47,39]
 if(name==='ambush')return [27,40]
 if(file.includes('fremen/'))return anchors.fremen[name-1]||[50,50]
 return anchors.gallery[+name]||[50,+name>=20&&+name<=28?28:+name<74?38:50]
}
const focusPoint=src=>artFocus(src).map(v=>v+'%').join(' ')
// The hero picture drifts on one scale that the reveal canvas shares as well.
// One scale for the picture and for the canvas keeps the change of the picture smooth.
const drift={scale:1,fx:50,fy:50,img:null,from:1,start:0,back:0}
const fullMobileArtwork=matchMedia('(max-width:760px) and (orientation:portrait), (max-width:1100px) and (max-height:560px) and (orientation:landscape) and (pointer:coarse)')
// Each scene owns a reveal field. A value is the instant that part of the next
// picture replaces the previous one. No frame ever fades through the page.
function desertReel(hero,items){
 const photos=[...new Map(items.filter(p=>p.w>p.h).map(p=>[p.img,p])).values()]
 const start=0
 if(photos.length<2)return ()=>{}
 const frame=document.createElement('div'),screen=document.createElement('canvas')
 const ctx=screen.getContext('2d')
 if(!ctx)return ()=>{}
 const mask=document.createElement('canvas'),ink=mask.getContext('2d')
 frame.className='panorama'
 frame.setAttribute('aria-hidden','true')
 const first=new Image()
 first.alt=''
 first.fetchPriority='high'
 first.style.objectPosition=focusPoint(photos[start].img)
 first.src=photos[start].img
 frame.prepend(first)
 hero.prepend(frame)
 const button=document.createElement('button')
 button.className='reel-toggle'
 button.type='button'
 hero.append(button)
 const motion=matchMedia('(prefers-reduced-motion:reduce)')
 let stopped=motion.matches,visible=false,closed=false,raf,wait,last=0,elapsed=0
 let index=start,next,active=first,incoming,order,pixels,attempt=0,failures=0
 let manual=false,queued=false
 const hold=5000,span=3042
 const {PI,abs:A,sin:S,cos:C,hypot:H,atan2:T,min,max,floor:F}=Math
 const frac=x=>x-F(x),fold=x=>A(frac(x)-.5),noise=(x,y)=>frac(43758.5453*S(x*127.1+y*311.7))
 // Distinct wavefronts, dunes, orbital arcs, fractures, shutters and constellations.
 function field(i,x,y){
  const r=H(x,y),a=T(y,x),X=A(x),Y=A(y),u=x+y,v=x-y
  switch(i){
   case 0:return r+.12*S(6*a+7*r)
   case 1:return x+.12*S(7*y+3*x)+.05*C(16*y)
   case 2:return max(X,Y)+.12*fold(9*u)
   case 3:return y+.34*S(3*x)+.10*C(9*x)
   case 4:return .6*S(3*a-6*r)+r
   case 5:return min(H(x-.65,y),H(x+.65,y))
   case 6:return y-.09*F(x*9)+.35*noise(F(9*x),1)
   case 7:return .45*S(8*r)+x
   case 8:return A(y-.43*C(3*x))
   case 9:return .8*fold(6*u)+.35*v
   case 10:return X+.23*S(5*y)+.05*S(23*y)
   case 11:return -r+.09*C(15*a)
   case 12:return max(X*.86+Y*.5,Y)
   case 13:return -v+.17*S(7*u)
   case 14:return H(fold(5*x),fold(3*y))+.24*x
   case 15:return -min(X,Y)+.16*r
   case 16:return S(2*x+4*y)*C(5*x-2*y)+.65*y
   case 17:return A(u)+.16*F(5*v)
   case 18:return H(x-.7,y+.38)+.08*S(29*r)
   case 19:return -x+.23*noise(F(y*22),2)
   case 20:return -A(y-.26*S(6*x)-.1*S(13*x))
   case 21:return min(A(v),A(u))+.23*r
   case 22:return .44*C(4*a)+r*r
   case 23:return y-.5*C(x*3+.9*y)-.2*S(6*x)
   case 24:return H(x+1,y)-H(x-1,y)+.22*C(8*y)
   case 25:return fold(6*x)+fold(4*y)-.31*u
   case 26:return A(S(4*a+3*r))-.77*r
   case 27:return y+.6*noise(F(x*24),F(y*14))
   case 28:return X-Y+.17*S(9*u)
   case 29:return min(r,H(X-.76,Y-.67))
   case 30:return frac(a/PI+.5)+.2*r
   case 31:return .6*C(4*x)+.5*S(3*y)+.55*v
   case 32:return -Y+.42*fold(6*x)
   case 33:return .5*fold(9*r)+.35*u
   case 34:return H(x-.45*S(3*y),.6*y)
   case 35:return S(3*u)*C(4*v)-.62*r
   case 36:return max(A(u),.5*A(v))
   case 37:return .5*frac(8*y)+.55*x*(F(8*y)%2?-1:1)
   case 38:return -y+.31*C(3*x)+.22*fold(7*x)
   case 39:return H(x+.75,y+.8)-.39*S(4*a)
   case 40:return X+.1*F(8*y)+.24*S(6*y)
   case 41:return .5*frac(6*v)+.44*Y
   case 42:return -.7*X+y*y+.12*C(12*x)
   case 43:return min(H(X-.43,y),H(x,Y-.62))
   case 44:return .6*S(2*a+9*r)-y
   case 45:return max(X-Y*.38,Y-.4*X)
   case 46:return .45*noise(F(x*13),F(y*8))+.45*r
   case 47:return x-.52*S(3*y+1.3*x)
   case 48:return .36*C(6*a)-r
   case 49:return A(x-.47*y*y)+.27*S(4*y)
   case 50:return min(A(r-.4),A(r-1))
   case 51:return u+.45*fold(10*v)+.1*C(13*u)
   case 52:return .4*C(3*x+5*y)+X*.75-Y*.34
   case 53:return T(Y,x)+r*.65
   case 54:return (X**.6+Y**.6)+.12*C(8*r)
   case 55:return -.24*F(y*4)+.18*S(x*7)+.55*x
   case 56:return y+.6*A(S(4*x+2*y))
   case 57:return max(X,.55*Y)+.26*fold(7*a/PI)
   case 58:return .57*frac(x*10)+.5*Y-.3*x
   case 59:return A(H(x+.6,y)-.77)+.31*x
   case 60:return v-.54*C(3*u)+.17*S(8*u)
   case 61:return -.7*X+.28*noise(F(y*25),F(X*14))
   case 62:return -C(2*a+4*r)+.83*x
   case 63:return min(H(X-.6,Y-.5),.8*r)+.35*y
   case 64:return A(y+.32*S(5*x))*1.4+.32*X
   case 65:return x*y+.34*S(3*u)
   case 66:return -H(x-1,y-1)+.32*fold(8*x)
   case 67:return S(9*a)*.21+r-.5*X
   case 68:return .5*frac(6*u)+.3*frac(6*v)+.42*y
   case 69:return x+.66*C(3*y+.8*S(6*x))
   case 70:return -.45*C(6*r)+.7*y+.1*x
   case 71:return .37*fold(x*11)+A(v-.25*S(7*y))
   case 72:return H(.6*x,y-.5)+.45*S(3*a)
   case 73:return -.66*r+.38*noise(F(x*55),F(y*31))
   case 74:return -max(A(u*.8),A(v))+.2*S(9*v)
   case 75:return frac(3*a/PI+r*.4)+r*.44
   case 76:return .8*(X+Y)-.42*C(5*y)+.1*S(19*x)
   case 77:return y+.32*S(5*x+2*y)+.22*noise(F(x*65),4)
   case 78:return A(x+.3*C(4*y))-.45*Y
   case 79:return .42*S(7*a+4*r)+x-.45*y
   case 80:return -Y+.23*noise(4,F(24*x))+.35*x
   case 81:return min(A(u-.65),A(v+.65))+.28*X
   case 82:return S(4*x+.66*S(7*y))*.32+.55*Y+.19*x
   case 83:return r+.48*fold(7*(X-Y))-.34*x
   case 84:return y-.18*C(7*x)-.27*S(4*x+3*y)+.25*X
   case 85:return .22*C(11*a-6*r)+min(X,Y)+.3*r
   case 86:return H(x+.46,y+.20)+.17*S(8*a+5*r)+.09*C(18*u)
   default:{
    // New wide art: each gets its own angle, frequency and spatial wave.
    const t=i-87,b=t*2.39996323,p=x*C(b)-y*S(b),q=x*S(b)+y*C(b)
    const k=3+t%7,h=H(p-.28*C(t),q+.38*S(t)),w=T(q,p)
    switch(t%8){
     case 0:return p+.21*S(k*q+b)+.09*C(11*q+2*p)
     case 1:return h+.15*S(w*k+b+3*r)+p*.3
     case 2:return .62*A(q)+.28*p+.25*fold(k*p+q)
     case 3:return -h+.32*S(k*p)*C(k*q+b)
     case 4:return p+.48*noise(F(q*15),F(p*k))
     case 5:return q+.38*C(k*h+b)+.1*S(k*p)
     case 6:return A(p+.31*S(k*q))+.42*q
     default:return x*C(i)+y*S(i)+.35*S(r*6+i+3*a)
    }
   }
  }
 }
 function prepare(){
  const w=mask.width=360,h=mask.height=max(100,min(480,Math.round(360*frame.clientHeight/(frame.clientWidth||1))))
  pixels=ink.createImageData(w,h)
  order=new Float32Array(w*h)
  let lo=Infinity,hi=-Infinity
  for(let j=0;j<order.length;j++){
   const n=field(next,2*(j%w)/w-1,2*F(j/w)/h-1)
   lo=min(lo,n);hi=max(hi,n);order[j]=n
  }
  for(let j=0;j<order.length;j++)order[j]=(order[j]-lo)/(hi-lo)*.976+.012+.023*(noise(j,17+next)-.5)
 }
 function paint(t){
  const w=screen.width,h=screen.height
  const phase=t*t*(3-2*t),blend=.30,edge=phase*(1+blend)-blend*.5
  for(let j=0,k=3;j<order.length;j++,k+=4){
   const f=max(0,min(1,(edge-order[j])/blend+.5))
   pixels.data[k]=255*(phase*.26+.74*f*f*(3-2*f))
  }
  ink.putImageData(pixels,0,0)
  ctx.globalCompositeOperation='copy'
  ctx.drawImage(mask,0,0,w,h)
  ctx.globalCompositeOperation='source-in'
  const contain=fullMobileArtwork.matches
  const z=(contain?min:max)(w/incoming.naturalWidth,h/incoming.naturalHeight)
  const iw=incoming.naturalWidth*z,ih=incoming.naturalHeight*z
  const [fx,fy]=contain?[50,50]:incoming.anchorPoint
  if(contain){
   // Reveal the new frame's letterbox too, not remnants of the old image.
   ctx.fillStyle='#090d12'
   ctx.fillRect(0,0,w,h)
   ctx.globalCompositeOperation='source-atop'
  }
  // The drifting picture and the canvas share one scale: no jump on the change.
  ctx.save()
  if(!contain&&drift.scale!==1){
   const ox=drift.fx/100*w,oy=drift.fy/100*h
   ctx.translate(ox,oy);ctx.scale(drift.scale,drift.scale);ctx.translate(-ox,-oy)
  }
  ctx.drawImage(incoming,(w-iw)*fx/100,(h-ih)*fy/100,iw,ih)
  ctx.restore()
 }
 function fit(){
  const scale=min(devicePixelRatio,2048/max(1,frame.clientWidth),1350/max(1,frame.clientHeight))
  screen.width=max(1,Math.round(frame.clientWidth*scale))
  screen.height=max(1,Math.round(frame.clientHeight*scale))
  if(order&&elapsed>=hold)paint((elapsed-hold)/span)
 }
 function schedule(){
  clearTimeout(wait);cancelAnimationFrame(raf)
  if(!visible||closed||(stopped&&!manual)||document.hidden||!incoming)return
  if(elapsed<hold)wait=setTimeout(()=>{last=0;elapsed=hold;raf=requestAnimationFrame(tick)},hold-elapsed)
  else raf=requestAnimationFrame(tick)
 }
 function tick(now){
  elapsed+=last?min(80,now-last):0
  last=now
  if(elapsed>=span+hold){
   active?.remove()
   active=incoming
   frame.prepend(active)
   hero.dispatchEvent(new Event('scenechange',{bubbles:true}))
   screen.hidden=true
   index=next
   manual=queued;queued=false
   elapsed=manual?hold:0;order=incoming=null;last=0
   frame.dataset.slide=String(index)
   preload()
   return
  }
  if(!order){prepare();fit();screen.hidden=false}
  paint((elapsed-hold)/span)
  raf=requestAnimationFrame(tick)
 }
 async function preload(){
  if(closed||(stopped&&!manual)||!visible||incoming||attempt)return
  const img=new Image()
  attempt=1
  next=(index+1+failures)%photos.length
  img.decoding='async'
  img.anchorPoint=artFocus(photos[next].img)
  img.style.objectPosition=focusPoint(photos[next].img)
  img.alt=''
  img.src=photos[next].img+(photos[next].img.startsWith('art/fremen/')?'?v=dunes50':'')
  try{await img.decode()}catch{
   attempt=0
   if(++failures>=photos.length){failures=0;wait=setTimeout(preload,10000)}
   else preload()
   return
  }
  attempt=failures=0
  if(closed)return
  incoming=img
  schedule()
 }
 function refresh(){
  last=0
  const name=stopped?'Увімкнути зміну ілюстрацій':'Призупинити зміну ілюстрацій'
  button.title=name
  button.setAttribute('aria-label',name)
  button.dataset.paused=String(stopped)
  schedule()
  if(!document.hidden)preload()
 }
 function prefer(){manual=queued=false;stopped=motion.matches;refresh()}
 button.onclick=()=>{manual=queued=false;stopped=!stopped;refresh()}
 const advance=()=>{
  if(elapsed>hold&&!stopped){queued=true;return}
  manual=true
  elapsed=motion.matches?hold+span:Math.max(hold,elapsed)
  last=0;preload();schedule()
 }
 function clickScene(e){
  if(e.target.closest('button,a,#player,dialog')||window.getSelection()?.toString())return
  advance()
 }
 hero.addEventListener('click',clickScene)
 const skip=document.createElement('button')
 skip.className='skip-scene'
 skip.type='button'
 skip.setAttribute('aria-label','Наступна картина')
 skip.textContent='›'
 skip.onclick=advance
 hero.append(skip)
 screen.hidden=true
 frame.append(screen)
 frame.dataset.slide=String(index)
 const observer=new IntersectionObserver(([e])=>{visible=e.isIntersecting;refresh()})
 const size=new ResizeObserver(fit)
 size.observe(frame);observer.observe(hero)
 document.addEventListener('visibilitychange',refresh)
 motion.addEventListener('change',prefer)
 refresh()
 return ()=>{
  hero.removeEventListener("click",clickScene);skip.remove()
  closed=true;schedule();observer.disconnect();size.disconnect()
  document.removeEventListener('visibilitychange',refresh)
  motion.removeEventListener('change',prefer)
 }
}

// Use the same relative speed at every size. Start moving on the first frame.
;(()=>{
 const quiet=matchMedia('(prefers-reduced-motion: reduce)')
 let card,layer,move,driftRaf
 // The hero picture drifts on the scale that the reveal canvas shares. One
 // scale for both keeps the change of the picture smooth.
 function driftStep(now){
  const d=drift
  let done=false
  if(d.back){
   const k=Math.min(1,(now-d.back)/2600)
   d.scale=1+(d.from-1)*(1-k*k*(3-2*k))
   done=k>=1
   if(done){d.scale=1;d.back=0}
  }else d.scale=1+1.1*(1-Math.exp(-(now-d.start)/100000))
  if(d.img)d.img.style.transform=d.scale===1?'none':'scale('+d.scale+')'
  if(done){driftRaf=0;return}
  driftRaf=requestAnimationFrame(driftStep)
 }
 function driftStart(img){
  drift.img=img
  const [fx,fy]=artFocus(img.getAttribute('src'))
  drift.fx=fx;drift.fy=fy
  img.style.transformOrigin=drift.fx+'% '+drift.fy+'%'
  // Continue from the current size, so a new hover never jumps.
  const s=Math.min(1.099,Math.max(1,drift.scale))
  drift.start=performance.now()+100000*Math.log(1-(s-1)/1.1)
  drift.back=0
  if(!driftRaf)driftRaf=requestAnimationFrame(driftStep)
 }
 function release(){
  if(!move&&!drift.img)return
  if(card){
   card.removeEventListener('pointerleave',release)
   if(card.classList.contains('desert')){
    // Return the hero picture to its size without a jump.
    drift.from=drift.scale
    drift.back=performance.now()
    move=null
    card=null
    return
   }
  }
  if(layer&&layer.isConnected&&!quiet.matches){
   const transform=getComputedStyle(layer).transform
   layer.animate([{transform},{transform:'none'}],{duration:2600,easing:'ease-in-out'}).id='drift-return'
  }
  if(move)move.cancel()
  move=card=layer=null
  drift.img=null
 }
 // Only the outgoing picture is zoomed. The reveal canvas always stays at 1:1.
 document.addEventListener('scenechange',e=>{
  if(card!==e.target)return
  if(card.classList.contains('desert')){
   // The new picture takes the same scale and centre: the change does not jerk.
   const img=card.querySelector('.panorama img')
   if(img){
    layer=img
    drift.img=img
    img.style.transformOrigin=drift.fx+'% '+drift.fy+'%'
    img.style.transform=drift.scale===1?'none':'scale('+drift.scale+')'
   }
   return
  }
  zoom(card)
 })
 document.addEventListener('pointerover',e=>{
  if(e.pointerType==='touch'||quiet.matches||document.querySelector('dialog[open]'))return
  const target=e.target.closest('main :is(.photo,.portrait,.sietch-frame,.desert)')
  if(!target||target===card)return
  zoom(target)
 })
 function zoom(target){
  const img=target.querySelector('img')
  if(!img)return
  release()
  card=target
  if(target.classList.contains('desert')){
   // The hero picture shares one drift scale with the reveal canvas.
   layer=img
   driftStart(img)
  }else{
   layer=img
   img.style.transformOrigin=focusPoint(img.getAttribute('src'))
   const returning=img.getAnimations().find(a=>a.id==='drift-return')
   returning?.cancel()
   // Keep the subject fixed. The zoom slows towards the detail limit, never reverses.
   const frames=Array.from({length:301},(_,i)=>({
    transform:'scale('+(1+1.1*(1-Math.exp(-i/50)))+')'
   }))
   move=img.animate(frames,{duration:600000,fill:'forwards'})
   move.id='drift'
  }
  card.addEventListener('pointerleave',release,{once:true})
 }
 document.addEventListener('click',e=>{if(!e.target.closest('.desert'))release()},true)
 window.addEventListener('hashchange',release)
 quiet.addEventListener('change',release)
})()
