(()=>{
 const canvas=document.getElementById('wind'),ctx=canvas.getContext('2d')
 const reduced=matchMedia('(prefers-reduced-motion:reduce)')
 const terrain=document.createElement('canvas'),land=terrain.getContext('2d')
 const grains=Array.from({length:340},(_,i)=>({layer:i%3,origin:Math.random(),seed:Math.random(),speed:.11+Math.random()*.16,r:.28+Math.random()*.88}))
 const ridge=(x,j)=>.33+j*.235+.073*Math.cos(x*8+j*5)+.046*Math.sin(x*15+j*3)+.024*Math.sin(4*x-j)
 let w,h,t=0,last=0,frame
 function resize(){
   w=canvas.width=terrain.width=Math.min(1920,innerWidth)
   h=canvas.height=terrain.height=Math.min(800,Math.round(innerHeight*.56))
   for(let j=0;j<3;j++){
     const y=ridge(.5,j)*h
     const g=land.createLinearGradient(0,y-h*.14,0,y+h*.38)
     g.addColorStop(0,['#583723','#72472c','#75442a'][j])
     g.addColorStop(.34,'#30201c')
     g.addColorStop(1,'#0b1017')
     land.beginPath()
     for(let i=0;i<=w;i+=2)land.lineTo(i,ridge(i/w,j)*h)
     land.lineTo(w,h);land.lineTo(0,h);land.closePath()
     land.fillStyle=g;land.fill()
     land.strokeStyle='#fbb76580';land.lineWidth=1;land.stroke()
   }
   draw()
 }
 function draw(){
   ctx.clearRect(0,0,w,h)
   ctx.globalAlpha=.61
   ctx.drawImage(terrain,0,0)
   const gust=Math.sin(t*.7)+.48*Math.sin(t*1.4)
   for(const q of grains){
     const life=(q.seed+t*q.speed)%1
     const x=(q.origin+life*(.14+.024*gust))%1
     const y=ridge(x,q.layer)*h-Math.sin(life*Math.PI)*h*(.025+.08*q.r+.012*gust)
     ctx.globalAlpha=Math.sin(life*Math.PI)*(.2+.16*q.r)
     ctx.fillStyle='#ffc675'
     ctx.fillRect(x*w,y,(2+q.layer+gust)*q.r,Math.max(.65,q.r))
   }
   for(let j=0;j<3;j++){
     for(let i=0;i<8;i++){
       ctx.beginPath()
       const phase=t*(.046+.006*j)+i*.13
       const origin=(phase%1)*1.3-.25
       const g=ctx.createLinearGradient(origin*w,0,(origin+.22)*w,0)
       g.addColorStop(0,'#ebac6700');g.addColorStop(.48,'#ffc380');g.addColorStop(1,'#ef964e00')
       ctx.strokeStyle=g;ctx.globalAlpha=.11
       ctx.lineWidth=1+i%3
       for(let k=0;k<=24;k++){
         const x=origin+k*.009
         ctx.lineTo(w*x,h*(ridge(x,j)-.018-.009*(i%4)-.012*Math.sin(k*.22+phase*14)))
       }
       ctx.stroke()
     }
   }
 }
 function animate(now){
   if(document.hidden||reduced.matches||dialog.open||!cinema.hidden){frame=0;return}
   if(now-last>=42){t+=Math.min(now-last,90)/1000;last=now;draw()}
   frame=requestAnimationFrame(animate)
 }
 function resume(){if(!frame)frame=requestAnimationFrame(animate)}
 resize();resume()
 for(const modal of [dialog,cinema])new MutationObserver(resume).observe(modal,{attributes:true,attributeFilter:['open','hidden']})
 document.addEventListener('visibilitychange',resume)
 reduced.addEventListener('change',resume)
 window.addEventListener('resize',resize)
 let active
 function reset(){
   if(!active)return
   active.classList.remove('lean')
   for(const v of ['--light','--elev','--yaw','--pitch'])active.style.removeProperty(v)
   active=null
 }
 document.addEventListener('pointermove',e=>{
   if(e.pointerType!=='mouse'||reduced.matches)return
   const el=e.target.closest('.photo,.portrait,.print,.screen')
   if(el!==active)reset()
   if(!el)return
   active=el
   const r=el.getBoundingClientRect(),x=(e.clientX-r.left)/r.width,y=(e.clientY-r.top)/r.height
   el.style.setProperty('--light',100*x+'%')
   el.style.setProperty('--elev',100*y+'%')
   const movie=el.classList.contains('screen')
   if(movie&&(r.bottom-e.clientY<80||document.fullscreenElement))return reset()
   const tilt=movie ? .26 : el.classList.contains('print') ? .35 : 1
   el.style.setProperty('--yaw',(x-.5)*7*tilt+'deg')
   el.style.setProperty('--pitch',(.5-y)*5*tilt+'deg')
   el.classList.add('lean')
 },{passive:true})
 document.addEventListener('pointerdown',reset)
 document.addEventListener('fullscreenchange',reset)
 window.addEventListener('hashchange',reset)
 document.addEventListener('pointerout',e=>{if(!e.relatedTarget)reset()})
})()
