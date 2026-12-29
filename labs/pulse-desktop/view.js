// Both the desktop and the window read the same in-memory objects.
const langRu=()=>lang()==='ru'
const btn=(a,t,k='',cls='',hint='',attr='')=>cmd(a,(k?I(k,15):'')+esc(t),'btn '+cls,hint,attr)
const note=(text,k='about')=>'<aside class="notice">'+I(k,16)+'<span>'+esc(text)+'</span></aside>'
const divider='<i class="divider"></i>'
const flag=(a,k,h,on)=>ib(a,k,h,on?'on':'')
const nowRunning=()=>S.guests.filter(g=>g.on).length
const openLabel=()=>L('Open','Открыть')
const pauseLabel=()=>L('Pause','Пауза')
const restoreLabel=()=>L('Restore','Вернуть')
const cancelLabel=()=>L('Cancel','Отмена')
const noData=()=>L('No data','Нет данных')
const chosen=(a,b)=>a===b?'on':''
const progress=(n,c='sky')=>'<div class="progress '+c+'" role="progressbar" aria-valuenow="'+n+'" aria-valuemin="0" aria-valuemax="100" aria-label="'+L('Progress','Ход операции')+'"><i style="width:'+n+'%"></i></div>'
const inputSearch=(id,h,value='',cls='')=>'<label class="finder '+cls+'">'+I('search',17)+'<input autocomplete="off" spellcheck="false" type="search" id="'+id+'" placeholder="'+esc(h)+'" aria-label="'+esc(h)+'" value="'+esc(value)+'"></label>'
const empty=message=>'<div class="empty">'+esc(message)+'</div>'
const backLabel=()=>L('Back','Назад')
const resizeLabel=()=>L('Maximize','Развернуть')
const closeLabel=()=>L('Close','Закрыть')
const starts=()=>L('Start','Пуск')
const quickLabel=()=>L('Quick settings','Быстрые настройки')
const desktopLabel=()=>L('Desktop panel','Панель рабочего стола')
const visuals=()=>L('Appearance','Оформление')
const settingsLabel=()=>pageName('settings')
const layoutLabel=()=>L('Layout','Раскладка')
const prefsTabs=()=>[desktopLabel(),visuals(),L('Applications','Приложения'),L('Access','Доступ')]
const switchNames=()=>({glass:L('Transparency','Прозрачность'),motion:L('Motion','Анимация'),high:L('High contrast','Высокий контраст'),privacy:L('Hide private content','Скрыть личные данные'),
 localWindows:L('Show windows from this display only','Окна только с этого экрана'),zoom:L('Enlarge on hover','Увеличение при наведении'),top:L('Place at top','Расположение сверху'),autoHide:L('Hide panel until hover','Скрывать до наведения'),separators:L('Dividers','Разделители'),crowd:L('More applications','Больше приложений'),quiet:L('Do not disturb','Не беспокоить'),
 eco:L('Save energy','Экономия заряда'),rate:L('Keep awake','Не засыпать'),wifi:'Wi-Fi',bluetooth:'Bluetooth',sound:L('Sound','Звук')})
const applyTheme=()=>{
 const c=cfg(),root=document.documentElement
 root.lang=lang()
 root.className=[nightly()?'':'light',c.glass?'':'solid',c.high?'hc':'',c.motion?'':'still',c.top&&!S.original?'topDock':'',c.zoom&&c.motion?'enlarge':'',S.original?'stock':c.layout.toLowerCase(),privacy()?'private':''].join(' ')
 root.style.setProperty('--radius',c.radius+'px')
 el('sky').className='wall'+c.wall
}
function drawLab(){
 const c=cfg(),switches=switchNames()
 el('lab').innerHTML='<div>'+cmd('pop:help',pad('pulse',22)+'<b>Airkeep Desktop</b>'+pill(L('Demo','Макет'))+'<kbd>F1</kbd>','badge',L('Start here · Four walkthroughs','С чего начать · Четыре маршрута'))+'</div>'+
 '<div>'+split('layout',layouts,layouts.indexOf(c.layout))+divider+
 ib('wall','wall',L('Change background','Сменить фон'))+ib('theme',nightly()?'sun':'moon',L('Change theme','Сменить тему'))+
 flag('flip:glass','stack',switches.glass,c.glass)+flag('flip:motion','movement',switches.motion,c.motion)+
 flag('flip:crowd','braces',switches.crowd,c.crowd)+flag('flip:privacy','shield',switches.privacy,privacy())+
 divider+btn('lang',langRu()?'EN':'RU','','',langRu()?'English':'Русский')+
 ib('reset','back',L('Reset demo','Сбросить макет'))+'</div>'+
 '<div>'+btn('origin',S.original?L('Show Airkeep','Показать Airkeep'):L('Back to Windows','Вернуть Windows'),S.original?'pulse':'desk','',(S.original?L('Show Airkeep','Показать Airkeep'):L('Back to Windows','Вернуть Windows'))+' · Esc')+'</div>'
}
function drawChrome(){
 const c=cfg()
 el('window').classList.toggle('max',S.max)
 el('window').hidden=S.min
 el('title').innerHTML='<div class="brand">'+pad('pulse',26)+'Airkeep</div>'+
 (S.previous?ib('return','left',backLabel()+' · Alt+←'):'')+
 cmd('pop:launch',I('search',14)+'<span>'+L('Find a command or object','Команда или объект')+'</span><kbd>Ctrl K</kbd>','find')+
 '<div class="h push title-actions">'+ib('emergency','emergency',L('Stop WSL and Docker','Завершить WSL и Docker'),'emergency')+
 ib('page:permissions','shield',L('Permissions','Разрешения'))+flag('always','pin',L('Always on top','Поверх других окон'),S.top)+
 ib('min','min',L('Minimize','Свернуть'))+ib('size',S.max?'restore':'max',S.max?restoreLabel():resizeLabel())+
 ib('min','close',L('Hide Airkeep','Скрыть Airkeep'),'winclose')+'</div>'
 el('nav').setAttribute('aria-label',L('Airkeep pages','Разделы Airkeep'))
 el('nav').innerHTML=ids.slice(0,9).map((id,i)=>(i===7?'<i class="divide"></i>':'')+ib('page:'+id,id,pageName(id)+' · Alt+'+(i+1),chosen(S.screen,id),19)).join('')+
 '<div class="h push">'+cmd('page:feed',I('bell',17)+'<span>'+activityTitle()+'</span>'+countBadge(),'feedBtn '+chosen(S.screen,'feed'),activityTitle()+' · Alt+N')+'</div>'
 el('status').innerHTML=dot(nowRunning()?'green':'slate')+'<span>'+nowRunning()+' / '+S.guests.length+' WSL</span><span class="footSeparator">·</span><span class="footDetail">'+L('Demo data','Тестовые данные')+'</span>'+
 cmd('page:settings',I('sliders',13)+esc(profiles()[c.profile]),'link')+
 '<span class="push cut">'+(S.workDraft?L('Unsaved layout','Раскладка не сохранена'):trialActive()?L('Trial in progress','Пробный режим'):S.draft?L('Draft saved locally in the demo','Черновик сохранён в макете'):'')+'</span>'+
 '<span>'+I('clock',13)+'</span><span>2 '+L('s','с')+'</span>'+ib('hold',S.stopped?'play':'pause',S.stopped?L('Resume','Продолжить'):pauseLabel(),S.stopped?'on':'',13)
}
function countBadge(){
 return unread()?'<span class="bubble">'+unread()+'</span>':''
}
const head=(k,actions='',d='')=>'<div class="pageHead"><div><h1>'+esc(k)+'</h1>'+(d?'<p>'+esc(d)+'</p>':'')+'</div><div class="h push wrap">'+actions+'</div></div>'
function drawWindow(reset=false){
 const target=el('view'),key=S.screen,old=reset?0:target.scrollTop
 const canvas=!reset&&key==='board'&&$('.canvas'),left=canvas?.scrollLeft,top=canvas?.scrollTop
 drawChrome()
 if(key!=='resources'&&S.extras){S.extras=null}
 const pages={home:overview,wsl:guestPage,resources:resourcePage,services:servicePage,startup:startupPage,board:boardPage,opt:diagnosis,settings:preferences,about:aboutPage,feed:feedPage}
 el('window').setAttribute('aria-label','Airkeep · '+pageName(key))
 target.innerHTML='<div class="page screen-'+key+'">'+pages[key]()+'</div>'
 target.scrollTop=old
 if(canvas) $('.canvas')?.scrollTo(left,top)
 const table=el('processTable')
 if(table){table.scrollTop=S.procScroll||0;drawProcessRows()}
 if(el('serviceTable'))paintServiceList(true)
}
function drawOther(){
 const x=S.windows.find(w=>w.id===S.active),f=el('other')
 f.hidden=!x||x.id==='pulse'
 f.className='glass'
 if(f.hidden){f.innerHTML='';return}
 f.innerHTML='<div class="h">'+pad(x.app)+label(privacy()?masked():x.title,apps()[x.app][0])+ib('desktop','min',L('Minimize','Свернуть'))+
 ib('closeWin:'+x.id,'close',closeLabel())+'</div><div class="empty grow mockBody">'+pad(x.app,60)+
 '<h2>'+esc(apps()[x.app][0])+'</h2><p>'+L('Sample window · nothing launched','Пример окна · программа не запускалась')+'</p>'+
 '<div class="actions">'+btn('process:'+x.id,pageName('resources'),'resources')+btn('page:'+S.screen,'Airkeep','pulse','primary')+'</div></div>'
}
function drawUI(reset=false){
 applyTheme();drawLab();drawWindow(reset);drawOther();drawDock()
 if(S.panel)fillPopup()
 else if(!el('floater').hidden){el('floater').hidden=true;el('floater').innerHTML=''}
}

function dials(select=''){
 return '<div class="dials">'+baseDials().map(([id,t,n,unit,desc,shade],i)=>
 cmd('metric:'+id,'<div class="h">'+I(id,16)+'<b>'+t+'</b><small class="push">'+(i===1?'16 GB':i===0||i===4?'100%':'10 MB/s')+'</small></div>'+
 '<strong>'+(S.empty?'—':Number(n).toLocaleString(lang()))+'<small>'+(S.empty?'':esc(unit))+'</small></strong><small class="cut">'+esc(S.empty?noData():desc)+'</small>'+(S.empty?'':chart(i+S.overview*3)),
 'card dial '+shade+(id===select?' focused':''),t+' · '+['5 min','1 h','24 h'][S.overview])).join('')+'</div>'
}
function equipment(){
 const list=[['cpu','sky','Intel Core i7','4 / 8 · 2.8 GHz'],['ram','violet','16 GB DDR4','3200 MT/s'],['disk','amber','NVMe SSD','512 GB · C'],
 ['wifi','green','Wi-Fi 6','780 Mbps'],['gpu','rose','Iris Xe Graphics',L('Integrated','Встроенная')]]
 return '<div class="card devices">'+list.map(([k,c,t,d])=>cmd('metric:'+(k==='wifi'?'net':k),I(k,18)+label(S.empty?noData():t,S.empty?'':d),'device tintIcon '+c,t+' · '+d)).join('')+'</div>'
}
const guestState=g=>g.busy?L('Working','Операция'):g.on?L('Running','Работает'):L('Stopped','Остановлен')
const guestStatus=g=>dot(g.busy?'amber':g.on?'green':'slate')+guestState(g)
function guestTable(){
 return '<div class="card guestTable">'+titleBar(L('Distributions','Дистрибутивы'),btn('guestTab:catalog',L('Catalog','Каталог'),'plus','link'))+
 (!S.guests.length?empty(L('No distributions. Open the catalog to try installing one.','Дистрибутивов нет. Откройте каталог для пробной установки.')):
 '<div class="guestGrid head"><span>'+L('Name','Имя')+'</span><span>'+L('Status','Состояние')+'</span><span>CPU</span><span>'+L('Memory','Память')+'</span><span>'+pageName('services')+'</span><span></span></div>'+
 S.guests.map(g=>cmd('guest:'+g.id,'<span>'+glyph(g.icon,g.color,26)+'<span class="cut">'+esc(g.name)+'</span></span><span>'+guestStatus(g)+'</span>'+
 '<span>'+(g.on&&!S.empty?g.cpu+'%':'—')+'</span><span>'+(g.on&&!S.empty?units(g.mem/1024,'GB'):'—')+'</span><span>'+(g.on&&!S.empty?g.units:'—')+'</span>'+I('right',14),
 'guestGrid',g.name+(g.held?' · '+L('Manual stop','Остановлен вручную'):''))).join(''))+'</div>'
}
function miniCards(){
 const items=[['page:resources','resources','sky',L('Top consumer','Главный потребитель'),S.empty?noData():privacy()?masked():L('Browser · 1.8 GB','Браузер · 1,8 ГБ')],
 ['page:opt','clock','violet',L('Last 5 minutes','Последние 5 минут'),S.empty?noData():S.stage==='restored'?L('Reverted','Отменено'):L('WSL +820 MB','WSL +820 МБ')],
 ['page:board','board','green',pageName('board'),S.draft?L('1 draft · disabled','1 черновик · выкл.'):L('2 running · 1 scheduled','2 активны · 1 по таймеру')]]
 return '<div class="dashBottom">'+items.map(([a,i,c,t,d])=>cmd(a,glyph(i,c,30)+label(t,d),'card miniCard '+c)).join('')+'</div>'
}
const homePieces=['graphs','equipment','work','summary']
const homeLabels=()=>[L('Charts','Графики'),L('Hardware','Оборудование'),L('WSL and events','WSL и события'),L('Insights','Сводка')]
function overview(){
 const edit=S.organize,groups=S.order||homePieces
 return head(pageName('home'),cmd('chartRange',S.empty?noData():[L('Last 5 min','За 5 минут'),L('Last hour','За час'),L('Last day','За сутки')][S.overview]+I('down',12),'link')+btn('organize',edit?L('Done','Готово'):L('Widgets','Виджеты'),edit?'ok':'sliders',edit?'primary':''))+
 groups.map((group,i)=>{
  const at=homePieces.indexOf(group),move=edit?'<div class="h orderRow" draggable="true" data-order="home:'+i+'">'+I('point',15)+'<b>'+homeLabels()[at]+'</b>'+
 '<span class="push"></span>'+ib('widget:'+i+':-1','up',L('Move up','Выше'))+ib('widget:'+i+':1','down',L('Move down','Ниже'))+'</div>':''
  const view=at===0?dials():at===1?equipment():at===2?'<div class="grid">'+guestTable()+
 '<section class="card activityPeek">'+titleBar(activityTitle(),cmd('page:feed',L('All events','Все события')+I('right',13),'link'))+
 (S.events.length?S.events.slice(0,3).map(e=>eventRow(e,'summary')).join(''):empty(L('No events','Нет событий')))+'</section></div>':miniCards()
  return edit?'<div class="editSection" data-drop="home:'+i+'">'+move+view+'</div>':view
 }).join('')
}
function eventIcon(e,size=28){
 return e.id==='ram'?glyph('ram',S.stage==='restored'?'green':'amber',size):
 e.id==='service'?glyph('alert','rose',size):e.id==='rollback'?glyph('back','green',size):pad(e.app,size)
}
function eventRow(e,where=''){
 const [t,d]=eventText(e)
 return row((where==='summary'?'focusEvent:':'showEvent:')+e.id,eventIcon(e),t,d,
 '<span class="eventMeta"><small>'+e.time+'</small>'+(e.unread?dot('sky'):'')+'</span>',S.pin===e.id&&where!=='summary'?'on':'')
}
const focusItems=()=>privacy()?[]:ActivityModel.focusQueue(S.events,S.pinned)
function middleContent(rows=focusItems(),dir=0){
 const e=rows.find(x=>x.id===S.floating)||rows[0]
 const [title,detail]=privacy()?[masked(),activityTitle()]:e?eventText(e):[activityTitle(),L('All caught up','Пока тихо')]
 const subtext=e?.answer?L('Replied','Ответ отправлен'):e?.id==='ask'?L('Agent A · waiting','Агент A · ждёт ответа'):detail
 const line=typeof e?.progress==='number'?progress(e.progress):'<small>'+esc(subtext)+'</small>'
 const at=rows.length>1?(rows.indexOf(e)+1)+'/'+rows.length:''
 const hint=activityTitle()+' · '+title+(at?' · '+at+' · '+L('Wheel or ↑ ↓ to browse','Колесо или ↑ ↓ для просмотра'):'')
 const pager=at?'<span class="focusPosition" aria-hidden="true">'+at+'</span>':I('up',12)
 const icon=e?eventIcon(e,26):glyph(privacy()?'shield':'bell','sky',26)
 const effect=dir>0?' enterNext':dir<0?' enterPrev':''
 return {hint,body:icon+'<span class="label'+effect+'"><strong>'+esc(title)+'</strong>'+line+'</span>'+pager}
}
function refreshMiddle(rows,dir){
 const b=$('#middle button')
 if(!b)return
 const {body,hint}=middleContent(rows,dir)
 b.innerHTML=body
 b.dataset.tip=hint
 b.setAttribute('aria-label',hint)
}
function drawDock(){
 drawBarContents()
 decorateBar()
 showPanelPreview()
}
function drawBarContents(){
 const elDock=el('desktop')
 if(S.original){
  elDock.innerHTML='<div class="native">'+I('start',20)+I('search')+ib('page:'+S.screen,'pulse','Airkeep')+'<span>'+L('Windows · simulation','Windows · имитация')+'</span>'+btn('origin','Airkeep Desktop','pulse','primary')+'</div>'
  return
 }
 const c=cfg(),widthAvailable=availableWidth(),small=widthAvailable<1180||c.layout==='Minimal',tiny=widthAvailable<880
 const show=m=>c.modules.includes(m)||m==='apps'&&S.min
 const current=S.windows.find(w=>w.id===S.active)?.app
 const groups=WindowIndex.windowsIndex(activeWindows(),0).groups
 const opened=w=>groups.get(w)||[]
 const source=visibleApps()
 const count=show('apps')?Math.max(1,Math.floor(((Math.min(1640,widthAvailable-24)-Math.min(270,Math.max(196,widthAvailable*.18)))/2-(tiny?146:small?219:286))/40)):0
 const overflow=source.length>count
 const visible=widthAvailable<=555&&source.includes('pulse')?['pulse']:source.slice(0,Math.max(count,1))
 const priority=S.min?'pulse':current
 if(widthAvailable>555&&show('apps')&&source.includes(priority)&&!visible.includes(priority))visible[visible.length-1]=priority
 const start='<div class="island">'+cmd('pop:launch',I('start',22),'ib startBtn '+chosen(S.panel,'launch'),starts()+' · Ctrl+K')+
 (!tiny&&c.layout!=='Minimal'?ib('pop:launch','search',L('Search','Поиск')):'')+'</div>'
 const group=show('apps')?'<div class="island appGroup">'+visible.map(k=>{
   const n=opened(k).length
   const hot=!privacy()&&k==='editor'&&itemById('build')?.progress<100
   const progressBar=hot?'<i class="appProgress" style="--pct:'+itemById('build').progress+'%"></i>':''
   const attention=!privacy()&&k==='pulse'&&itemById('ask')&&!itemById('ask').answer?'<i class="askDot"></i>':''
   return cmd('app:'+k,pad(k,23)+progressBar+attention+(n>1?'<span class="appCount">'+n+'</span>':''),
     'app '+(n?'shown ':'')+(current===k?'chosen':''),apps()[k][0]+(n?' · '+n:'')+(hot?' · '+itemById('build').progress+'%':'')+(attention?' · '+L('Question','Вопрос'):''),
     'data-app="'+k+'" draggable="true" aria-haspopup="dialog"')
 }).join('')+(overflow?ib('pop:more','more',L('More windows','Ещё окна')):'')+'</div>':''
 const wsl=show('wsl')&&!tiny?'<div class="island">'+cmd('pop:guests',I('terminal',17)+(!small?'<b>WSL</b>':'')+dot()+'<strong>'+nowRunning()+'</strong>','guestStat','WSL')+'</div>':''
 const focus=middleContent()
 const middle='<div class="island" id="middle">'+cmd('pop:visits',focus.body,'',focus.hint,'aria-haspopup="dialog" aria-keyshortcuts="ArrowUp ArrowDown PageUp PageDown"')+'</div>'
 let width=widthAvailable-(c.layout==='Minimal'?350:510)
 const countMeters=width<640?1:width<830?2:3
 const hiddenMeters=show('metrics')&&(tiny||c.layout==='Minimal'||c.widgets.length>countMeters)
 const metrics=show('metrics')&&c.widgets.length&&!tiny&&c.layout!=='Minimal'?'<div class="island miniMeters">'+c.widgets.slice(0,countMeters).map(k=>{
  const i=baseDials().findIndex(a=>a[0]===k),[id,t,n,,desc,shade]=baseDials()[i]
  return cmd('metric:'+id,(!small?chart(i,true):'')+'<b class="tint">'+(S.empty?'—':i===1?'79%':i===3?'1.8 MB/s':i===2?'7.4 MB/s':n+'%')+'</b>',shade,t+' · '+desc)
 }).join('')+'</div>':''
 const sys='<div class="island rightTray">'+(hiddenMeters&&!tiny?ib('pop:widgets','more',L('More widgets','Ещё виджеты')):'')+(!tiny?ib('pop:tray','up',L('Tray and tools','Трей и инструменты')):'')+
 cmd('pop:settings',(tiny?'':I(c.wifi?'wifi':'globe',16))+I(c.sound?'volume':'mute',16)+(!small?I('battery',17):''),'sysBtn '+chosen(S.panel,'settings'),quickLabel())+
 (!small&&show('tray')?cmd('keys',c.keys,'',L('Keyboard layout · demo','Раскладка клавиатуры · пример')):'')+
 (show('clock')&&!tiny?cmd('pop:clock','<b>14:32</b>'+(!small?'<small>26.12.26</small>':''),'timeBtn',L('Calendar','Календарь')):'')+
 cmd('pop:visits',I(c.quiet?'moon':'bell',17)+countBadge(),'ib bell '+chosen(S.panel,'visits'),activityTitle()+' · Alt+N')+'</div>'
 const pieces={start,apps:group,wsl,metrics,tray:sys}
 let before=c.modules.filter(k=>['start','apps','wsl'].includes(k)).map(k=>pieces[k]).join('')
 let after=c.modules.filter(k=>['metrics','tray'].includes(k)).map(k=>pieces[k]).join('')
 elDock.innerHTML='<div id="dock" role="toolbar" aria-label="Airkeep Desktop"><div class="cluster start">'+before+'</div>'+middle+'<div class="cluster end">'+after+'</div></div>'
}
