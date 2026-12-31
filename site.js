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
let album=[],pauseCrest=()=>{},group=0,category='Усі'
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
    if(['#gallery','#house-art'].includes(location.hash)){group=0;category='Усі'}
    home()
  }
  else if(h===4)fremenPage()
  else house(h)
  if(location.hash==='#fremen-suit'){
    const btn=$('.suit-plate')
    btn.scrollIntoView({block:'center',behavior:'instant'})
    openPhoto(0,btn)
  }
  else if(location.hash==='#house-art')$('#house-art').scrollIntoView({behavior:'instant'})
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
function home(){
  $('main').innerHTML=`<section class="hero desert"><div class="lead"><button class="thanks" aria-haspopup="dialog" aria-controls="thanks">Спершу подяка</button><div class="over">DUNE 2027　 /　 DUSHA FORK </div>
  <h1>Арракіс</h1><p>Під піском ворушиться черв’як. Над базою вже чути двигуни. Ваша перша колона везе спайс, за який чотири Доми готові почати війну.</p>
  <p>У цій стратегії в реальному часі ви обираєте Дім, будуєте базу на скелях і ведете війська в бій за пустелю.</p>
  <div class="hero-actions">
  <button class="trailer"><svg aria-hidden="true" viewBox="0 0 40 40"><circle cx="20" cy="20" r="18"/><path d="M16 12v16l13-8z"/></svg>Вступний ролик</button></div></div>
  <div class="greeting">З&nbsp;НОВИМ НАСТУПАЮЧИМ РОКОМ ДРУЗІ</div>
  </section>
  <section id="gallery"><div class="over">Візуальний архів</div><div class="heading"><h2>Галерея</h2><div class="switch"></div></div>
  <div class="filters"></div><div class="grid photos"></div></section>`
  stopReel=desertReel($('.hero.desert'),[...gallery,...houseArt(4),...Array.from({length:20},(_,i)=>desertArt(i+7)),...archive])
  $('.thanks').onclick=()=>$('#thanks').showModal()
  $('.trailer').onclick=()=>{location.hash='video'}
  fill()
}
function fill(){
  const data=group?shots:gallery
  $('.switch').innerHTML=['Художні роботи','Скріншоти гри'].map((v,i)=>`<button aria-pressed="${i===group}">${v} <small>${i?shots.length:gallery.length}</small></button>`).join('')
  document.querySelectorAll('.switch button').forEach((b,i)=>b.onclick=()=>{group=i;category='Усі';fill()})
  const cats=['Усі',...new Set(data.map(p=>p.cat).filter(c=>c!=='Битви'))]
  $('.filters').innerHTML=cats.map(c=>`<button aria-pressed="${c===category}">${c}</button>`).join('')
  document.querySelectorAll('.filters button').forEach(b=>b.onclick=()=>{category=b.textContent;fill()})
  album=data.filter(p=>category==='Усі'||p.cat===category)
  drawRows()
}
const narrow=matchMedia('(max-width:760px)')
narrow.addEventListener('change',()=>{if($('.photos'))drawRows()})
function wideSize(p){return p.w>p.h?'(max-width:760px) 100vw, 50vw':'(max-width:760px) 50vw, 25vw'}
// Some prints include old lettering. Cover just that band without resizing the illustration.
function posterBand(item){
  if(!item.poster)return ''
  const id=Number(item.id),wide=item.w>item.h
  const edge=id===2||[50,51,52].includes(id)?74:id===17||id>=29&&id<=36?76:80
  const layout=wide?' landscape'+(id>=74&&id<=76?' imprinted':''):''
  return `<i class="title-band${layout}" style="--fade:${edge}%" aria-hidden="true"><strong>${item.label}</strong><small>${item.cat}</small></i>`
}
function drawRows(){
  const groups=[]
  for(let i=0;i<album.length;i++){
    const p=album[i],wide=p.w>p.h,limit=(wide?2:4)/(narrow.matches?2:1)
    if(group && p.id==='128'){
      groups.push({wide,limit:1,featured:true,items:[{...p,index:i}]})
      continue
    }
    let row=groups.at(-1)
    if(!row||row.featured||row.items[0].house===undefined&&p.house!==undefined||row.wide!==wide||row.items.length>=limit){
      row={wide,limit,items:[]};groups.push(row)
    }
    row.items.push({...p,index:i})
  }
  $('.photos').innerHTML=groups.map(({items,limit,featured})=>{
    return `<div class="strip${featured?' featured':''}" style="--limit:${limit};--count:${items.length}">`+items.map(p=>{
      const team=teams[p.house]||teams.find((t,i)=>[
        [10,13,14,31,32,39,46,47,49,55,65,81,85],
        [8,29,30,40,50,56,66,86],
        [23,24,33,34,38,41,45,51,57,67,87],
        [15,25,35,36,42,52,54,68,79,88,180]
      ][i]?.includes(+p.id)||p.title.startsWith(t[1]+' · '))
      const name=({'002':'Битва за Арракіс','017':'Мінометник на позиції','025':'Сардаукар у бою','027':'Мінометна обслуга','048':'Підйом вантажу','069':'Туман війни','070':'Фронтальна атака','071':'Танк у завісі','074':'Силуети в тумані','075':'Засідка','076':'Межа видимості'})[p.id]||p.title.replace(/^.*? · /,'').replace('Атрідів','Атрейдесів')
      album[p.index].accent=team?.[2]
      album[p.index].label=name
      const desc=[team?.[1],team?.[1]===p.cat?null:p.cat].filter(Boolean).join(' · ')
      const item=album[p.index]
      item.poster=group===0 && p.house===undefined && !p.diagram
      const picture=`<img src="${p.thumb}?v=qhd39" srcset="${p.thumb}?v=qhd39 ${p.tw}w, ${encodeURI(p.img)}?v=qhd39 ${p.w}w" sizes="${p.id==='128'?'(max-width:760px) 100vw, 70vw':wideSize(p)}" alt="${name}" loading="lazy">`
      const content=item.poster
        ? `<span class="poster-face">${picture}${posterBand(item)}</span>`
        : `<picture>${picture}</picture><span><small>${desc}</small><strong>${name}</strong></span>`
      return `<button class="photo${item.poster?' artwork':''}" style="--ratio:${p.w/p.h};--accent:${team?.[2]||'#f5bd71'}" data-index="${p.index}">${content}</button>`
    }).join('')+'</div>'
  }).join('')
  const firstHouse=album.findIndex(item=>item.house!==undefined)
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
  const title=desertTitles[n-1], path='art/fremen/'+n
  return {id:'dunes-'+n,title,label:title,cat:n>26?'Битви':'Фримени',w:1664,h:936,tw:640,img:path+'.webp',thumb:path+'-sm.webp'+(path.startsWith('art/fremen/')?'?v=dunes50':'')}
}
function houseArt(h){
  const [slug,house,accent]=teams[h]
  return scenes[slug].map(([title,w,height],i)=>{
    const id=slug+'-'+(i+1),path=h===4?'art/fremen/'+(i+1):'art/houses/'+id
    return {id,house:h,title,label:house+' · '+title,cat:house,accent,w,h:height,
      img:path+'.webp',thumb:path+'-sm.webp'+(path.startsWith('art/fremen/')?'?v=dunes50':''),tw:640}
  })
}
const artSets=[0,2,1,3].map(houseArt)
gallery.push(...artSets[0].flatMap((_,i)=>artSets.map(set=>set[i])))
const diagram={id:'fremen',title:'Дистикост і спорядження фримена',cat:'Піхота',diagram:true,w:3344,h:1882,tw:1000,img:'art/fremen-suit.webp',thumb:'art/fremen-suit-sm.webp'}
const archive=gallery.filter(p=>['026','091'].includes(p.id))
for(const p of archive)gallery.splice(gallery.indexOf(p),1)
const ambush=archive.find(p=>p.id==='026')
if(ambush)Object.assign(ambush,{title:'Засідка біля збирача',w:1664,h:936,tw:640,
  img:'art/fremen/ambush.webp',thumb:'art/fremen/ambush-sm.webp',unlettered:true})
gallery.splice(Math.floor(gallery.length/2),0,...[27,28,29,30].map(desertArt))
shots.push(
  {title:'Вибір сектору наступу',cat:'Карта кампанії',img:'art/qhd-ordos-map.webp',thumb:'art/qhd-ordos-map-sm.webp',tw:840,w:2560,h:1440},
  {title:'Авіаудар над дюнами',cat:'Атрейдеси',img:'art/qhd-raid-marker.webp',thumb:'art/qhd-raid-marker-sm.webp',tw:840,w:2560,h:1440}
)
function houseScenes(h){
  const items=houseArt(h)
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
  album=[diagram,...Array.from({length:20},(_,i)=>desertArt(i+7)),
    ...archive.map(p=>({...p,poster:!p.unlettered,label:p.title}))]
  function frame(i){
    const p=album[i]
    return `<button class="sietch-frame ${i===0?'suit-plate':''}" data-index="${i}" aria-label="Збільшити — ${p.title}">
      <img loading="lazy" width="${p.w}" height="${p.h}" alt="${p.title}" src="${p.thumb}" srcset="${p.thumb} ${p.tw}w, ${p.img} ${p.w}w" sizes="${i===0?'96vw':'(max-width:720px) 92vw, 44vw'}">
      ${p.poster?posterBand(p):i===0||p.unlettered?'':'<span>'+p.title+'</span>'}
    </button>`
  }
  $('main').innerHTML=heroPanel(4)+`<section class="sietch">
    <div class="over">Спорядження фримена</div><h2>Дистикост</h2>
    ${frame(0)}
    <div class="over">Галерея</div><h2>Життя серед пісків</h2>
    <div class="sietch-grid">${album.slice(1,21).map((_,i)=>frame(i+1)).join('')}</div>
    <h2>З архіву</h2><div class="sietch-grid archive">${archive.map((_,i)=>frame(i+21)).join('')}</div>
  </section>`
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
    return `<article><button class="portrait" title="Відкрити ілюстрацію та 3D-модель" data-index="${index}"><picture><img loading="lazy" src="${x.img}?v=qhd39" alt="${name}"></picture></button><div class="copy"><h3>${name}</h3><p>${text}</p><dl>${stats.filter(([k,v])=>v>0||k==='Енергія'&&v<0||v==='Спецдія').map(([k,v])=>'<div><dt>'+k+'</dt><dd>'+v.toLocaleString('uk-UA')+'</dd></div>').join('')}</dl>${jump}</div></article>`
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
