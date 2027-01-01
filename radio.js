(()=>{
 const audio=document.querySelector('#audio'), player=document.querySelector('#player')
 const list=player.querySelector('#playlist'),deck=player.querySelector('.deck')
 const stage=document.createElement('section')
 stage.id='studio'
 stage.innerHTML=`<div class="radio-label"><b>АРРАКІС</b><i></i><span>STEREO　◆　33 ⅓</span></div>
 <div class="plinth">
 <div class="platter"><div class="wax"><div class="label"></div></div></div>
 <div class="arm"><i></i></div><div class="power">STEREO</div>
 </div>
 <div class="meter"><canvas aria-label="Спектр частот від 45 Гц до 15 кГц"></canvas>
 <div><span>45</span><span>125</span><span>350</span><span>1K</span><span>3K</span><span>8K</span><span>15K Hz</span></div></div>`
 const canvas=stage.querySelector('canvas'),ctx=canvas.getContext('2d')
 const n=44,heights=new Float32Array(n),peaks=new Float32Array(n),hold=new Float32Array(n)
 let context,analyser,fft,frame,last=0,active=false,current,offline,loading
 function connect(){
  if(!active||location.protocol==='file:'||!window.AudioContext)return
  if(!context)context=new AudioContext()
  if(context.state==='suspended')context.resume().catch(()=>{})
  if(context.state==='running'&&!analyser){
    const input=context.createMediaElementSource(audio)
    input.connect(context.destination)
    analyser=context.createAnalyser()
    analyser.fftSize=4096;analyser.smoothingTimeConstant=.72
    input.connect(analyser)
    fft=new Float32Array(analyser.frequencyBinCount)
  }
 }
 for(const type of ['click','keydown','playing'])document.addEventListener(type,connect,true)
 // The stylus follows the intersection of a fixed-length arm and the current groove.
 const plinth=stage.querySelector('.plinth'),arm=stage.querySelector('.arm'),platter=stage.querySelector('.platter')
 const stylus=document.createElement('button')
 stylus.type='button'
 stylus.title='Перетягніть голку для вибору треку'
 stylus.setAttribute('aria-label','Голка. Перетягніть або виберіть трек стрілками')
 const preview=document.createElement('output')
 preview.className='groove-name'
 preview.hidden=true
 plinth.append(preview)
 let drag=null
 const radiusFor=i=>.925-.457*(i+.5)/tracks.length
 function choose(e){
   if(!drag||drag.id!==e.pointerId)return
   const p=platter.getBoundingClientRect()
   const f=Math.min(1,Math.max(0,(.925-Math.hypot(e.clientX-p.x-p.width/2,e.clientY-p.y-p.height/2)/(p.width/2))/.457))
   if(!drag.moved&&Math.hypot(e.clientX-drag.x,e.clientY-drag.y)<3)return
   drag.moved=true
   drag.i=Math.min(tracks.length-1,Math.floor(f*tracks.length))
   preview.textContent=String(drag.i+1).padStart(2,'0')+'　'+tracks[drag.i].title
   preview.hidden=false
 }
 stylus.onpointerdown=e=>{
   if(drag||e.button!==0)return
   e.preventDefault()
   drag={id:e.pointerId,x:e.clientX,y:e.clientY,i:Math.max(0,tracks.findIndex(t=>t.src===current))}
   stylus.setPointerCapture(e.pointerId)
 }
 stylus.onpointermove=choose
 function cancelDrag(){drag=null;preview.hidden=true}
 stylus.onpointercancel=stylus.onlostpointercapture=cancelDrag
 const selectTrack=i=>list.querySelector('[data-track="'+i+'"]')?.click()
 stylus.onpointerup=e=>{
   if(!drag||drag.id!==e.pointerId)return
   choose(e)
   if(drag.moved)selectTrack(drag.i)
   cancelDrag()
 }
 stylus.onkeydown=e=>{
   const key=e.key
   const i=tracks.findIndex(t=>t.src===current)
   const next={ArrowRight:i-1,ArrowLeft:i+1,ArrowUp:i-1,ArrowDown:i+1,Home:0,End:tracks.length-1}[key]
   if(next!==undefined){e.preventDefault();selectTrack((next+tracks.length)%tracks.length)}
 }
 stylus.onclick=e=>{if(e.detail===0)document.getElementById('play').click()}
 stylus.className='stylus'
 arm.append(stylus)
 const px=x=>x+'px'
 const reach=1.19,dx=1.27,dy=.72,distance=Math.hypot(dx,dy)
 function sizeArm(){
   const radius=platter.offsetWidth/2
   if(!radius)return
   arm.style.left=px(platter.offsetLeft+dx*radius)
   arm.style.top=px(platter.offsetTop-dy*radius)
   arm.style.setProperty('--radius',px(radius))
   arm.style.setProperty('--reach',px(reach*radius))
 }
 const resizeArm=new ResizeObserver(sizeArm)
 resizeArm.observe(plinth)
 resizeArm.observe(platter)
 let flutter=0,target=0,nextFlutter=0,lastAngle=0
 function groove(t,dt){
   const down=!audio.paused||(!audio.ended&&audio.currentTime>0)
   const pos=Number.isFinite(audio.duration)&&audio.duration>0?Math.min(1,audio.currentTime/audio.duration):0
   if(!audio.paused&&t>nextFlutter){
     nextFlutter=t+120+Math.random()*270
     target=(Math.random()-.5)*.024
   }
   if(audio.paused)target=0
   flutter+=(target-flutter)*(1-Math.exp(-dt/110))
   const r=drag?.moved?radiusFor(drag.i):.925-.457*pos
   const alpha=Math.acos((distance*distance+reach*reach-r*r)/(2*distance*reach))
   const angle=(down||drag)?Math.atan2(dx,dy)-alpha:0
   lastAngle+=(angle-lastAngle)*(1-Math.exp(-dt/(drag?30:107)))
   arm.style.transform='rotate('+(lastAngle+flutter*.31)+'rad)'
   stylus.style.translate='0 '+flutter*arm.offsetWidth+'px'
   stylus.style.scale=String(1+flutter)
 }


 function draw(t){
   if(!active)return
   frame=requestAnimationFrame(draw)
   const dt=Math.min(100,t-last)
   if(dt<25)return
   last=t
   groove(t,dt)
   if(!analyser&&context?.state==='running')connect()
   if(!offline&&window.offlineSpectrum?.[current])offline=atob(window.offlineSpectrum[current])
   const width=Math.round(canvas.clientWidth*devicePixelRatio),height=Math.round(canvas.clientHeight*devicePixelRatio)
   if(!width||!height)return
   if(width!==canvas.width||height!==canvas.height){canvas.width=width;canvas.height=height}
   ctx.clearRect(0,0,width,height)
   const gradient=ctx.createLinearGradient(0,height,0,0)
   gradient.addColorStop(0,'#bb5619');gradient.addColorStop(.52,'#ffae35');gradient.addColorStop(.81,'#ffe897');gradient.addColorStop(1,'#ff5932')
   const step=width/n,h=height/22
   if(analyser)analyser.getFloatFrequencyData(fft)
   const at=Math.floor(audio.currentTime*16)*n
   let lo=analyser?Math.floor(45*analyser.fftSize/context.sampleRate):0
   for(let i=0;i<n;i++){
    let db=-90
    if(analyser){
     const hi=Math.max(lo+1,Math.round(45*Math.pow(15400/45,(i+1)/n)*analyser.fftSize/context.sampleRate))
     for(;lo<hi;lo++)db=Math.max(db,fft[lo]||-90)
    }else if(offline)db=(offline.charCodeAt(at+i)||0)/4-76
    const m=audio.paused?0:Math.min(1,Math.max(0,(db+68+9*i/n)/63))
    heights[i]+=(m-heights[i])*(m>heights[i]?.69:.24)
    if(heights[i]>=peaks[i]){peaks[i]=heights[i];hold[i]=t+270}
    if(t>hold[i])peaks[i]=Math.max(0,peaks[i]-dt*.00077)
    ctx.fillStyle=gradient
    for(let j=0;j<Math.floor(heights[i]*22);j++)ctx.fillRect(i*step,height-(j+1)*h,step*.78,h*.77)
    ctx.fillStyle='#fff2b5'
    if(peaks[i]>.02)ctx.fillRect(i*step,Math.max(0,height*(1-peaks[i])-h*.65),step*.78,h*.36)
   }
 }
 window.syncRadio=(t,i)=>{
  current=t.src;offline=null
  const house=['atreides','harkonnen','ordos','emperor'][i%4]
  stage.querySelector('.label').style.backgroundImage='url("art/houses/'+house+'-'+(1+i%6)+'-sm.webp")'
  stage.querySelector('.radio-label span').textContent='STEREO　◆　'+String(i+1).padStart(2,'0')
 }
 window.switchRadio=on=>{
  if(on===active)return
  player.querySelector("#pl").setAttribute("aria-expanded",on)
  player.querySelector(".now").setAttribute("aria-expanded",on)
  active=on
  document.documentElement.classList.toggle('music-page',on)
  list.hidden=!on
  if(!on){
   cancelDrag()
   cancelAnimationFrame(frame)
   player.append(deck);player.querySelector(".now").disabled=false
   document.body.append(player)
   stage.remove()
   return
  }
  if(location.protocol==='file:'&&!loading){
   loading=document.createElement('script')
   loading.src='offline-spectrum.js?v=recovered20270102'
   document.head.append(loading)
  }
  document.querySelector('main').replaceChildren(player)
  player.prepend(stage);stage.append(deck);sizeArm()
  player.querySelector('.now').disabled=true
  requestAnimationFrame(()=>{
   player.querySelector('.tracklist [aria-current]')?.scrollIntoView({block:'nearest'})
   window.scrollTo(0,0)
  })
  frame=requestAnimationFrame(draw)
 }
})()
