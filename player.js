(()=>{
 const audio=$('#audio'),play=$('#play'),list=$('#playlist'),pl=$('#pl'),deck=$('#player')
 const seek=$('#seek'),vol=$('#volume'),queue=$('.tracklist')
 let index=0,random=false,history=[],bag=[],generation=0
 const failed=new Set()
 let openingSrc=tracks[Math.floor(Math.random()*tracks.length)].src
 try{
   const previous=sessionStorage.getItem('last-opening')
   if(openingSrc===previous&&tracks.length>1){
     const other=tracks.filter(t=>t.src!==previous)
     openingSrc=other[Math.floor(Math.random()*other.length)].src
   }
   sessionStorage.setItem('last-opening',openingSrc)
 }catch{}
 const clock=s=>Math.floor(s/60)+':'+String(Math.floor(s%60)).padStart(2,'0')
 function total(){
   const minutes=Math.floor(tracks.reduce((n,t)=>n+t.time,0)/60)
   $('#total').textContent=tracks.length+(tracks.every(t=>t.time)?' · '+minutes+' хв':'')
 }
 function render(){
   total()
   queue.replaceChildren(...tracks.map((t,i)=>{
     const row=document.createElement('button')
     row.dataset.track=i
     row.title=t.original
     row.innerHTML='<small></small><span></span><time></time>'
     row.firstChild.textContent=String(i+1).padStart(2,'0')
     const group=document.createElement('small')
     group.textContent=t.group
     row.children[1].append(t.title,group)
     row.lastChild.textContent=t.time?clock(t.time):'–:––'
     if(i===index)row.setAttribute('aria-current','true')
     return row
   }))
 }
 // Static file previews use music.js. HTTP servers can also expose the actual directory.
 async function discover(){
   if(!/^https?:$/.test(location.protocol))return
   const dir=new URL('audio/',document.baseURI)
   const pages=dir.hostname==='andriyveremchuck.github.io'&&dir.pathname==='/opend2k/audio/'
   if(pages)return // Published audio and playlist ship together.
   const response=await fetch(pages?
     'https://api.github.com/repos/AndriyVeremchuck/opend2k/contents/audio?ref=gh-pages':dir,
     {credentials:'omit',referrerPolicy:'no-referrer',signal:AbortSignal.timeout(5000)})
   if(!response.ok)return
   let names
   if(pages){
     const entries=await response.json()
     if(!Array.isArray(entries)||entries.length>=1000)return
     names=entries.filter(e=>e.type==='file').map(e=>e.name)
   }else{
     const template=document.createElement('template')
     template.innerHTML=await response.text()
     names=Array.from(template.content.querySelectorAll('a[href]'),link=>{
       const url=new URL(link.getAttribute('href'),dir)
       if(url.origin!==dir.origin||!url.pathname.startsWith(dir.pathname))return ''
       return decodeURIComponent(url.pathname.slice(dir.pathname.length))
     })
   }
   const files=new Set(names.filter(n=>/^[^/\\]+\.(mp3|ogg|oga|opus|flac|m4a|aac|wav|webm|weba)$/i.test(n)))
   if(!files.size)return
   const next=tracks.filter(t=>files.delete(decodeURIComponent(t.src.slice('audio/'.length))))
   for(const name of [...files].sort((a,b)=>a.localeCompare(b,'uk',{numeric:true}))){
     next.push({src:'audio/'+encodeURIComponent(name),original:name,time:0,
       title:name.replace(/\.[^.]+$/,'').replaceAll('_',' '),group:'Арракіс'})
   }
   const current=tracks[index]
   const resume=!audio.paused||waiting||failed.size===tracks.length
   if(next.length===tracks.length&&next.every((t,i)=>t===tracks[i]))return
   tracks.splice(0,tracks.length,...next)
   bag=[];history=[]
   index=Math.max(0,tracks.indexOf(current))
   render()
   if(tracks[index]!==current)load(Math.max(0,tracks.findIndex(t=>t.src===openingSrc)),resume)
   else if(!list.hidden)scroll()
 }
 function scroll(){
   const item=queue.children[index]
   queue.scrollTop=item.offsetTop-(queue.clientHeight-item.clientHeight)/2
 }
 function expand(open){
   if(location.hash==="#music")return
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
   seek.value=duration?1000*(audio.currentTime||0)/duration:0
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
 function error(){
   failed.add(tracks[index].src)
   for(let d=1;d<tracks.length;d++){
     const i=(index+d)%tracks.length
     if(!failed.has(tracks[i].src))return load(i)
   }
   listen(false)
   $('#record').textContent='Немає доступних треків'
   toggle()
 }
 // An explicit pause must survive later clicks, including switching tabs.
 let waiting=false
 const gestures=['click','touchend','keydown']
 function listen(enable){
   if(waiting===enable)return
   waiting=enable
   for(const type of gestures)document[enable?'addEventListener':'removeEventListener'](type,unlock,true)
 }
 function unlock(e){
   if(e.target.closest?.('.stylus,#play,#prevSong,#nextSong,[data-track],.trailer,[href="#video"]'))return
   if(!cinema.hidden||location.hash==='#video')return
   start()
 }
 function start(){
   if(!cinema.hidden||location.hash==='#video')return
   listen(false)
   const request=generation
   audio.play().catch(e=>{
     if(request!==generation)return
     if(e.name==='NotAllowedError')listen(true)
     else if(e.name!=='AbortError'&&!audio.error)error()
   })
 }
 function load(i,run=true){
   generation++
   queue.children[index].removeAttribute('aria-current')
   index=(i+tracks.length)%tracks.length
   queue.children[index].setAttribute('aria-current','true')
   const t=tracks[index]
   $('#song').textContent=t.title;$('#record').textContent=t.group
   audio.src=t.src+'?v=studio48';tick()
   window.syncRadio(t,index)
   if(!list.hidden)scroll()
   if(run)start()
 }
 queue.onclick=e=>{const row=e.target.closest('[data-track]');if(row){bag=[];history=[];load(+row.dataset.track)}}
 function step(d){
   if(!random||tracks.length===1){
     for(let offset=1;offset<=tracks.length;offset++){
       const candidate=(index+d*offset+tracks.length)%tracks.length
       if(!failed.has(tracks[candidate].src))return load(candidate)
     }
     failed.clear()
     return load(index+d)
   }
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
 play.onclick=()=>{
   if(audio.error){failed.clear();load(index)}
   else if(audio.paused)start()
   else audio.pause()
 }
 audio.onended=()=>step(1)
 audio.onplay=()=>{listen(false);toggle()}
 audio.onpause=toggle
 audio.ontimeupdate=tick
 audio.onloadedmetadata=()=>{
   if(Number.isFinite(audio.duration)&&audio.duration>0){
     tracks[index].time=Math.round(audio.duration)
     queue.children[index].lastChild.textContent=clock(tracks[index].time)
     total()
   }
   tick()
 }
 audio.onplaying=()=>failed.delete(tracks[index].src)
 audio.onerror=()=>{if(audio.error)error()}
 seek.oninput=()=>{if(audio.duration){audio.currentTime=audio.duration*seek.value/1000;tick()}}
 render()
 const opening=tracks.findIndex(t=>t.src===openingSrc)
 volume();load(Math.max(0,opening),false);start()
 discover().catch(()=>{}) // Keep the bundled playlist offline or if directory listing is disabled.
})()
