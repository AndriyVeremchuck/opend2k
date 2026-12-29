(()=>{
 const audio=$('#audio'),play=$('#play'),list=$('#playlist'),pl=$('#pl'),deck=$('#player')
 const seek=$('#seek'),vol=$('#volume'),queue=$('.tracklist')
 let index=0,random=false,history=[],bag=[]
 const clock=s=>Math.floor(s/60)+':'+String(Math.floor(s%60)).padStart(2,'0')
 $('#total').textContent=tracks.length+' · '+Math.floor(tracks.reduce((n,t)=>n+t.time,0)/60)+' хв'
 queue.innerHTML=tracks.map((t,i)=>`<button title="${t.original}" data-track="${i}"><small>${String(i+1).padStart(2,'0')}</small><span>${t.title}<small>${t.group}</small></span><time>${clock(t.time)}</time></button>`).join('')
 function scroll(){
   const item=queue.children[index]
   queue.scrollTop=item.offsetTop-(queue.clientHeight-item.clientHeight)/2
 }
 function expand(open){
   list.hidden=!open
   pl.setAttribute('aria-expanded',open)
   $('.now').setAttribute('aria-expanded',open)
   if(open)scroll()
 }
 pl.onclick=$('.now').onclick=()=>expand(list.hidden)
 $('#fold').onclick=()=>{expand(false);pl.focus({preventScroll:true})}
 document.addEventListener('pointerdown',e=>{if(!deck.contains(e.target)&&!toTop.contains(e.target))expand(false)})
 // Keep the arrow under the pointer until the tap completes.
 toTop.addEventListener("click",()=>expand(false))
 document.addEventListener('keydown',e=>{
   if(e.key==='Escape'&&!list.hidden){e.preventDefault();expand(false);pl.focus({preventScroll:true})}
 })
 function toggle(){
   const paused=audio.paused
   play.setAttribute('aria-label',paused?'Відтворити':'Пауза')
   play.title=(paused?'Відтворити':'Пауза')+' · '+tracks[index].title
   play.querySelector('path').setAttribute('d',paused?'M6 3v18l15-9z':'M5 3h5v18H5zM14 3h5v18h-5z')
   deck.classList.toggle('playing',!paused)
 }
 function tick(){
   const duration=audio.duration||tracks[index].time
   seek.value=1000*(audio.currentTime||0)/duration
   seek.style.setProperty('--progress',seek.value/10+'%')
   $('#elapsed').textContent=clock(audio.currentTime||0)
   $('#duration').textContent=clock(Math.round(duration))
   seek.setAttribute('aria-valuetext',$('#elapsed').textContent+' / '+$('#duration').textContent)
 }
 function volume(){
   audio.volume=vol.value/100
   const n=audio.muted?0:vol.value
   $('#level').textContent=n+'%'
   $('#mute').setAttribute('aria-label',audio.muted?'Увімкнути звук':'Вимкнути звук')
   $('#mute').classList.toggle('silent',!+n)
 }
 vol.oninput=()=>{audio.muted=false;volume()}
 $('#mute').onclick=()=>{if(+vol.value===0){vol.value=35;audio.muted=false}else audio.muted=!audio.muted;volume()}
 function error(){ $('#record').textContent='Не вдалося відтворити трек';toggle() }
 // An explicit pause must survive later clicks, including switching tabs.
 let waiting=false
 const gestures=['click','touchend','keydown']
 function listen(enable){
   if(waiting===enable)return
   waiting=enable
   for(const type of gestures)document[enable?'addEventListener':'removeEventListener'](type,unlock,true)
 }
 function unlock(e){
   if(e.target.closest?.('#play,#prevSong,#nextSong,[data-track],.trailer,[href="#video"]'))return
   if(!cinema.hidden||location.hash==='#video')return
   start()
 }
 function start(){
   if(!cinema.hidden||location.hash==='#video')return
   listen(false)
   audio.play().catch(e=>{
     if(e.name==='NotAllowedError')listen(true)
     else if(e.name!=='AbortError')error()
   })
 }
 function load(i,run=true){
   queue.children[index].removeAttribute('aria-current')
   index=(i+tracks.length)%tracks.length
   queue.children[index].setAttribute('aria-current','true')
   const t=tracks[index]
   $('#song').textContent=t.title;$('#record').textContent=t.group
   audio.src=t.src;tick()
   if(!list.hidden)scroll()
   if(run)start()
 }
 queue.onclick=e=>{const row=e.target.closest('[data-track]');if(row){bag=[];history=[];load(+row.dataset.track)}}
 function step(d){
   if(!random)return load(index+d)
   if(d<0){if(history.length){bag.push(index);load(history.pop())}else load(index-1);return}
   if(!bag.length){
     bag=tracks.map((_,i)=>i).filter(i=>i!==index)
     for(let i=bag.length-1;i>0;i--){
       const j=Math.floor(Math.random()*(i+1))
       ;[bag[i],bag[j]]=[bag[j],bag[i]]
     }
   }
   history.push(index)
   if(history.length>tracks.length)history.shift()
   load(bag.pop())
 }
 $('#shuffle').onclick=()=>{random=!random;bag=[];history=[];$('#shuffle').setAttribute('aria-pressed',random)}
 $('#repeat').onclick=()=>{audio.loop=!audio.loop;$('#repeat').setAttribute('aria-pressed',audio.loop)}
 $('#prevSong').onclick=()=>step(-1)
 $('#nextSong').onclick=()=>step(1)
 play.onclick=()=>audio.paused?start():audio.pause()
 audio.onended=()=>step(1)
 audio.onplay=()=>{listen(false);toggle()}
 audio.onpause=toggle
 audio.ontimeupdate=audio.onloadedmetadata=tick
 audio.onerror=error
 seek.oninput=()=>{if(audio.duration){audio.currentTime=audio.duration*seek.value/1000;tick()}}
 const opening=tracks.findIndex(t=>t.src==='audio/be2375879227a168.mp3')
 volume();load(Math.max(0,opening),false);start()
})()
