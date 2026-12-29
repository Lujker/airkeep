'use strict'
;(() => {
 const root=document.documentElement
 const prefs=new URLSearchParams(location.search)
 const scheme=matchMedia('(prefers-color-scheme: dark)')
 let theme=['dark','light'].includes(prefs.get('theme'))?prefs.get('theme'):'system'
 let ru=(prefs.get('lang')||root.dataset.portable)==='ru'
 const tone=()=>theme==='system'?(scheme.matches?'dark':'light'):theme
 root.dataset.skin=tone()
 root.lang=ru?'ru':'en'
 const icons={
   monitor:'M3 4H21V17H3ZM8 21H16M12 17V21',
   sun:'M12 7a5 5 0 1 0 .01 10A5 5 0 1 0 12 7M12 2V4M12 20V22M2 12H4M20 12H22M5 5L6.4 6.4M17.6 17.6L19 19M5 19L6.4 17.6M17.6 6.4L19 5',
   moon:'M20.5 14.8A9 9 0 0 1 9.2 3.5 9 9 0 1 0 20.5 14.8Z',
   out:'M6 18 18 6M7 6H18V17',
   overview:'M3 3H10V10H3ZM14 3H21V10H14ZM3 14H10V21H3ZM14 14H21V21H14Z',
   chart:'M2 12H7L10 3L14 21L17 12H22',
   terminal:'M4 4H20Q22 4 22 6V18Q22 20 20 20H4Q2 20 2 18V6Q2 4 4 4ZM6 9L9 12L6 15M12 15H17',
   board:'M5 4a2 2 0 1 0 0 4 2 2 0 1 0 0-4M19 4a2 2 0 1 0 0 4 2 2 0 1 0 0-4M5 16a2 2 0 1 0 0 4 2 2 0 1 0 0-4M19 16a2 2 0 1 0 0 4 2 2 0 1 0 0-4M7 6H17M5 8v3q0 3 3 3h8q3 0 3 2M5 16v-1',
   actions:'M3 5a2 2 0 0 1 2-2h14a2 2 0 0 1 2 2v7M3 5v12a2 2 0 0 0 2 2h5M3 8h18M6 5.5h.2M9 5.5h.2M12 11l9 5-4 1-1 4z',
   diagnostics:'M4 18A10 10 0 1 1 20 18H4ZM12 14L17 9M6 12H7M12 6V7M12 14a1 1 0 1 0 .01 0',
   clean:'M16 3L17.8 8.2L23 10L17.8 11.8L16 17L14.2 11.8L9 10L14.2 8.2ZM6 13L7.2 16.8L11 18L7.2 19.2L6 23L4.8 19.2L1 18L4.8 16.8ZM5 3V7M3 5H7',
   bell:'M5 10A7 7 0 1 1 19 10C19 14 21 15 21 17H3C3 15 5 14 5 10ZM10 20Q12 23 14 20',
   expand:'M3 9V3H9M15 3H21V9M21 15V21H15M9 21H3V15',
   left:'M15 5L8 12L15 19',right:'M9 5L16 12L9 19',
   chat:'M4 17A8 8 0 0 1 3 12A9 9 0 1 1 9 20.5L3 22ZM8 10H16M8 14H13',
   reset:'M3 11A9 9 0 1 0 6 5M3 3V9H9',
   folder:'M3 5H9L12 8H21V20H3ZM3 11H21',
   down:'M12 3V15M6 10L12 16L18 10M4 16V21H20V16',
   heart:'M12 21L3.7 12.5C-1 6.5 6 0 12 6C18 0 25 6.5 20.3 12.5Z',
   close:'M6 6L18 18M6 18L18 6'
 }
 const captions={
   overview:['See your hardware, running distributions and busiest apps in one place. Rearrange the widgets to put what matters first.',
     'Оборудование, работающие среды и самые требовательные приложения на одном экране. Перетащите важные виджеты наверх.'],
   resources:['Inspect a spike, compare two process snapshots or pause the event list while new data keeps coming in.',
     'Изучите пик нагрузки, сравните два снимка процессов или поставьте список событий на паузу. Сбор данных продолжится.'],
   wsl:['Check one distribution, open its terminal or browse files. A manual stop keeps Airkeep from restarting it.',
     'Откройте терминал и файлы нужной среды. После ручной остановки Airkeep не запустит её снова до вашего решения.'],
   board:['Connect Windows sign-in, WSL and your own steps. Select a connection to adjust timing, then simulate before applying.',
     'Свяжите вход в Windows, WSL и свои действия. Укажите задержку на линии и проверьте сценарий перед применением.'],
   actions:['Pick a field on a site or record buttons in a Windows app. Check the sequence and decide which steps an agent can use in a draft.',
     'Выберите поле на сайте или запишите нажатия кнопок в приложении Windows. Проверьте порядок и решите, какие действия разрешить агенту для черновика.'],
   diagnostics:['Compare Windows, WSL and Airkeep over the same period. Breaks in the charts show where samples are missing.',
     'Сравните затраты Windows, WSL и Airkeep за один период. Пропуски на графике показывают, где замеров не было.'],
   cleanup:['Review the exact temporary files, exclude anything you need and check the result in bytes. Deletion requires confirmation.',
     'Проверьте список временных файлов и исключите нужные. Удаление требует подтверждения. В итоге видно, сколько байт удалено.'],
   inbox:['Follow a task, see when a service recovered or reply to a connected agent. Pin a message or set it aside until later.',
     'Следите за задачей, узнайте, когда восстановилась служба, или ответьте агенту. Сообщение можно закрепить или отложить.']
 }
 function begin(){
  const $=id=>document.getElementById(id)
  const all=sel=>[...document.querySelectorAll(sel)]
  const entries=all('[data-ru]').map(el=>[el,el.textContent,el.dataset.ru])
  const labels=all('[data-label]').map(el=>[el,el.getAttribute('aria-label'),el.dataset.label])
  const slides=all('[data-demo]')
  const embedded=$('air-screens')?JSON.parse($('air-screens').textContent):null
  $('air-screens')?.remove()
  const dialog=document.querySelector('dialog'),view=document.querySelector('.viewport')
  const t=(en,other)=>ru?other:en
  let index=Math.max(0,slides.findIndex(x=>x.dataset.demo===prefs.get('view')))
  let answer=null,zoom=false
  for(const node of all('[data-icon]')){
   node.setAttribute('aria-hidden','true')
   node.innerHTML='<svg viewBox="0 0 24 24" focusable="false"><path d="'+icons[node.dataset.icon]+'"/></svg>'
  }
  function bookmark(){
    if(location.protocol==='file:'||location.protocol==='data:')return
    const url=new URL(location.href)
    for(const [k,v] of [['lang',ru?'ru':''],['view',index?slides[index].dataset.demo:''],['theme',theme==='system'?'':theme]])
      if(v)url.searchParams.set(k,v)
      else url.searchParams.delete(k)
    try{history.replaceState(null,'',url)}catch{}
  }
  function size(actual){
    zoom=actual
    $('zoom').setAttribute('aria-pressed',zoom)
    dialog.classList.toggle('zoomed',zoom)
    view.scrollTo(0,0)
  }
  function display(n,user=false){
    index=(n+slides.length)%slides.length
    const active=slides[index],name=active.dataset.demo
    const file='airkeep-'+name+'-'+tone()+(ru?'-ru':'')+'.png'
    const source=embedded?embedded[file]:file
    slides.forEach(el=>el.setAttribute('aria-pressed',el===active))
    $('index').textContent=String(1+index).padStart(2,'0')
    $('caption').textContent=captions[name][Number(ru)]
    $('dialogTitle').textContent=active.textContent
    const alt='Airkeep · '+active.textContent+' · '+t('sample data','тестовые данные')
    const image=$('screen')
    image.alt=alt
    if(image.getAttribute('src')!==source)image.src=source
    if(dialog.open){
      $('full').alt=alt
      $('full').src=image.src
      size(false)
    }
    if(user)bookmark()
  }
  function drawAnswer(){
    $('answered').hidden=!answer
    $('question').hidden=!!answer
    $('taskTitle').textContent=answer?t('Reply saved','Ответ выбран'):t('Agent question','Вопрос агента')
    $('reply').textContent=answer==='day'?t('Compare with yesterday','Сравнить со вчерашним днём'):t('Compare with last week','Сравнить с прошлой неделей')
  }
  function update(user=false){
    root.lang=ru?'ru':'en'
    root.dataset.skin=tone()
    document.title='Airkeep · '+t('Your PC, in focus','Ваш ПК в деталях')
    $('lang').textContent=ru?'EN':'RU'
    $('lang').lang=ru?'en':'ru'
    $('lang').setAttribute('aria-label',ru?'Switch to English':'Переключить на русский')
    for(const [el,en,other] of entries)el.textContent=t(en,other)
    for(const [el,en,other] of labels){
      el.setAttribute('aria-label',t(en,other))
      if(el.matches('button'))el.title=t(en,other)
    }
    const demoRoot=root.hasAttribute('data-portable')?'https://lujker.github.io/wsl-pulse/':''
    $('tryDemo').href=demoRoot+'demo.html#'+(ru?'ru':'en')+'/home'
    for(const el of all('[data-guide]')){
      const dir=location.protocol==='file:'&&!root.hasAttribute('data-portable')?'guides/':'https://github.com/Lujker/wsl-pulse/blob/main/docs/guides/'
      el.href=dir+el.dataset.guide+(ru?'.ru.md':'.md')
    }
    for(const el of all('[data-tone]'))el.setAttribute('aria-pressed',el.dataset.tone===theme)
    drawAnswer()
    display(index,user)
  }
  $('screen').addEventListener('load',()=>{$('screen').classList.add('changing')})
  $('screen').addEventListener('animationend',()=>{$('screen').classList.remove('changing')})
  for(const el of all('[data-tone]'))el.onclick=()=>{theme=el.dataset.tone;update(true)}
  $('lang').onclick=()=>{ru=!ru;update(true)}
  scheme.addEventListener('change',()=>{if(theme==='system')update()})
  slides.forEach((el,i)=>el.onclick=()=>display(i,true))
  for(const el of all('[data-step]'))el.onclick=()=>display(index+Number(el.dataset.step),true)
  $('views').onkeydown=e=>{
    if(!['ArrowRight','ArrowLeft','Home','End'].includes(e.key))return
    e.preventDefault()
    display(e.key==='Home'?0:e.key==='End'?slides.length-1:index+(e.key==='ArrowRight'?1:-1),true)
    slides[index].focus({preventScroll:true})
  }
  $('open').onclick=()=>{
    if(!dialog.showModal){location.href=$('screen').src;return}
    dialog.showModal()
    display(index)
  }
  $('close').onclick=()=>dialog.close()
  $('zoom').onclick=$('full').onclick=()=>size(!zoom)
  dialog.onclick=e=>{if(e.target===dialog)dialog.close()}
  dialog.onkeydown=e=>{
    if(!zoom&&['ArrowLeft','ArrowRight'].includes(e.key)){
      e.preventDefault()
      display(index+(e.key==='ArrowRight'?1:-1),true)
    }
  }
  for(const el of all('[data-island]'))el.onclick=()=>{
    for(const a of all('[data-island]'))a.setAttribute('aria-pressed',a===el)
    for(const a of all('[data-panel]'))a.hidden=a.dataset.panel!==el.dataset.island
  }
  for(const el of all('[data-answer]'))el.onclick=()=>{
    answer=el.dataset.answer
    drawAnswer()
    $('again').focus({preventScroll:true})
  }
  $('again').onclick=()=>{answer=null;drawAnswer();all('[data-answer]')[0].focus({preventScroll:true})}
  update()
 }
 if(document.readyState==='loading')document.addEventListener('DOMContentLoaded',begin,{once:true})
 else begin()
})()
