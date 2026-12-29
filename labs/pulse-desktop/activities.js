// An event has one record and one draft across the compact and full views.
const selectedEvent=()=>itemById(S.pin)||currentEvent()||S.events[0]
const unreadLabel=()=>L('Unread','Непрочитанные')
const answeredLabel=()=>L('Answered','Есть ответ')
const allLabel=()=>L('All','Все')
const replyLabel=()=>L('Reply','Ответить')
const trialClock=()=>trialActive()?'00:'+String(S.left??30).padStart(2,'0'):''
const eventSource=e=>e.ownerLabel|| (e.src==='agent'?L('Agent','Агент')+(e.id==='ask'?' A':' B'):e.src==='wsl'?'WSL':'Airkeep')
function feedFilter(){
 return split('category',[allLabel(),unreadLabel(),L('Agents','Агенты'),L('Later','Позже')],['all','unread','agent','later'].indexOf(S.feed))
}
function eventList(){
 const matches=S.events.filter(e=>S.feed==='later'?e.later:!e.later&&(S.feed==='all'||(S.feed==='unread'?e.unread:e.src==='agent')))
 return feedFilter()+'<div class="feedList">'+(matches.map(e=>eventRow(e)).join('')||empty(L('Nothing in this filter','В этом фильтре пусто')))+'</div>'
}
function eventBody(e,compact=false){
 if(!e)return empty(L('No events','Нет событий'))
 const [t,d]=eventText(e)
 const id=e.id
 const buttons=flag('pinEvent:'+id,'pin',L('Pin in center','Закрепить в центре'),S.pinned===id)+
  flag('mark:'+id,'ok',e.unread?L('Mark as read','Прочитано'):L('Mark unread','Не прочитано'),!e.unread)+
  flag('later:'+id,'clock',e.later?restoreLabel():L('Set aside','Отложить'),!!e.later)
 const title='<div class="h">'+eventIcon(e,33)+label(privacy()?activityTitle():eventSource(e),e.time)+'<div class="h tinyActions">'+buttons+'</div></div>'+
  '<h2>'+esc(t)+'</h2><p class="message">'+esc(d)+'</p>'
 let actions=''
 if(privacy())actions=btn('page:privacy',visuals(),'shield')
 else if(e.later)actions=btn('later:'+id,restoreLabel(),'clock')
 else if(id==='ask'||e.kind==='question'){
   selectAnswer(e)
   const review=!!S.needsReview?.[id]
   actions=e.answer||e.sent?pill(answeredLabel(),'green'):
    (e.mailId?'':'<div class="actions">'+btn('send:yes',L('Yes, run tests','Да, проверить'),'ok','primary')+btn('send:wait',L('Wait','Подождать'),'pause')+'</div>')+
    '<div class="replyBox"><input id="'+(compact?'reply':'replyFull')+'" data-answer="'+esc(id)+'" autocomplete="off" maxlength="280" value="'+esc(S.answer)+'" aria-label="'+replyLabel()+'" placeholder="'+L('Write a reply…','Свой ответ…')+'">'+(review?btn('reviewText:'+id,L('Reviewed','Проверил'),'ok','primary'):ib('send:custom','send',replyLabel()))+'</div>'+
    '<small role="status">'+(review?L('The question changed. Review it before replying.','Текст вопроса изменился. Проверьте ответ.'):L('Reply stays in this demo.','Ответ остаётся в макете.'))+'</small>'
 }else if(e.mailId){
   actions=typeof e.progress==='number'?progress(e.progress,'green')+pill(e.progress+'%','green'):e.sent?pill(answeredLabel(),'green'):''
 }else if(id==='ram'){
   actions='<div class="actions">'+btn('explain',L('Investigate','Разобраться'),'resources','primary')+
     btn('guest:ubuntu','WSL','terminal')+'</div>'
 }else if(id==='build'){
   actions=progress(e.progress,'green')+
    (e.progress===100?pill(L('Done','Завершено'),'green'):btn('progress',L('Advance build','Следующий этап'),'right'))
 }else if(id==='rollback')actions=btn('history',L('See comparison','Сравнение'),'clock')
 else if(id==='service')actions=btn('service:nginx',pageName('services'),'services')
 else actions=btn('guest:ubuntu','Ubuntu-24.04','ubuntu')
 return '<div data-record="'+esc(id)+'" class="eventDetail v '+(compact?'compact':'')+'">'+title+'<div class="eventBody v">'+actions+'</div></div>'
}
function focusControls(rows=focusItems()){
 const i=rows.findIndex(e=>e.id===S.pin)
 return rows.length>1&&i>=0?'<span class="focusArrows">'+ib('focusStep:-1','left',L('Previous activity','Предыдущее событие'),'smallIb',15)+
   '<span role="status">'+(i+1)+' / '+rows.length+'</span>'+ib('focusStep:1','right',L('Next activity','Следующее событие'),'smallIb',15)+'</span>':''
}
// Refresh just the position when the priority changes while typing.
function refreshFocusControls(rows){
 const slot=$('#floater .focusControls')
 if(!slot)return
 const i=rows.findIndex(e=>e.id===S.pin),current=slot.querySelector('[role=status]')
 if(current&&i>=0&&rows.length>1){
  const pos=(i+1)+' / '+rows.length
  if(current.textContent!==pos)current.textContent=pos
 }else slot.innerHTML=focusControls(rows)
}
function popupFeed(){
 return popHeading(activityTitle(),'<span class="focusControls">'+focusControls()+'</span>'+ib('page:feed','openFeed',L('Open activity','Открыть ленту'),'smallIb',16))+
  eventBody(selectedEvent(),true)+'<hr>'+activityCounts()+eventList()+
  '<div class="h footActions">'+flag('quick:quiet','moon',switchNames().quiet,cfg().quiet)+
  cmd('readAll',L('Read all','Прочитать все'),'link')+cmd('page:timeline',L('Timeline','Хронология')+I('clock',15),'link push')+'</div>'
}
function feedPage(){
 const tab=S.feedTab||0
 const top=head(activityTitle(),split('feedTab',[L('Inbox','Лента'),L('Timeline','Хронология'),'MCP'],tab))
 if(tab===2)return top+agentsPage()
 if(tab===1)return top+timeline()
 return top+'<div class="grid feedGrid"><div class="card">'+titleBar(L('Events','События'),'<div class="h">'+
  flag('quick:quiet','moon',switchNames().quiet,cfg().quiet)+cmd('readAll',L('Read all','Прочитать все'),'link')+'</div>')+
  activityCounts()+eventList()+'</div><div class="v"><div class="card">'+eventBody(selectedEvent())+'</div>'+
  '<div class="card">'+titleBar(L('Try incoming events','Новые события в макете'))+'<div class="actions">'+
  btn('progress',L('Next build stage','Этап сборки'),'braces')+btn('fail',L('WSL failure','Сбой WSL'),'alert')+'</div></div>'+quietHours()+'</div></div>'
}
function timeline(){
 return '<div class="card">'+titleBar(L('Load and events','Нагрузка и события'),split('timeRange',['5 '+L('min','мин'),'1 '+L('h','ч'),'24 '+L('h','ч')],S.timeRange||0))+
  '<div class="plot tinted"><div class="chipLine">'+pill('CPU · 31%')+pill('RAM · 79%','violet')+pill('WSL · 3.2 GB','green')+'</div>'+
  '<div class="lineArea">'+['sky','violet','green'].map((c,i)=>'<div class="curve '+c+'">'+chart(i)+'</div>').join('')+
  '<i class="markLine" style="left:'+(S.timeCursor??76)+'%"></i></div></div>'+
  '<div class="timeLabels"><small>'+['14:27','13:32','14:32 −1d'][S.timeRange||0]+'</small><small>14:32</small></div></div>'+
  '<div class="card">'+titleBar(L('History','История'),btn('feedTab:0',L('Inbox','Лента'),'bell','link'))+
  S.events.map((e,i)=>row('time:'+e.id,'<span class="timelineStamp">'+e.time+'</span>'+eventIcon(e),eventText(e)[0],eventText(e)[1],I('right',14),S.timeId===e.id?'on':'')).join('')+'</div>'
}
function agentsPage(){
 const agents=['A','B']
 return '<div class="v bounded"><div class="card">'+titleBar(L('Agent connections','Агенты'))+
  '<p>'+L('Examples of two separate local clients. Access is granted per client.','Пример двух локальных клиентов с отдельными разрешениями.')+'</p>'+
  agents.map((a,i)=>'<div class="setting">'+glyph('spark',i?'blue':'violet')+label(L('Agent ','Агент ')+a,i?L('Post and edit own progress','Публикация своих событий и прогресса'):L('Post questions and read own replies','Вопросы и чтение ответов на них'))+
  btn('revoke:'+i,S.revoked?.[i]?L('Reconnect','Подключить'):L('Revoke','Отозвать'),S.revoked?.[i]?'plus':'close')+'</div>').join('')+
  '<hr>'+note(L('No actual MCP connection or Windows content. Clipboard and other clients’ data are outside this demo.','MCP и данные Windows здесь не подключены. Доступа к буферу обмена и чужим ответам нет.'))+'</div>'+
  '<div class="card">'+titleBar(L('Private view','Приватность'))+settingRow('privacy','shield',L('Hide titles, window previews and replies','Скрывает заголовки, превью окон и ответы'))+'</div></div>'
}
const stages=['alert','trial','compared','restored']
const scopes=()=>[
 {title:L('This PC','Компьютер'),n:'79%',k:'ram',c:'violet',desc:L('Memory pressure','Нагрузка на память'),what:L('The browser is the largest Windows process.','В Windows больше всего памяти занимает браузер.'),a:12.6,b:12.2,unit:'GB',test:L('Lower browser priority temporarily','Временно снизить приоритет браузера')},
 {title:'WSL',n:'+820 MB',k:'terminal',c:'amber',desc:'Ubuntu-24.04',what:L('A build in Ubuntu is using memory. Part is file cache. Free memory has fallen to 3.4 GB.','Во время сборки в Ubuntu растёт расход памяти. Часть занимает файловый кэш. В Windows свободно 3,4 ГБ.'),a:3.2,b:2.7,unit:'GB',test:L('Pause sample build','Приостановить тестовую сборку')},
 {title:'Airkeep',n:'1.1%',k:'pulse',c:'sky',desc:L('CPU · balanced','CPU · баланс'),what:L('Sampling every 2 seconds. Try less frequent scans.','Опрос раз в 2 секунды. Можно увеличить интервал.'),a:1.1,b:.6,unit:'%',test:L('Try economy mode','Попробовать экономный режим')}]
function diagnosis(){
 const index=S.scope??1,d=scopes()[index],phase=stages.indexOf(S.stage)
 const full=phase>=2,trial=trialActive(),failed=S.stage==='failed'
 const detail=full?'<div class="bars">'+[L('Before','До'),L('After','После')].map((t,i)=>'<div class="h"><small>'+t+'</small>'+progress(100*(i?d.b:d.a)/d.a,i?'green':'violet')+'<b>'+units(i?d.b:d.a,d.unit)+'</b></div>').join('')+'</div>'+
  note(L('Illustrative numbers. Other load can affect the result.','Числа для примера. На результат влияют и другие процессы.')):
  '<div class="plot '+d.c+'">'+chart(index)+'</div><div class="timeLabels"><small>14:27</small><small>14:32</small></div>'
 const action=failed?btn('trial',L('Retry','Повторить'),'back','primary'):phase===0?btn('trial',L('Run a trial · 30 s','Проба на 30 с'),'play','primary'):
 phase===1?btn('compare',L('Compare now','Сравнить сейчас'),'resources','primary')+btn('rollback',L('Roll back','Откатить'),'back'):
 phase===2?btn('rollback',L('Roll back','Откатить'),'back','primary'):
 btn('history',L('View history','В историю'),'clock','primary')+btn('newTrial',L('Repeat','Повторить'),'back')
 return head(pageName('opt'),btn('page:timeline',L('History','История'),'clock'))+
 '<div class="scopes">'+scopes().map((a,i)=>cmd('scope:'+i,glyph(a.k,a.c,33)+label(a.title,a.desc)+'<strong class="tint">'+(S.empty?'—':a.n)+'</strong>',
 'card scope '+a.c+' '+chosen(index,i),a.title,trial&&index!==i?'disabled':'' )).join('')+'</div>'+
 '<div class="grid"><div class="card v">'+titleBar(full?L('Trial result','Результат пробы'):L('Possible cause','Возможная причина'),pill(d.title,d.c))+
 (S.empty?empty(noData()):'<p>'+d.what+'</p>'+detail)+
 '<div class="actions">'+btn('originObject:'+index,L('View source','К источнику'),'right','link')+'</div></div>'+
 '<div class="card v">'+titleBar(L('Proposed action','Предлагаемое действие'),trial?'<span class="chip amber" id="trialTime">'+trialClock()+'</span>':phase===3?pill(L('Reverted','Отменено'),'green'):'')+
 '<h2>'+d.test+'</h2><p>'+L('In this demo, a trial ends automatically or when you roll it back. No live processes are affected.','Проба в макете закончится по таймеру или после отката. На настоящие процессы она не влияет.')+'</p>'+
 (failed?note(L('The sample target has closed. No changes were made.','Тестовое приложение закрыто. Настройки остались прежними.')):'')+
  (S.empty&&!trial?'':('<div class="actions">'+action+'</div>'))+
 (!trial&&!S.empty?'<hr>'+btn('draft',S.draft?L('Open disabled draft','Открыть черновик'):L('Create disabled draft','Создать выключенный черновик'),'board')+
  '<div class="setting">'+label(L('Simulate failure','Имитировать ошибку'),L('Once on the next trial','При следующей пробе'))+toggle('failSample',!!S.failSample,L('Simulate failure','Имитировать ошибку'))+'</div>':'')+'</div></div>'+
 (phase>0?'<div class="card">'+titleBar(L('Test timeline','Ход проверки'))+'<div class="actions">'+
 stages.slice(0,phase+1).map((_,i)=>pill([L('Cause','Причина'),L('Trial','Проба'),L('Comparison','Сравнение'),L('Rollback','Откат')][i],i===phase?'green':'sky')).join(I('right',14))+'</div></div>':'')
}
