const $=s=>document.querySelector(s)
// Keep the game menu first in both the grid and the full-screen sequence.
const menuShot=gallery.findIndex(p=>p.id==='128')
if(menuShot!==-1){
  const [item]=gallery.splice(menuShot,1)
  shots.unshift({...item,title:'Вибір Дому',cat:'Меню гри'})
}
const teams=[
 ['atreides','Атрейдеси','#82caff','Срібний орел','Атрейдеси прийшли на Арракіс із водного Каладана. Союз із фрименами дає їм провідників у пустелі. Орнітоптери б’ють із повітря, а звуковий танк пробиває стрій ворога.'],
 ['harkonnen','Харконнени','#ff8270','Бронзовий баран','На Ґ’єді Прайм барон збудував свою владу на важкій промисловості. На Арракісі його заводи випускають броньовані колони. Поки «Спустошувач» ламає оборону, у палаці готують «Руку смерті».'],
 ['ordos','Ордоси','#64e4b0','Смарагдова кобра','Торговці з крижаної Сигми Драконіс купують перемогу за спайс. Ордоси пускають у тил диверсантів, а «Девіатор» на короткий час повертає ворожі машини проти їхніх власників.'],
 ['emperor','Імператор','#ffd371','Золотий лев','Імператор Корріно зіштовхнув Доми в боротьбі за спайс. Тепер на карту поставлено сам трон. Сардаукари тримають лінію, а «Бастіон» прикриває піхоту бронею.']
]
teams.push(['fremen','Фримени','#7be2da','Шай-Хулуд','Фримени бережуть воду в підземних сієчах і ходять піском без ритму. Коли сардаукари входять в ущелину, на гребені вже чекають вершники черва.'])
const tabs=[['arrakis','Арракіс'],teams[0],teams[2],teams[1],teams[3],teams[4],['music','Музика'],['video','Відео']]
const names=['Мала плита','Велика плита','Вітрова пастка','Казарми','Стіна','Переробний завод','Гарматна вежа','Радар','Ракетна вежа','Авіазавод','Завод легкої техніки','Сховище','Завод важкої техніки','Космопорт','Ремонтний цех','Дослідницький центр Ікс','Палац','Будмайданчик']
const info=['Готує фундамент площею 2 × 2 клітинки.','Вкриває бетоном ділянку 3 × 3.','Перетворює вітер пустелі на енергію для бази.','Готують піхоту й фахівців для підтримки загонів.','Перекриває наземний прохід до бази.','Приймає комбайни та перетворює спайс на кредити.','Обстрілює наземні цілі біля периметра.','Відкриває огляд поля бою на мінікарті.','Прикриває підступи до бази та небо над нею.','Забезпечує повітряну підтримку.','Випускає розвідувальні машини та швидке прикриття.','Збільшує запас ресурсів, який може втримати база.','Випускає танки, комбайни й мобільні будмайданчики.','Приймає замовлення на техніку з орбіти. Ціни й запаси змінюються.','Повертає пошкоджену техніку до строю.','Поліпшення відкривають спеціальну техніку та резерви Дому.','Відкриває особливу дію Дому.','Розгортається з МБМ. Виберіть його або натисніть B, щоб відкрити меню споруд.']
const units=['Легка піхота','Ракетник','Інженер','Мінометник','Снайпер','Сардаукар','Гренадер','Фримен','Диверсант','','Трайк','Рейдер','Квад','Комбайн','МБМ','Бойовий танк','Ракетний танк','Облоговий танк','Девіатор','Звуковий танк','Спустошувач','Транспортник','Орнітоптер','Рука смерті','Прихований рейдер']
const roles=['Стрілець для охорони бази й супроводу колон.','Б’є ракетами по броньованих цілях.','Захоплює ворожі споруди та лікує свою піхоту.','Веде навісний вогонь з-за першої лінії.','Стріляє здалеку. У кампанії доступний один на Дім.','Елітний боєць Імператорської гвардії.','Кидає гранати у скупчення ворогів.','Боєць пустелі, якого викликають із палацу.','Проникає у ворожу будівлю й підриває її.','','Швидко розвідує місцевість.','Заходить у тил і переслідує відступаючих.','Супроводжує колони та полює на техніку.','Збирає спайс і відвозить його на переробку.','Розгортається в будмайданчик на скелі.','Утримує передню лінію під вогнем.','Завдає ракетних ударів здалеку.','Обстрілює укріплення з дистанції.','Тимчасово підпорядковує ворожу техніку.','Пускає звукову хвилю вздовж лінії вогню.','Важка машина для прориву оборони.','Переносить техніку над пустелею.','Авіаудар Атрейдесів. Викликається на ціль.','Ракетний удар із палацу Харконненів.','Підходить до цілі під маскуванням.']
let album=[],pauseCrest=()=>{},group=0,page=0
const homeLayouts=new Map()
let stopReel=()=>{}
function render(){
  stopReel()
  stopReel=()=>{}
  pauseCrest()
  pauseCrest=()=>{}
  const movie=location.hash==='#video',studio=location.hash==='#music'
  window.switchRadio(studio)
  if(!cinema.hidden&&!movie)endFilm()
  $('main').hidden=movie
  const h=teams.findIndex(t=>t[0]===(location.hash==='#fremen-suit'?'fremen':location.hash.slice(1))), team=movie?tabs.at(-1):studio?tabs.at(-2):teams[h]||tabs[0]
  document.documentElement.dataset.house=String(h)
  document.documentElement.style.setProperty('--accent',team[2]||'#f5bd71')
  document.title=team[1]+' · OpenD2K'
  $('nav').innerHTML=tabs.map(t=>`<a href="#${t[0]}" ${team===t?'aria-current="page"':''}>${t[1]}</a>`).join('')
  $('nav').insertAdjacentHTML('beforeend',`<a class="github" href="https://github.com/AndriyVeremchuck/opend2k" target="_blank" rel="noopener noreferrer" title="Проєкт на GitHub" aria-label="Проєкт на GitHub (нова вкладка)">
    <svg viewBox="0 0 16 16" fill="currentColor" aria-hidden="true"><path d="M8 0C3.58 0 0 3.58 0 8c0 3.54 2.29 6.53 5.47 7.59.4.07.55-.17.55-.38 0-.19-.01-.82-.01-1.49-2.01.37-2.53-.49-2.69-.94-.09-.23-.48-.94-.82-1.13-.28-.15-.68-.52-.01-.53.63-.01 1.08.58 1.23.82.72 1.21 1.87.87 2.33.66.07-.52.28-.87.51-1.07-1.78-.2-3.64-.89-3.64-3.95 0-.87.31-1.59.82-2.15-.08-.2-.36-1.02.08-2.12 0 0 .67-.21 2.2.82A7.65 7.65 0 0 1 8 3.86c.68 0 1.36.09 2 .27 1.53-1.04 2.2-.82 2.2-.82.44 1.1.16 1.92.08 2.12.51.56.82 1.27.82 2.15 0 3.07-1.87 3.75-3.65 3.95.29.25.54.73.54 1.48 0 1.07-.01 1.93-.01 2.2 0 .21.15.46.55.38A8.013 8.013 0 0 0 16 8c0-4.42-3.58-8-8-8Z"/></svg>
  </a>`)
  $('nav [aria-current]').scrollIntoView({block:'nearest',inline:'center'})
  if(studio){album=[]}
  else if(movie){$('main').replaceChildren();album=[];watchFilm()}
  else if(h<0){
    if(['#gallery','#house-art'].includes(location.hash)){group=0;page=0}
    home()
  }
  else if(h===4)fremenPage()
  else house(h)
  if(location.hash==='#fremen-suit'){
    const i=album.indexOf(diagram)
    $('.filters').children[Math.floor(i/fremenPageSize)].click()
    const btn=$('.sietch-frame[data-index="'+i+'"]')
    btn.scrollIntoView({block:'center',behavior:'instant'})
    openPhoto(i,btn)
  }
  else if(location.hash==='#house-art')($('#house-art')||$('#gallery')).scrollIntoView({behavior:'instant'})
  else if(location.hash==='#gallery')$('#gallery').scrollIntoView({behavior:'instant'})
  else window.scrollTo(0,0)
  if(!movie&&!studio){
    const hint=document.createElement('span')
    hint.className='space-hint'
    hint.textContent='-= PLEASE PRESS SPACE KEY =-'
    $('main > .hero').append(hint)
  }
  syncScrollControls()
}
const toTop=$('#to-top')
toTop.onclick=$('#up').onclick=e=>{
  e.preventDefault()
  $('nav [aria-current]').focus({preventScroll:true})
  const still=matchMedia('(prefers-reduced-motion: reduce)').matches
  window.scrollTo({top:0,behavior:still?'instant':'smooth'})
}
// Keep the arrow clear of the expanded playlist, even after rotating a phone.
new ResizeObserver(([entry])=>{
  toTop.style.setProperty('--deck-height',entry.contentRect.height+'px')
}).observe($('#player'))
function setHintHidden(hidden){
  const hint=$('.space-hint')
  if(hint&&hint.hidden!==hidden)hint.hidden=hidden
}
function syncScrollControls(){
  const scrolled=window.scrollY>0
  setHintHidden(scrolled)
  const hide=!scrolled||$('main').hidden
  if(toTop.hidden!==hide)toTop.hidden=hide
}
window.addEventListener('scroll',syncScrollControls,{passive:true})
window.addEventListener('pageshow',syncScrollControls)
window.addEventListener('keydown',e=>{
  if(e.code==='Space'||e.key===' ')setHintHidden(true)
})
const thanksPanel=$('#thanks')
thanksPanel.addEventListener('click',e=>{
  if(e.target!==thanksPanel)return
  const r=thanksPanel.getBoundingClientRect()
  if(e.clientX<r.left||e.clientX>r.right||e.clientY<r.top||e.clientY>r.bottom)thanksPanel.close()
})
window.addEventListener('hashchange',()=>{if(thanksPanel.open)thanksPanel.close()})
function reflectFullscreen(){
  const button=$('.site-full')
  if(!button)return
  const active=!!document.fullscreenElement
  button.setAttribute('aria-pressed',String(active))
  button.title=active?'Вийти з повноекранного режиму':'Відкрити сайт на весь екран'
  button.setAttribute('aria-label',button.title)
}
document.addEventListener('fullscreenchange',reflectFullscreen)
function archiveBar(home){
  return `<div class="archive-bar">
    <a class="archive-sources" href="gallery-sources.html" target="_blank" rel="noopener">Джерела ілюстрацій</a>
    <div class="filters" role="group" aria-label="Сторінки архіву"></div>
    ${home?'<div class="switch"></div>':''}
  </div>`
}
function home(){
  mixedArt=[...freshOrder(gallery,'art'),choice]
  homeLayouts.clear()
  page=0
  $('main').innerHTML=`<section class="hero desert"><div class="lead"><button class="thanks" aria-haspopup="dialog" aria-controls="thanks">Спершу подяка</button><div class="over">DUNE 2027　 /　 DUSHA FORK </div>
  <h1>Арракіс</h1><p>Під піском ворушиться черв’як. Над базою вже чути двигуни. Ваша перша колона везе спайс, за який чотири Доми готові почати війну.</p>
  <p>У цій стратегії в реальному часі ви обираєте Дім, будуєте базу на скелях і ведете війська в бій за пустелю.</p>
  <div class="hero-actions">
  <button class="trailer"><svg aria-hidden="true" viewBox="0 0 40 40"><circle cx="20" cy="20" r="18"/><path d="M16 12v16l13-8z"/></svg>Вступний ролик</button></div></div>
  <div class="greeting">З&nbsp;НОВИМ 2027&nbsp;РОКОМ ДРУЗІ</div>
  </section>
  <section id="gallery">${archiveBar(true)}<div class="grid photos"></div><div class="filters bottom" role="group" aria-label="Сторінки архіву внизу"></div></section>`
  if(document.fullscreenEnabled){
    const button=document.createElement('button')
    button.className='site-full'
    button.type='button'
    button.innerHTML='<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" aria-hidden="true"><path d="M9 3H3v6m12-6h6v6M3 15v6h6m12-6v6h-6"/><path d="M3 9h6V3m6 0v6h6M3 15h6v6m6 0v-6h6"/></svg>'
    button.onclick=fullscreen
    $('.desert').append(button)
    reflectFullscreen()
  }
  stopReel=desertReel($('.hero.desert'),[...freshOrder([...gallery,...houseArt(4),...fremenArt,choice],'panorama')])
  $('.thanks').onclick=()=>{thanksPanel.showModal();thanksPanel.querySelector('.credits').scrollTop=0}
  $('.trailer').onclick=()=>{location.hash='video'}
  fill()
}
const homePageSize=20,fremenPageSize=20
function fill(){
  const data=group?shots:mixedArt
  $('.switch').innerHTML=['Художні роботи','Скріншоти гри'].map((v,i)=>`<button aria-pressed="${i===group}">${v} <small>${i?shots.length:mixedArt.length}</small></button>`).join('')
  document.querySelectorAll('.switch button').forEach((b,i)=>b.onclick=()=>{group=i;page=0;fill()})
  album=data
  if(!group&&location.hash==='#house-art')page=Math.max(0,Math.floor(album.findIndex(p=>p.house!==undefined)/homePageSize))
  selectPage(page)
}
function pageBar(total,active,select,size){
  const bars=document.querySelectorAll('main .filters')
  const buttons=Array.from({length:Math.ceil(total/size)},(_,j)=>{
    const first=size*j+1,last=Math.min(size*(j+1),total)
    return `<button aria-pressed="${active===j}" data-page="${j}">${first===last?first:first+'–'+last}</button>`
  }).join('')
  for(const bar of bars){
    bar.innerHTML=buttons
    bar.onclick=e=>{
      const button=e.target.closest('[data-page]')
      if(!button)return
      const n=Number(button.dataset.page)
      select(n)
      if(!document.querySelector('dialog[open]')){
        bars[0].children[n].focus({preventScroll:true})
        if(bar!==bars[0])bars[0].scrollIntoView({block:'start',behavior:'instant'})
      }
    }
  }
}
function selectPage(n){
  page=Math.max(0,Math.min(n,Math.ceil(album.length/homePageSize)-1))
  pageBar(album.length,page,selectPage,homePageSize)
  drawRows()
}
const narrow=matchMedia('(max-width:760px)'), compact=matchMedia('(max-width:1100px)')
for(const breakpoint of [narrow,compact])breakpoint.addEventListener('change',()=>{if($('.photos'))drawRows()})
function wideSize(p){return p.w>p.h?'(max-width:760px) 100vw, 50vw':'(max-width:760px) 50vw, 25vw'}
function rowCounts(total,pick,lastMultiple=false){
  const rows=[]
  let left=total
  while(left){
    const preferred=pick(rows.length)
    const count=[preferred,3,2,1].find(n=>n<=left&&
      (n!==1||rows.at(-1)!==1)&&
      !(left===n&&n===1&&lastMultiple)&&
      !(left-n===1&&(n===1||lastMultiple)))||left
    rows.push(count)
    left-=count
  }
  return rows
}
function randomLayout(total,key){
  const choose=()=>{
    const opening=total>=6?shuffled([1,2,3]):[]
    return rowCounts(total,i=>opening[i]||1+Math.floor(Math.random()*3),true)
  }
  let rows=choose()
  try{
    const previous=sessionStorage.getItem(key)
    for(let attempt=0;attempt<8&&rows.join(',')===previous;attempt++)rows=choose()
    sessionStorage.setItem(key,rows.join(','))
  }catch{}
  return rows
}
function artRows(items,offset){
  const hasChoice=items.at(-1)===choice
  const total=items.length-(hasChoice?1:0)
  const key=`home-layout-${group}-${page}`
  if(!homeLayouts.has(key))homeLayouts.set(key,randomLayout(total,key))
  const counts=narrow.matches?Array(total).fill(1):[...homeLayouts.get(key)]
  if(hasChoice)counts.push(1)
  let i=0
  return counts.map(count=>{
    const row={limit:count,focus:count===1,items:items.slice(i,i+count).map((p,n)=>({...p,index:offset+i+n}))}
    i+=count
    return row
  })
}
function cardCaption(group,title){
  return `<span class="art-caption"><small>${group}</small><strong>${title}</strong></span>`
}
function artTeam(p){return teams[p.house]||teams.find((t,i)=>[
        [10,13,14,31,32,39,46,47,49,55,65,81,85],
        [8,29,30,40,50,56,66,86],
        [23,24,33,34,38,41,45,51,57,67,87],
        [15,25,35,36,42,52,54,68,79,88,180]
      ][i]?.includes(+p.id)||p.title.startsWith(t[1]+' · '))}
function drawRows(){
  const offset=page*homePageSize
  const groups=artRows(album.slice(offset,offset+homePageSize),offset)
  $('.photos').innerHTML=groups.map(({items,limit,focus})=>{
    return `<div class="strip${focus?' solo':''}" style="--limit:${limit};--count:${items.length}">`+items.map(p=>{
      const team=artTeam(p)
      const name=({'002':'Битва за Арракіс','017':'Мінометник на позиції','025':'Сардаукар у бою','027':'Мінометна обслуга','048':'Підйом вантажу','069':'Туман війни','070':'Фронтальна атака','071':'Танк у завісі','074':'Силуети в тумані','075':'Засідка','076':'Межа видимості'})[p.id]||p.title.replace(/^.*? · /,'').replace('Атрідів','Атрейдесів')
      album[p.index].accent=team?.[2]
      album[p.index].label=name
      const desc=[team?.[1],team?.[1]===p.cat?null:p.cat].filter(Boolean).join(' · ')
      const item=album[p.index]
      const crop=group||focus?'':(' style="object-position:'+focusPoint(p.img)+'"')
      const picture=`<img${crop} src="${p.thumb}?v=qhd39" srcset="${p.thumb}?v=qhd39 ${p.tw}w, ${encodeURI(p.img)}?v=qhd39 ${p.w}w" sizes="${focus?'(max-width:760px) 100vw, 50vw':wideSize(p)}" alt="${name}" loading="lazy">`
      const content=`<picture>${picture}</picture>${cardCaption(group?desc:team?.[1]||p.cat,name)}`
      return `<button class="photo${group?'':' artwork'}" style="--ratio:${group||focus||p.native||p.img.startsWith('web-art/redraw/')?p.w/p.h:[0,0,1.68,1.32,1.04][limit]};--accent:${team?.[2]||'#f5bd71'}" data-index="${p.index}">${content}</button>`
    }).join('')+'</div>'
  }).join('')
  const firstHouse=album.findIndex((item,i)=>i>=offset&&i<offset+homePageSize&&item.house!==undefined)
  if(firstHouse>=0)$('.photos [data-index="'+firstHouse+'"]').closest('.strip').id='house-art'
}
// Each House has six native widescreen scenes, separate from the poster gallery.
const scenes = {
  "atreides": [
    [
      "Крізь Браму Бурі",
      1664,
      936
    ],
    [
      "Серце іонної станції",
      1664,
      936
    ],
    [
      "Звуковий пролом",
      1664,
      936
    ],
    [
      "Останній щит",
      1664,
      936
    ],
    [
      "Жнива на світанку",
      1664,
      936
    ],
    [
      "Пам’ять Каладана",
      1664,
      936
    ]
  ],
  "harkonnen": [
    [
      "Чорна колона",
      1664,
      936
    ],
    [
      "Ріки ливарні",
      1664,
      936
    ],
    [
      "Рука смерті",
      1664,
      936
    ],
    [
      "Надра Ґ’єді Прайм",
      1664,
      936
    ],
    [
      "Жар",
      1664,
      936
    ],
    [
      "Червоні жнива",
      1664,
      936
    ]
  ],
  "ordos": [
    [
      "Зникнення в дюнах",
      1664,
      936
    ],
    [
      "Потаємний Ікс",
      1664,
      936
    ],
    [
      "Лезо каньйону",
      1664,
      936
    ],
    [
      "Сліди під піском",
      1664,
      936
    ],
    [
      "Резонанс змії",
      1664,
      936
    ],
    [
      "Девіатор",
      1664,
      936
    ]
  ],
  "emperor": [
    [
      "Золота гвардія",
      1664,
      936
    ],
    [
      "Шлях до трону",
      1664,
      936
    ],
    [
      "Бастіон",
      1664,
      936
    ],
    [
      "Імперський двір",
      1664,
      936
    ],
    [
      "Десятина спайсу",
      1664,
      936
    ],
    [
      "Сонце над Арракісом",
      1664,
      936
    ]
  ]
}
// The gallery and the six cards on each house page use the same artwork.
const desertTitles=[
  "Вершник бурі",
  "Блакить Ібаду",
  "Місто під горою",
  "Пастка для Імператора",
  "Зелений сон",
  "На краю затемнення",
  "Збір роси",
  "Сходи сієчу",
  "Хранителька води",
  "Підземне море",
  "Майстерня дистикостів",
  "Ринок прянощів",
  "Сад Лієта",
  "Крок без ритму",
  "Поклик Шай-Хулуда",
  "Крізь Коріоліс",
  "Закам’янілий хребет",
  "Тиша перед ударом",
  "Зоряний компас",
  "Білі обладунки",
  "Засідка на збирач",
  "Бій над ущелиною",
  "Сліди облоги",
  "Крис-ніж",
  "Пам’ять предків",
  "Ранок після бурі",
  "Харконнени · Рука смерті",
  "Атрейдеси · Удар з неба",
  "Ордоси · Зелений туман",
  "Імператор · Десант сардаукарів"
]
scenes.fremen=desertTitles.slice(0,6).map(t=>[t,1664,936])
function desertArt(n){
  const title=desertTitles[n-1], path='art/fremen/'+(n===29?'29-aligned':[7,8,12].includes(n)?n+'-spice-blue':n)
  return {id:'dunes-'+n,title,label:title,cat:n>26?'Битви':'Фримени',w:1664,h:936,tw:n===29||[7,8,12].includes(n)?800:640,native:n===29||[7,8,12].includes(n),img:path+'.webp',thumb:path+'-sm.webp'+(path.startsWith('art/fremen/')?'?v=dunes50':'')}
}
function houseArt(h){
  const [slug,house,accent]=teams[h]
  return scenes[slug].map(([title,w,height],i)=>{
    const id=slug+'-'+(i+1),path=h===4?'art/fremen/'+(i+1):'art/houses/'+(id==='harkonnen-1'?id+'-aligned':id)
    return {id,house:h,title,label:house+' · '+title,cat:house,accent,w,h:height,
      img:path+'.webp',thumb:path+'-sm.webp'+(path.startsWith('art/fremen/')?'?v=dunes50':''),tw:id==='harkonnen-1'?800:640,native:id==='harkonnen-1'}
  })
}
const artSets=[0,2,1,3].map(houseArt)
gallery.push(...artSets[0].flatMap((_,i)=>artSets.map(set=>set[i])))
const diagram={id:'fremen',title:'Дистикост і спорядження фримена',cat:'Піхота',diagram:true,w:3344,h:1882,tw:1000,img:'art/fremen-suit.webp',thumb:'art/fremen-suit-sm.webp'}
const panoramicIds=new Set('002 004 005 006 007 008 010 013 014 015 016 017 020 021 024 025 027 028 030 031 032 033 034 035 036 037 039 040 041 042 043 045 046 047 048 049 050 051 052 053 054 055 056 057 058 059 060 061 062 063 064 065 066 067 068 069 070 071 074 075 076'.split(' '))
for(const p of gallery)if(panoramicIds.has(p.id)){
  Object.assign(p,{w:800,h:450,tw:480,img:'wide/'+p.id+'.webp',thumb:'wide/'+p.id+'-sm.webp'})
}
const archive=gallery.filter(p=>['026','091'].includes(p.id))
for(const p of archive)gallery.splice(gallery.indexOf(p),1)
const knife=archive.find(p=>p.id==='091')
if(knife)Object.assign(knife,{img:'gallery/091-spice-blue.webp',thumb:'gallery/091-spice-blue-sm.webp',w:1664,h:936,tw:800})
const ambush=archive.find(p=>p.id==='026')
if(ambush)Object.assign(ambush,{title:'Засідка біля збирача',w:1664,h:936,tw:800,
  img:'art/fremen/ambush-spice-blue.webp',thumb:'art/fremen/ambush-spice-blue-sm.webp'})
gallery.splice(Math.floor(gallery.length/2),0,...[27,28,29,30].map(desertArt))
gallery.push(...webMainArt)
// Only a new gallery visit starts a new sequence. Keep page and lightbox indices stable.
function shuffled(items){
  const result=items.slice()
  for(let i=result.length-1;i>0;i--){
    const j=Math.floor(Math.random()*(i+1))
    ;[result[i],result[j]]=[result[j],result[i]]
  }
  return result
}
const choice={id:'choice',title:'Зроби свій вибір',cat:'Арракіс',img:'choice.webp',thumb:'choice-sm.webp',w:1664,h:936,tw:960}
function freshOrder(items,section){
  const list=shuffled(items)
  try{
    const key='first-scene-'+section
    if(list.length>1&&list[0].img===sessionStorage.getItem(key)){
      const i=1+Math.floor(Math.random()*(list.length-1))
      ;[list[i],list[0]]=[list[0],list[i]]
    }
    sessionStorage.setItem(key,list[0].img)
  }catch{}
  return list
}
let mixedArt=[]
shots.push(
  {title:'Вибір сектору наступу',cat:'Карта кампанії',img:'art/qhd-ordos-map.webp',thumb:'art/qhd-ordos-map-sm.webp',tw:840,w:2560,h:1440},
  {title:'Авіаудар над дюнами',cat:'Атрейдеси',img:'art/qhd-raid-marker.webp',thumb:'art/qhd-raid-marker-sm.webp',tw:840,w:2560,h:1440}
)
const sietchStories=[
 "Вогники на Арракінській рівнині",
 "Порятунок біля виходу на скелі",
 "Стилгар виходить із тіні",
 "Виклик Джаміса",
 "Сльози за полеглим",
 "Кільця води",
 "Ім’я пустельної миші",
 "Двері Табру",
 "Випробування Превелебної Матері",
 "Спільне видіння",
 "Глибини Каната",
 "Таємні посадки Кайнса",
 "Приманка в пісках",
 "Перша їзда верхи",
 "Збір племен",
 "Федайкіни в засідці",
 "Трофейний орнітоптер",
 "Удар по видобутку спайсу",
 "Пролом у Щитовій стіні",
 "Під прикриттям бурі",
 "Битва за Арракін",
 "Зелена мрія пустелі",
 "Скеля вітрів",
 "Лабіринт проходів",
 "Варта над Ергом",
 "Печера голосів",
 "Сліди без ритму",
 "Майстерня дистикостів",
 "Тінь над караваном",
 "Холодна ніч у Регу",
 "Сіль на світанку",
 "Глечики пам’яті",
 "Спайсовий викид",
 "Піски після битви",
 "Насіння майбутнього",
 "Схованка під водоспадом",
 "Нова зоря над Сієчем",
 "Підземна переробка спайсу",
 "Цілителька сієчу",
 "Вітрова станція водозбору",
 "Караван під блакитним місяцем",
 "Підземний сад",
 "Навігаторка пустелі",
 "Кристали меланжу",
 "Мости сієчу на світанку",
 "Зоряний орієнтир"
].map((title,i)=>{
  const id='sietch-'+(i+1)
  const fixed=id==='sietch-6',blue=[5,8,9,10,16].includes(i+1),path='sietch/'+id+(fixed?'-aligned':blue?'-spice-blue':'')
  return {id,title,label:title,cat:'Фримени',img:path+'.webp',thumb:path+'-sm.webp',w:fixed||blue||i===45?1664:800,h:fixed||blue||i===45?936:450,tw:fixed||blue||i===45?800:480}
})
const fremenArt=[...Array.from({length:20},(_,i)=>desertArt(i+7)),...archive.map(p=>({...p,label:p.title})),...sietchStories,...webFremenArt]
function sampleHouse(h){
  const key='last-gallery-'+teams[h][0]
  const pool=shuffled(h===4?fremenArt:gallery.filter(p=>artTeam(p)===teams[h]))
  const previous=new Set()
  try{
    const last=JSON.parse(sessionStorage.getItem(key))
    if(Array.isArray(last))last.forEach(x=>previous.add(x))
  }catch{}
  const next=pool.filter(p=>!previous.has(p.img)).concat(pool.filter(p=>previous.has(p.img))).slice(0,6)
  try{sessionStorage.setItem(key,JSON.stringify(next.map(p=>p.img)))}catch{}
  return next.map(p=>({...p,accent:teams[h][2],label:p.label||p.title}))
}
function houseScenes(h){
  const items=sampleHouse(h)
  const deck=document.querySelector('.house-scenes')
  for(const [i,item] of items.entries()){
    const card=document.createElement('button')
    card.className='photo scene'
    card.setAttribute('aria-label','Збільшити — '+item.label)
    const img=new Image()
    img.alt=item.label
    img.width=640
    img.height=360
    img.decoding='async'
    img.src=item.thumb
    card.append(img)
    card.onclick=()=>openPhoto(i,card,items)
    deck.append(card)
  }
}

function heroPanel(h){
  const [,title,,totem,desc]=teams[h]
  return `<section class="hero team"><div class="lead"><div class="over">${totem}</div><h1>${title}</h1><p>${desc}</p><div class="house-scenes" role="group" aria-label="Ілюстрації Дому"></div></div><button id="crest" data-house="${h}" aria-label="Відкрити герб"><span class="halo" aria-hidden="true"></span><canvas aria-label="${totem}"></canvas></button></section>`
}
function fremenPage(){
  album=freshOrder([...fremenArt,diagram],'fremen')
  const layouts=new Map()
  function frame(i,count){
    const p=album[i]
    return `<button class="sietch-frame" data-index="${i}" aria-label="Збільшити — ${p.title}">
      <picture><img loading="lazy" width="${p.w}" height="${p.h}" alt="${p.title}" src="${p.thumb}" srcset="${p.thumb} ${p.tw}w, ${p.img} ${p.w}w" sizes="(max-width:760px) 92vw, ${count===1?46:Math.ceil(92/count)}vw">
      </picture>${cardCaption('Фримени',p.title)}
    </button>`
  }
  $('main').innerHTML=heroPanel(4)+`<section class="sietch">
    ${archiveBar(false)}
    <div class="sietch-grid archive"></div><div class="filters bottom" role="group" aria-label="Сторінки архіву фрименів внизу"></div>
  </section>`
  function selectFremen(n){
    const start=n*fremenPageSize
    pageBar(album.length,n,selectFremen,fremenPageSize)
    if(!layouts.has(n)){
      const count=Math.min(fremenPageSize,album.length-start)
      layouts.set(n,randomLayout(count,'fremen-layout-'+n))
    }
    let index=start
    $('.sietch-grid').innerHTML=layouts.get(n).map(count=>`<div class="sietch-row${count===1?' solo':''}" style="--columns:${count}">${Array.from({length:count},()=>frame(index++,count)).join('')}</div>`).join('')
  }
  selectFremen(0)
  houseScenes(4)
  pauseCrest=drawCrest(4)
}

function house(h){
  album=[]
  const [,title]=teams[h],{b,u}=houses[h]
  const unique=['Роса','Жар','Марево','Бастіон'][h]
  const power=['На стоянці ремонтує машину поруч.','З пошкодженнями стріляє швидше.','У русі отримує менше шкоди.','Бере на себе частину шкоди піхоті поруч.'][h]
  const ids=[17,3,10,12,9,...(h===3?[]:[16]),13]
  function card(x,building=false,market=false,producer=false){
    let i=x.id,name=building?names[i]:i===9?unique:units[i],text=building?info[i]:i===9?power:roles[i]
    if(building&&i===16)text=['Викликає загін фрименів.','Запускає ракету «Рука смерті».','Відправляє диверсанта в тил ворога.','У сутичці викликає десант сардаукарів.'][h]
    let index=album.findIndex(p=>p.img===x.img)
    if(index===-1)index=album.push({...x,title:title+' · '+name})-1
    const stats=[[market?'Базова ціна':'Кредити',x.price||'Спецдія'],['Міцність',x.hp],['Енергія',x.power>0?'+'+x.power:x.power],['Огляд',x.sight],['Місткість',x.capacity],['Шкода',x.dmg],['Дальність',x.reach]]
    const jump=building&&i!==17&&ids.includes(i)?
      (producer?'<button class="go-line" data-jump="17">До будмайданчика <span aria-hidden="true">↑</span></button>':
        `<button class="go-line" data-jump="${i}" aria-label="До серії — ${name}">До серії <span aria-hidden="true">↓</span></button>`):''
    return `<article><button class="portrait" title="Відкрити ілюстрацію та 3D-модель" data-index="${index}"><picture><img loading="lazy" src="${x.img}?v=housecolor20270102" alt="${name}"></picture></button><div class="copy"><h3>${name}</h3><p>${text}</p><dl>${stats.filter(([k,v])=>v>0||k==='Енергія'&&v<0||v==='Спецдія').map(([k,v])=>'<div><dt>'+k+'</dt><dd>'+v.toLocaleString('uk-UA')+'</dd></div>').join('')}</dl>${jump}</div></article>`
  }
  function row(i,items){
    const label=({17:'Споруди',3:'Піхота',9:'Авіація',13:'Замовлення',16:'Спецдія'})[i]||'Техніка'
    return `<section class="line" id="line${i}" aria-labelledby="group${i}">
      <div class="series-head">
        <h3 id="group${i}">${names[i]}<span>${label} · ${items.length}</span></h3>
        <button class="series" aria-label="Гортати серію — ${names[i]}">
          <svg viewBox="0 0 24 24" aria-hidden="true"><path d="M6 3h12v18H6zM2 6v12M22 6v12"/><path fill="currentColor" stroke="none" d="m10 8 5 4-5 4z"/></svg>
          Гортати серію
        </button>
      </div>
      <aside>${card(b[i],true,false,true)}</aside>
      <div class="grid">${items.map(x=>card(x,i===17,i===13)).join('')}</div>
    </section>`
  }
  $('main').innerHTML=`${heroPanel(h)}
  <section class="book"><div class="over">Довідник Дому</div><h2>База й війська</h2><p class="model-tip">Натисніть картку, щоб роздивитися ілюстрацію та 3D-модель. Перетягуйте модель, щоб повернути її.</p>
  <p class="note">Базові характеристики на звичайній складності. Огляд і дальність вказано в клітинках, шкоду — до дії броні. Бонуси місії й поліпшення змінюють показники. Доступність залежить від рівня технологій.</p>
  <div class="jump">${ids.map(i=>'<button data-jump="'+i+'">'+names[i]+'</button>').join('')}</div>
  ${row(17,b.slice(0,17))}<h2>Виробництво</h2>
  ${ids.slice(1).map(i=>row(i,u.filter(x=>i===13?x.port:x.prod===i))).join('')}</section>`
  document.querySelectorAll('[data-jump]').forEach(el=>el.onclick=()=>{
    const target=$('#line'+el.dataset.jump)
    target.scrollIntoView()
    target.querySelector('.series').focus({preventScroll:true})
  })
  houseScenes(h)
  pauseCrest=drawCrest(h)
}

// Track the real header after font loading, zoom and orientation changes.
new ResizeObserver(([entry])=>{
  document.documentElement.style.setProperty('--nav-height',entry.target.offsetHeight+'px')
}).observe(document.querySelector('header'))
