// Transient panels are exclusive. Unmounting releases search rows and thumbnails.
function popHeading(t,more=''){
 return titleBar(t,'<div class="h">'+more+ib('dismiss','close',closeLabel(),'smallIb',15)+'</div>')
}
const appNames=k=>apps()[k]?.[0]||k
function indexed(){
 const labels=names(),system=L('Unavailable · ','Недоступно · ')
 const unavailable=message=>system+message
 const base=[
 ...Object.keys(apps()).filter(k=>k!=='agent').map(k=>['launch:'+k,appNames(k),L('Application','Приложение')+' · Windows',pad(k),k,'apps',
    k==='docker'&&!S.guests.some(g=>g.id==='docker')?unavailable(L('Docker not found','Docker не найден')):'']),
 ...ids.map((k,i)=>['page:'+k,pageName(k),'WSL Pulse · '+(i===9?'Alt+N':'Alt+'+(i+1)),glyph(k==='feed'?'bell':k),k+' '+['обзор overview','wsl','ресурсы resources','службы services','автозагрузка startup','автоматизации automation scenario workflow','оптимизация optimization','настройки settings','о программе about','активность activity'][i],'actions']),
 ...S.guests.map(g=>['guest:'+g.id,g.name,'WSL · '+guestState(g)+(g.held?' · '+L('Manual stop','Остановлен вручную'):''),glyph(g.icon,g.color),'distribution дистрибутив '+g.id,'guest']),
 ['guestTab:catalog',L('Install a distribution','Установить дистрибутив'),'WSL · '+L('Catalog','Каталог'),glyph('plus'),'wsl','actions'],
 ['page:permissions',L('Permissions','Разрешения'),settingsLabel()+' · WSL Pulse',glyph('shield'),'permissions права','actions'],
 ['page:agents','MCP · '+L('Agent connections','Подключения агентов'),activityTitle(),glyph('spark','violet'),'agents агенты','actions'],
 ...baseDials().map(([k,t,n,u,,shade],i)=>['metric:'+k,t,labels[2]+' · '+(S.empty?noData():n+u),glyph(k,shade),['cpu процессор','ram memory память','disk диск','network сеть','gpu видеокарта'][i],'metric'])
 ]
 if(!privacy()){
  for(const [k,os,t,state] of serviceData){
   if(os!=='Windows'&&!S.guests.some(g=>g.name===os))continue
   const locked=os!=='Windows'&&!S.guests.find(g=>g.name===os)?.on
   base.push(['service:'+k,k,labels[3]+' · '+os+' · '+t,glyph('services','green'),'service служба '+state,'service',
    locked?unavailable(L('distribution stopped','дистрибутив остановлен')):''])
  }
  base.push(...S.windows.map(w=>['win:'+w.id,w.title,L('Window','Окно')+' · '+appNames(w.app)+' · '+w.pid,pad(w.app),'окно window '+w.pid,'objects']))
  const ubuntu=S.guests.find(g=>g.id==='ubuntu')
  if(ubuntu)base.push(['port:8080',L('Port 8080','Порт 8080'),'WSL · '+ubuntu.name+' · nginx',glyph('net','green'),'port порт 8080','port',ubuntu.on?'':unavailable(L('distribution stopped','дистрибутив остановлен'))])
  for(const [i,id] of ['ask','build'].entries()){
   const e=itemById(id)
   if(e&&!S.revoked?.[i])base.push(['focusEvent:'+id,eventSource(e),activityTitle()+' · '+eventText(e)[0],eventIcon(e),'agent агент '+(i?'b':'a'),'agent'])
  }
  base.push(...S.events.map(e=>['focusEvent:'+e.id,eventText(e)[0],activityTitle()+' · '+e.time,eventIcon(e),e.src,'objects']))
  if(ubuntu)base.push(['project:ubuntu','index.ts',L('File · ','Файл · ')+ubuntu.name+' /home/demo/projects',pad('files'),'desktop folder project проекты','file',ubuntu.on?'':unavailable(L('distribution stopped','дистрибутив остановлен'))])
 }
 return base
}
function filtered(q){return PulseLookup.pick(PulseLookup.parse(q),indexed())}
function visitHit(i){
 const hit=S.hits[i]
 if(!hit)return
 // Re-resolve the exact key. Never open a replacement selected by a stale index.
 const current=indexed().find(r=>r[0]===hit[0])
 if(!current||current[6]||hit[6]){
  const msg=current?.[6]||L('This item is no longer available','Объект больше недоступен')
  const box=el('lookupNotice')
  if(box){box.textContent=msg;box.hidden=false}
  return
 }
 dispatch(hit[0])
}
function results(){
 const q=(S.query||'').trim()
 if(!q&&!S.allApps){
  S.hits=[]
  const grid=Array.from(new Set([...S.apps,'calc','chat','notes','calendar','docker','settings','music','lab'])).slice(0,10)
  return titleBar(L('Pinned','Закреплено'),cmd('allApps',L('All apps','Все приложения')+I('right',13),'link'))+
    '<div class="launchGrid">'+grid.map(k=>cmd('launch:'+k,pad(k,36)+'<span class="cut">'+esc(appNames(k))+'</span>','',appNames(k),'data-launch="'+k+'"')).join('')+'</div>'+
    titleBar(L('Recent','Недавние'))+S.recent.slice(0,2).map(k=>row('launch:'+k,pad(k),appNames(k),privacy()?masked():k==='editor'?'Desktop · index.ts':k==='terminal'?'Ubuntu-24.04':'Windows')).join('')+
    '<p class="hint">'+L('Try','Попробуйте')+' <kbd>@ Debian</kbd> <kbd>@ '+L('Agent','агент')+'</kbd> <kbd># nginx</kbd> <kbd>&gt; '+L('settings','настройки')+'</kbd></p>'
 }
 S.hits=filtered(q||'/')
 S.hit=clamp(S.hit,0,Math.max(0,S.hits.length-1))
 return titleBar(q?L('Results','Результаты'):L('All apps','Все приложения'),btn('clearQuery',backLabel(),'left','link'))+
  (S.hits.length?S.hits.map(([,t,d,g,,,reason],i)=>cmd('hit:'+i,g+label(t,reason||d)+(i===S.hit?'<kbd>Enter</kbd>':''),'row '+(i===S.hit?'sel':''),'','id="hit'+i+'" data-hit="'+i+'"'+(reason?' aria-disabled="true"':''))).join(''):
    empty(privacy()?L('Personal results are hidden','Личные результаты скрыты'):L('No matches','Совпадений нет')))
}
function launchPanel(){
 return inputSearch('query',L('Find an app, Linux service or Pulse action','Приложение, служба Linux или команда Pulse'),S.query)+
   '<div id="lookupNotice" class="notice" role="status" hidden></div><div id="hits" aria-live="polite">'+results()+'</div><div class="launchBottom">'+
   cmd('pop:profiles',glyph('point','violet')+label(profiles()[cfg().profile],L('Visual profile','Профиль оформления')),'row grow')+
   ib('page:settings','settings',settingsLabel())+ib('pop:power','power',L('Power · demo','Питание · пример'))+'</div>'
}
function quickPanel(){
 const c=cfg(),sw=switchNames()
 const controls=[['wifi','wifi',c.wifi?'Studio 5G':''],['bluetooth','bluetooth',c.bluetooth?L('2 devices','2 устройства'):''],['quiet','moon',''],['eco','battery',''],['rate','clock',''],['privacy','shield','']]
 return popHeading(quickLabel(),ib('page:settings','settings',settingsLabel()))+
 '<div class="toggles">'+controls.map(([k,i,d])=>'<div class="quick '+(c[k]?'on':'')+'">'+
 cmd('quick:'+k,glyph(i,'sky',29)+label(sw[k],d||(c[k]?L('On','Вкл.'):L('Off','Выкл.'))),'grow','', 'role="switch" aria-checked="'+!!c[k]+'"')+
 (k==='wifi'||k==='bluetooth'?ib('devices:'+k,'right',L('Select device','Выбор устройства'),'smallIb',15):'')+'</div>').join('')+'</div>'+
 [['volume',c.sound?'volume':'mute',L('Volume','Громкость')],['bright','sun',L('Brightness','Яркость')]].map(([k,i,t])=>
 '<div class="slide">'+(k==='volume'?ib('quick:sound',i,sw.sound):I(i))+'<input type="range" min="0" max="100" data-slide="'+k+'" value="'+c[k]+'" aria-label="'+t+'"><output>'+c[k]+'%</output></div>').join('')+
 '<div class="actionGrid">'+[['page:settings','sliders',L('Panel','Панель')],['pop:profiles','point',L('Profile','Профиль')],['theme','sun',L('Theme','Тема')],['pop:tray','up',L('Tray','Трей')]].map(([a,k,t])=>cmd(a,I(k,19)+t)).join('')+'</div>'+
 '<div class="hint">'+L('Only this demo is affected.','Изменения действуют только в этом макете.')+'</div>'
}
function moreWindows(group=''){
 const values=S.windows.filter(x=>!group||x.app===group)
 if(!group)return popHeading(L('All windows','Все окна'))+values.map(x=>row('win:'+x.id,pad(x.app),privacy()?masked():x.title,appNames(x.app),x.id===S.active?dot():I('right',14))).join('')
 return popHeading(appNames(group),btn('pinApp:'+group,S.apps.includes(group)?L('Unpin','Открепить'):L('Pin','Закрепить'),'pin','link'))+
 '<div class="winGrid">'+values.map(windowCard).join('')+'</div>'+
 btn('newWin:'+group,L('New window','Новое окно'),'plus','link')+
 (!values.length?row('launch:'+group,pad(group),openLabel(),appNames(group)):'')
}
function settingsTray(){
 return popHeading(L('Tray and tools','Трей и инструменты'))+
 '<div class="actionGrid">'+[['page:feed','pulse','Pulse'],['guest:docker','boxes','Docker'],['pop:visits','bell',activityTitle()],['page:settings','settings',settingsLabel()]].map(([a,k,t])=>cmd(a,I(k,20)+t)).join('')+'</div><hr>'+
 row('pop:settings',I('sliders'),quickLabel())+row('pop:clock',I('calendar'),L('Calendar','Календарь'))+
 row('origin',I('desk'),L('Use the Windows taskbar','Вернуть панель Windows'),L('Other icons stay available in Windows','Другие значки остаются в Windows'))
}
function profilePanel(){
 return popHeading(L('Visual profile','Профиль оформления'))+profiles().map((t,i)=>row('profile:'+i,I(['desk','braces','media','shield','min'][i]),t,
 [L('Standard layout','Основная раскладка'),L('More windows and WSL','Больше окон и WSL'),L('Compact, quiet','Компактный, тихий режим'),L('Private details hidden','Без личных данных'),L('Fewer metrics','Меньше графиков')][i],i===cfg().profile?I('ok'):'' )).join('')+
 '<hr><p>'+L('Changes the layout only. No programs or distributions are started.','Меняет оформление. Программы и дистрибутивы не запускаются.')+'</p>'
}
function helpPanel(){
 const routes=[
 ['route:agent','spark',L('Answer a question','Ответить на вопрос'),L('Agent A → reply → Activity','Агент А → ответ → Активность')],
 ['route:memory','ram',L('Investigate WSL','Проверить WSL'),L('Cause → trial → compare → rollback','Причина → проба → сравнение → откат')],
 ['route:search','search',L('Find a distribution','Найти дистрибутив'),L('Search for Debian without starting it','Найти Debian без запуска')],
 ['route:window','resources',L('Return to a row','Вернуться к процессу'),L('Minimize and return using the Pulse icon','Свернуть и вернуться по значку Pulse')]]
 return popHeading('Pulse Desktop · '+L('Demo','Макет'))+
 '<p>'+L('This offline preview uses sample data. Try all three layouts with the buttons above.','Автономный макет на тестовых данных. Сверху можно сравнить три раскладки.')+'</p>'+
 titleBar(L('Walkthroughs','Маршруты'))+routes.map(([a,k,t,d])=>row(a,glyph(k),t,d)).join('')+
 titleBar(L('Keyboard','Клавиатура'))+
 '<div class="cheats">'+[['F2',L('WSL failure','Сбой WSL')],['F3',L('Next build stage','Этап сборки')],['Ctrl K',L('Search','Поиск')],['Alt N',activityTitle()],['Alt 1–9',L('Pages','Разделы')],['Alt ←',backLabel()],['Esc',L('Dismiss or return to Windows','Закрыть или вернуться к Windows')],['Shift F10',L('Context menu','Контекстное меню')]].map(([k,t])=>'<div class="h"><kbd>'+k+'</kbd><span>'+t+'</span></div>').join('')+'</div><hr>'+
 '<div class="actions">'+btn('reset',L('Start over','Начать заново'),'back')+btn('page:settings',L('Customize panel','Настроить панель'),'sliders','primary')+'</div>'
}

function contextMenu(){
 const [target,k]=S.menuFor.split(':')
 const pin=S.apps.includes(k),g=S.guests.find(x=>x.id===k)
 const entries=target==='app'||target==='launch'?[
  ['launch:'+k,'play',openLabel()],['windows:'+k,'stack',L('Show windows','Показать окна')],['pinApp:'+k,'pin',pin?L('Unpin','Открепить'):L('Pin','Закрепить')],
  ['moveApp:'+k+':-1','left',L('Move left','Сдвинуть влево')],['moveApp:'+k+':1','right',L('Move right','Сдвинуть вправо')],
  ['processApp:'+k,'resources',pageName('resources')],['newWin:'+k,'plus',L('New window','Новое окно')],
  ['page:startup','startup',pageName('startup')],['page:feed','bell',activityTitle()],['page:board','board',pageName('board')]]:
 target==='proc'||target==='win'?[
   ['process:'+k,'about',L('Properties','Свойства')],['win:'+k,'desk',L('Switch to window','Перейти к окну')],
   ['topWin:'+k,'pin',L('On top','Поверх окон')],['moveWin:'+k,'desk',L('Move to other display','На другой экран')],
   ['priorityWin:'+k,'sliders',L('Priority','Приоритет')],['favorite:'+k,'pin',L('Toggle favorite','В избранное или обратно')],['closeWin:'+k,'close',L('Close window','Закрыть окно')],['endAsk:'+k,'stop',L('End process…','Завершить процесс…')]]:
 target==='guest'&&g?[['guest:'+k,'wsl',g.name],['guestRun:'+k,g.on?'stop':'play',g.on?L('Stop','Остановить'):L('Start','Запустить')],['guestFiles:'+k,'folder',L('Files','Файлы')],['inspectGuest:'+k,'sliders',L('Manage','Управление')]]:
 target==='service'||target==='auto'?[['service:'+k,'services',pageName('services')],['toggleSvc:'+k,'play',L('Start or stop','Запустить или остановить')],['auto:'+k,'startup',pageName('startup')]]:
 target==='showEvent'||target==='focusEvent'||target==='event'?[
   ['focusEvent:'+k,'bell',activityTitle()],['mark:'+k,'ok',L('Read or unread','Прочитано или не прочитано')],['pinEvent:'+k,'pin',L('Pin or unpin','Закрепить или открепить')],['later:'+k,'clock',L('Set aside','Отложить')]]:
 [['page:feed','bell',activityTitle()],['page:settings','settings',settingsLabel()],['quick:quiet','moon',switchNames().quiet],['origin','desk',L('Back to Windows','Вернуть Windows')]]
 return entries.map(([a,i,t])=>row(a,I(i,16),t,'','',i==='stop'?'danger':'')).join('')
}
function popGuests(){
 return popHeading(L('Distributions','Дистрибутивы'),btn('page:wsl','WSL','right','link'))+S.guests.map(g=>row('guest:'+g.id,glyph(g.icon,g.color),g.name,guestState(g)+(g.held?' · '+L('Manual stop','Остановлен вручную'):''),g.on?units(g.mem):'')).join('')+
 '<hr>'+row('guestTab:catalog',I('plus'),L('Catalog','Каталог'))
}
function simplePopup(){
 const k=S.panel
 if(k==='devices')return popHeading(switchNames()[S.device])+ (S.device==='wifi'?['Studio 5G','Guest Wi-Fi']:['USB Audio','Headphones']).map((name,i)=>row('device:'+i,I(S.device),name,L('Demo device','Тестовое устройство'),i===(S.deviceState?.[S.device]||0)?I('ok'):'')).join('')+
   row('pop:settings',I('left'),quickLabel())
 if(k==='power')return popHeading(L('Power','Питание'))+
   note(L('Only the mock panel can be closed here. Windows stays unchanged.','Здесь можно закрыть только макет панели. Настройки Windows сохраняются.'))+
   row('origin',I('desk'),L('Back to Windows','Вернуть Windows'))+row('reset',I('back'),L('Restart this demo','Перезапустить макет'))
 if(k==='clock')return popHeading(L('Saturday, 26 December','Суббота, 26 декабря'))+
  '<div class="days">'+(langRu()?'Пн Вт Ср Чт Пт Сб Вс':'Mo Tu We Th Fr Sa Su').split(' ').map(v=>'<small>'+v+'</small>').join('')+'<span></span>'+
  Array.from({length:31},(_,i)=>'<span class="'+(i===25?'today':'')+'">'+(i+1)+'</span>').join('')+'</div><hr>'+row('page:timeline',I('clock'),L('Timeline','Хронология'))
 if(k==='urgent')return popHeading(L('Stop WSL and Docker?','Завершить WSL и Docker?'))+
   note(L('In the demo all running distributions will stop. Their restart is paused until a manual start.','В макете остановятся все активные дистрибутивы. Повторный запуск будет доступен вручную.'),'alert')+
   '<div class="actions">'+btn('dismiss',cancelLabel())+btn('allOff',L('Stop in demo','Завершить в макете'),'stop','danger')+'</div>'
 if(k==='end')return popHeading(L('End selected processes?','Завершить выбранные процессы?'))+note(L('Simulated. Open windows of selected processes will close.','В макете закроются все окна выбранных процессов.'),'alert')+
 '<p class="endNames">'+S.ending.map(w=>privacy()?masked():esc(appNames(w.app))+' · '+w.pid).join('<br>')+'</p>'+
 '<div class="actions">'+btn('dismiss',cancelLabel())+btn('finishEnd',L('End in demo','Завершить в макете'),'stop','danger')+'</div>'
 return ''
}
function positionPopup(){
 const n=el('floater'),a=resolveAnchor()
 if(n.hidden)return
 const bounds=a?.getBoundingClientRect()
 const w=n.offsetWidth,h=n.offsetHeight
 const middle=bounds?bounds.left+bounds.width/2:innerWidth/2
 let x=middle-w/2,y=cfg().top&&!S.original?70:innerHeight-68-h
 if(S.panel==='context'&&S.context){
   x=S.context.x;y=S.context.y
   if(y+h>innerHeight-10)y-=h
 }else if(a?.closest('#lab,#title,#nav')){
   y=(bounds.bottom+h<=innerHeight-15)?bounds.bottom+7:Math.max(10,Math.min(innerHeight-12-h,bounds.top-h-8))
 }else if(S.panel==='help'&&!bounds)y=(innerHeight-h)/2
 n.style.left=clamp(Math.round(x),10,Math.max(10,innerWidth-w-10))+'px'
 n.style.top=clamp(Math.round(y),10,Math.max(10,innerHeight-h-10))+'px'
}
function resolveAnchor(){
 if(S.source?.isConnected&&!S.source.closest('#floater'))return S.source
 const fallback={visits:'#middle button',windows:'#dock .app',launch:'.startBtn',settings:'.sysBtn',help:'.badge'}
 return $$('#desktop button,#lab button,#title button,#nav button').find(b=>b.dataset.act===S.anchor)||$(fallback[S.panel]||'#middle button')
}
function fillPopup(reveal=false){
 const n=el('floater'),k=S.panel
 const panels={launch:launchPanel,settings:quickPanel,guests:popGuests,visits:popupFeed,help:helpPanel,context:contextMenu,windows:()=>moreWindows(S.group),more:()=>moreWindows(),tray:settingsTray,profiles:profilePanel}
 const pos=reveal?0:n.scrollTop
 n.hidden=false
 n.className='glass '+k+(reveal?' showing':'')
 n.setAttribute('role',k==='context'?'group':'dialog')
 const titles={launch:starts(),settings:quickLabel(),guests:'WSL',visits:activityTitle(),help:'Pulse Desktop',context:L('Actions','Действия'),windows:appNames(S.group),more:L('Windows','Окна'),tray:L('Tray','Трей'),profiles:layoutLabel()}
 n.setAttribute('aria-label',titles[k]||'Pulse Desktop')
 n.innerHTML=(panels[k]||simplePopup)()
 n.scrollTop=pos
 positionPopup()
}
