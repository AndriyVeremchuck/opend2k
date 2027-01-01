const dialog=$('dialog'), photo=$('.stage img')
const printFrame=$('.print')
photo.onload=()=>printFrame.style.setProperty('--ratio',photo.naturalWidth/photo.naturalHeight)
let enteredFromFullscreen=false
let sequence=[],current=0,caller,startX,moveTime=0,hideTimer
function show(step=0){
  current=(current+step+sequence.length)%sequence.length
  if(sequence===album&&$('.photos')&&Math.floor(current/homePageSize)!==page){
    selectPage(Math.floor(current/homePageSize))
    caller=$('.photo[data-index="'+current+'"]')
  }
  if(sequence===album&&$('.sietch-grid')){
    if(!$('.sietch-grid [data-index="'+current+'"]'))$('.filters').children[Math.floor(current/fremenPageSize)].click()
    if(!caller?.isConnected)caller=$('.sietch-frame[data-index="'+current+'"]')
  }
  const item=sequence[current]
  printFrame.style.setProperty('--accent',item.accent||'inherit')
  printFrame.style.setProperty('--ratio',item.w?item.w/item.h:1)
  window.arrakisView?.(item)
  photo.src=item.img.startsWith('data:')?item.img:item.img+(item.img.startsWith('art/fremen/')?'?v=dunes50':'?v=qhd39')
  photo.alt=item.label||item.title
  $('#caption').textContent=(current+1)+' / '+sequence.length+'　 '+photo.alt+(item.cat&&!photo.alt.includes(item.cat)?'　 ·　'+item.cat:'')
  if(item.source&&item.credit){
    const source=document.createElement('a')
    source.href=item.source;source.target='_blank';source.rel='noopener';source.className='source-credit';source.textContent=item.credit
    $('#caption').append('　',source)
    if(item.licenseUrl){
      const license=document.createElement('a')
      license.href=item.licenseUrl;license.target='_blank';license.rel='noopener';license.className='source-credit';license.textContent='Ліцензія'
      $('#caption').append(' · ',license)
    }
  }
  wake()
}
function wake(){
  dialog.classList.remove('hide')
  clearTimeout(hideTimer)
  hideTimer=setTimeout(()=>dialog.classList.add('hide'),2700)
}
function openPhoto(index,button,items=album){
  enteredFromFullscreen=!!document.fullscreenElement
  sequence=items
  caller=button
  current=index
  show()
  dialog.append($('#player'))
  dialog.showModal()
}
function closePhoto(){
  if(!enteredFromFullscreen&&document.fullscreenElement===document.documentElement)document.exitFullscreen().catch(()=>{})
  window.arrakisView?.(null)
  dialog.close()
  document.body.append($('#player'))
  caller?.focus({preventScroll:true})
  photo.removeAttribute('src')
}
function fullscreen(){
  if(document.fullscreenElement)document.exitFullscreen().catch(()=>{})
  else document.documentElement.requestFullscreen?.().catch(()=>{})
}
if(!document.fullscreenEnabled)$('#full').hidden=true
$('#full').onclick=fullscreen
$('#close').onclick=closePhoto
$('#back').onclick=()=>show(-1)
$('#next').onclick=()=>show(1)
// A drag off a picture, the 3D view or a player control isn't a backdrop click.
const outsidePicture=el=>!el.closest('.print,.hologram,#player,button,a,input,select,textarea,[role="button"]')
let backdropStart=null
dialog.addEventListener('pointerdown',e=>{
  backdropStart=e.isPrimary&&e.button===0&&outsidePicture(e.target)?[e.clientX,e.clientY]:null
},true)
dialog.addEventListener('pointercancel',()=>{backdropStart=null})
dialog.addEventListener('click',e=>{
  const start=backdropStart
  backdropStart=null
  if(start&&outsidePicture(e.target)&&Math.hypot(e.clientX-start[0],e.clientY-start[1])<8)closePhoto()
})
dialog.oncancel=e=>{e.preventDefault();closePhoto()}
dialog.addEventListener('mousemove',wake)
dialog.addEventListener('keydown',e=>{
  if(e.target.closest('#player')&&e.key!=='Escape')return
  if(e.key==='Escape'&&!$('#playlist').hidden){e.preventDefault();$('#fold').click();return}
  if(['ArrowRight','ArrowDown',' ','ArrowLeft','ArrowUp','Escape','Home','End'].includes(e.key)){
    e.preventDefault()
    if(e.key==='Escape')return closePhoto()
    if(e.key==='Home'||e.key==='End'){current=e.key==='Home'?0:sequence.length-1;return show()}
    if(!e.repeat)show(['ArrowLeft','ArrowUp'].includes(e.key)?-1:1)
  }
})
dialog.addEventListener('wheel',e=>{
  if(e.target.closest('#player,.hologram'))return
  e.preventDefault()
  if(performance.now()-moveTime<280||Math.abs(e.deltaY)<2)return
  moveTime=performance.now()
  show(Math.sign(e.deltaY))
},{passive:false})
photo.onpointerdown=e=>{startX=e.clientX}
photo.onpointerup=e=>{
  if(e.button!==0||startX==null)return
  const dx=e.clientX-startX
  show(Math.abs(dx)>36?(dx<0?1:-1):(e.clientX<innerWidth*.32?-1:1))
  startX=null
}
photo.onpointercancel=()=>{startX=null}
photo.oncontextmenu=e=>{e.preventDefault();show(-1)}
document.addEventListener('click',e=>{
  const series=e.target.closest('.series')
  if(series){
    const images=series.closest('.line').querySelectorAll('.portrait')
    return openPhoto(0,series,Array.from(images,el=>album[+el.dataset.index]))
  }
  const button=e.target.closest('[data-index]')
  if(button)openPhoto(+button.dataset.index,button)
})
const cinema=$('#cinema'),film=$('#cinema video'),music=$('#audio')
let resumeMusic=false,visit=0
async function playFilm(){
  const id=visit
  if(!music.paused){resumeMusic=true;music.pause()}
  try{await film.play()}
  catch(e){
    if(id!==visit||e.name==='AbortError')return
    if(e.name==='NotAllowedError'){
      film.muted=true
      try{await film.play()}catch(err){if(id===visit&&err.name!=='NotAllowedError')$('#video-error').hidden=false}
    }else $('#video-error').hidden=false
  }
}
function watchFilm(){
  if(!cinema.hidden)return
  visit++
  cinema.hidden=false
  $('#video-error').hidden=true
  if(!$('#playlist').hidden)$('#fold').click()
  $('#player').hidden=true
  resumeMusic=!music.paused
  film.volume=Number($('#volume').value)/100
  film.muted=music.muted
  film.currentTime=0
  playFilm()
}
function stopFilm(){
  film.pause()
  film.currentTime=0
}
function endFilm(){
  visit++
  stopFilm()
  cinema.hidden=true
  $('#player').hidden=false
  if(resumeMusic)music.play().catch(()=>{})
  resumeMusic=false
}
film.onplay=()=>{
  if(cinema.hidden){stopFilm();return}
  if(!music.paused)resumeMusic=true
  music.pause()
}
music.addEventListener('play',()=>{if(!cinema.hidden)music.pause()})
window.addEventListener('hashchange',()=>{if(dialog.open)closePhoto();render()})
render()
