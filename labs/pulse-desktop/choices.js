let toastId,simulationTimer,installTimer,hoverId,leaveId,tipId,focusTicket=0
function announce(t){
 if(isQuiet())return
 const n=el('toast')
 n.textContent=t
 n.className='open'
 clearTimeout(toastId)
 toastId=setTimeout(()=>{n.className=''},2800)
}
function focusSoon(n){
 const ticket=++focusTicket
 queueMicrotask(()=>{if(ticket===focusTicket&&n?.isConnected&&!n.hidden)n.focus({preventScroll:true})})
}
function hush(){
 clearTimeout(tipId)
 el('tip').hidden=true
 el('tip').textContent=''
}
function clearHover(){
 clearTimeout(hoverId)
 clearTimeout(leaveId)
 hush()
}
// The button itself stays mounted while paging. Never send or acknowledge
// a record here and do not hijack a pinned dialog or a field being edited.
function browseFocus(dir,fromDialog=false){
 if(S.original||S.panel&&S.panel!=='visits'||S.panel&&!S.hover&&!fromDialog||
    !fromDialog&&document.activeElement?.dataset.answer)return false
 const rows=focusItems()
 if(rows.length<2)return false
 const i=Math.max(0,rows.findIndex(e=>e.id===S.floating))
 S.floating=rows[(i+dir+rows.length)%rows.length].id
 refreshMiddle(rows,dir)
 if(S.panel==='visits'){
  S.pin=S.floating
  el('floater').scrollTop=0
  fillPopup()
 }
 return true
}
function releaseFocus(){
 const changed=S.floating!==null
 S.floating=null
 if(S.refreshDock){S.refreshDock=false;keepFocus(drawDock)}
 else if(changed)refreshMiddle()
}
function dismiss(restore=false){
 if(!S.panel)return
 const origin=resolveAnchor(),fromMiddle=origin?.closest('#middle'),key=origin?.dataset.act
 clearHover()
 const popup=el('floater')
 popup.hidden=true;popup.innerHTML=''
 S.panel='';S.hover=false;S.context=null;S.source=null;S.anchor=''
 releaseFocus()
 if(restore)focusSoon(origin?.isConnected?origin:fromMiddle?$('#middle button'):$$('#desktop button').find(n=>n.dataset.act===key))
 for(const x of $$('#desktop .on'))x.classList.remove('on')
 for(const x of $$('#desktop [aria-expanded]'))x.setAttribute('aria-expanded','false')
 if(cfg().autoHide&&!S.original&&!S.workDraft)el('desktop').classList.add('autohide')
}
function popup(name,origin=null,hover=false){
 if(S.panel===name&&!S.hover&&!hover&&name!=='context'&&S.source===origin){dismiss(true);return}
 clearHover()
 if(name==='launch'){S.query='';S.allApps=false;S.hit=0}
 if(name==='visits'&&S.panel!=='visits'){
  S.pin=(itemById(S.floating)||currentEvent())?.id
  S.floating=S.pin
  refreshMiddle()
 }
 if(!origin?.closest('#floater')){
  S.source=origin;S.anchor=origin?.dataset.act||''
 }
 S.panel=name;S.hover=hover
 fillPopup(true)
 for(const x of $$('#desktop [aria-expanded]'))x.setAttribute('aria-expanded','false')
 if(origin?.closest('#desktop'))origin.setAttribute('aria-expanded','true')
 if(!hover)focusSoon(name==='launch'?el('query'):name==='context'?$('#floater button'):el('floater'))
}
function picture(){
 const prev={screen:S.screen,dist:S.dist,sub:S.sub,feedTab:S.feedTab,filter:S.filter,selected:S.selected,
  procScroll:S.procScroll,serviceId:S.serviceId,autoTarget:S.autoTarget,svcFilter:S.svcFilter,prefsTab:S.prefsTab,mark:el('view').scrollTop}
 return prev
}
function page(key,previous=null){
 const related={permissions:['settings','access'],privacy:['settings','visual'],agents:['feed',2],timeline:['feed',1]}
 const to=related[key]?.[0]||key
 if(!ids.includes(to))return
 const before=previous||picture()
 dismiss()
 if(to==='feed')S.feedTab=related[key]?.[1]||0
 if(to==='settings'&&related[key])S.prefsTab=related[key][1]
 if(to==='wsl'&&S.screen!=='wsl')S.localScroll=0
 if((before.screen!==to||previous||related[key])&&before.screen)S.previous=before
 S.min=false;S.active='pulse';S.screen=to
 drawUI(true)
 focusSoon(el('window'))
}
function previousPage(){
 if(!S.previous)return
 dismiss()
 const {mark,...p}=S.previous
 Object.assign(S,p,{previous:null,min:false,active:'pulse'})
 drawUI(true);el('view').scrollTop=mark
}
function openGuest(id,tab){
 const g=S.guests.find(x=>x.id===id)
 if(!g)return announce(L('Distribution is unavailable','Дистрибутив недоступен'))
 const prev=picture()
 S.localTabs??={}
 if(S.dist&&S.sub!=='catalog')S.localTabs[S.dist]=S.sub
 S.dist=id;S.sub=tab||S.localTabs[id]||'summary'
 S.deleting=null;S.maintenance='main'
 page('wsl',prev)
}
function goProcess(id){
 const w=S.windows.find(x=>x.id===id)||S.extras?.find(x=>x.id===id)
 if(!w)return announce(L('Process is no longer available','Процесс больше недоступен'))
 const prev=picture()
 S.selected=(S.windows.find(x=>x.pid===w.pid)||w).id;S.held=[S.selected];S.extended=false
 S.metric=null;S.empty=false
 if(!filterRows().some(x=>x.pid===w.pid)){S.filter='';S.systemFilter='';S.onlyFav=false}
 S.procScroll=Math.max(0,filterRows().findIndex(x=>x.pid===w.pid)*35-70)
 page('resources',prev)
}
function activate(id){
 const w=S.windows.find(x=>x.id===id)
 dismiss()
 if(!w)return announce(L('Window has closed','Окно закрыто'))
 S.active=id
 if(id==='pulse'){
  S.min=false;el('window').hidden=false
  if(S.screen==='resources')drawProcessRows()
  focusSoon(el('window'))
 }
 drawOther();drawDock()
}
function launch(app,source,immediate=false){
 const list=panelWindows().filter(x=>x.app===app)
 if(!list.length){
  const elsewhere=S.windows.find(w=>w.app===app&&!w.closed)
  if(elsewhere)return activate(elsewhere.id)
 }
 if(app==='settings')return page('settings')
 if(app==='docker'&&!S.guests.some(g=>g.id==='docker'))return announce(L('Docker Desktop is unavailable','Docker Desktop недоступен'))
 if(!apps()[app])return
 if(!immediate&&list.length>1){S.group=app;return popup('windows',source)}
 S.recent=[app,...S.recent.filter(x=>x!==app)].slice(0,3)
 if(!list.length){
  const born=++S.clock+296342,id='demo'+born
  S.windows.push({id,app,title:appNames(app),pid:born-280000,born,mem:134,cpu:1.9,desktop:0,monitor:0})
  if(!S.apps.includes(app))S.apps.push(app)
  return activate(id)
 }
 if(!immediate&&list[0].id===S.active){
  if(app==='pulse')return dispatch('min')
  return dispatch('desktop')
 }
 activate(list[0].id)
}
function closeWin(id){
 if(id==='pulse')return dispatch('min')
 const group=S.group
 S.windows=S.windows.filter(x=>x.id!==id)
 if(S.active===id)S.active=S.min?'':'pulse'
 if(S.selected===id){S.selected=null;S.held=[]}
 if(S.panel!=='windows'||!S.windows.some(x=>x.app===group))dismiss()
 drawUI()
}
function procPress(k,ev){
 const group=filterRows(),p=group.findIndex(x=>x.id===k),sel=group.findIndex(x=>x.id===S.selected)
 if(p===-1)return
 if(ev?.shiftKey&&sel>=0)S.held=group.slice(Math.min(p,sel),Math.max(p,sel)+1).map(x=>x.id)
 else if(ev?.ctrlKey||ev?.metaKey){
  const held=new Set(S.held.length?S.held:S.selected?[S.selected]:[])
  if(held.has(k))held.delete(k);else held.add(k)
  S.held=[...held]
 }else S.held=[k]
 S.selected=S.held.includes(k)?k:S.held.at(-1)||null
 drawProcessRows()
 if($('.procInfo'))$('.procInfo').innerHTML=processInfo()
 focusSoon($$('#processTable button').find(x=>x.dataset.act==='proc:'+k))
}
function newStatus(k){
 if(!S.events.some(e=>e.id===k))S.events.unshift({id:k,src:k==='service'?'wsl':'pulse',time:'14:33',kind:k==='service'?'failure':'ok',unread:true,important:3})
 if(k==='service')S.serviceStatus={...S.serviceStatus,nginx:'stopped'}
}
// An unrelated update may change badges and the queue but never replace an active reply.
function incoming(type){
 const active=selectedEvent()
 if(type==='service')newStatus(type)
 else{
  const w=itemById('build')
  if(!w)return
  w.progress=Math.min(100,w.progress+16)
  w.unread=true
 }
 refreshActivityLabels(active)
 if(S.panel!=='visits'&&S.screen!=='feed')announce(type==='service'?eventText(itemById('service'))[0]:eventText(itemById('build'))[0])
}
function refreshActivityLabels(active){
 const freeze=!!S.floating||S.panel==='visits'||$('#middle')?.matches(':hover')
 if(freeze){
  if(!itemById(S.floating)&&active)S.floating=active.id
  S.refreshDock=true
  const rows=focusItems()
  refreshMiddle(rows)
  if(S.panel==='visits')refreshFocusControls(rows)
  const bell=$('#desktop .bell')
  if(bell)bell.innerHTML=I(cfg().quiet?'moon':'bell',17)+countBadge()
 }else drawDock()
 const nav=$('#nav .feedBtn')
 if(nav)nav.innerHTML=I('bell',17)+'<span>'+activityTitle()+'</span>'+countBadge()
 const feed=$$('#window .feedList,#floater .feedList')
 for(const list of feed){
  if(list.contains(document.activeElement)||list.matches(':hover'))continue
  const t=document.createElement('template')
  t.innerHTML=eventList()
  const y=list.scrollTop
  list.innerHTML=t.content.querySelector('.feedList').innerHTML
  list.scrollTop=y
 }
 const compact=$('#window .activityPeek')
 if(compact&&!compact.matches(':hover')&&!compact.contains(document.activeElement)){
  compact.querySelectorAll('.row').forEach(x=>x.remove())
  compact.insertAdjacentHTML('beforeend',S.events.slice(0,3).map(e=>eventRow(e,'summary')).join(''))
 }
 for(const x of $$('.activityCounts'))x.outerHTML=activityCounts()
 if(S.panel==='visits')positionPopup()
}
function sendReply(v){
 const e=selectedEvent()
 if(!activeQuestion(e)||privacy()||S.needsReview?.[e.id]||e.id!==S.answerKey||e.id==='ask'&&S.revoked?.[0])return
 const t=v==='yes'?L('Yes, run tests','Да, проверить'):v==='wait'?L('Wait','Подождать'):S.answer.trim()
 if(!t){focusSoon(el('reply')||el('replyFull'));return}
 if(e.mailId)S.testReply={id:e.id,op:'reply',mailId:e.mailId,cursor:e.mailCursor,text:t}
 e.unread=false;e.answer=t;S.answer='';S.answerKey=null;if(S.answers)delete S.answers[e.id];S.pin=e.id
 S.floating=S.panel==='visits'?e.id:null
 drawUI()
}
const trialActive=()=>S.stage==='trial'||S.stage==='compared'
function stopTrial(){
 if(!trialActive())return
 clearInterval(simulationTimer)
 S.trialDuration=clamp(Math.round((Date.now()-S.trialStart)/1000),0,30)
 S.lastScope=S.scope??1
 S.stage='restored';S.left=0
 const warning=itemById('ram')
 if(warning&&S.lastScope===1)warning.unread=false
 newStatus('rollback')
 drawUI()
}
function checkTrial(){
 if(!trialActive())return
 S.left=clamp(Math.ceil((S.trialStart+30000-Date.now())/1000),0,30)
 if(!S.left)return stopTrial()
 const n=el('trialTime')
 if(n)n.textContent=trialClock()
}
function beginTrial(){
 if(S.empty||trialActive())return
 clearInterval(simulationTimer)
 if(S.failSample){
  S.stage='failed';S.failSample=false
 }else{
  S.stage='trial';S.trialStart=Date.now();S.left=30
  simulationTimer=setInterval(checkTrial,1000)
 }
 drawWindow();drawChrome()
}
document.addEventListener('visibilitychange',checkTrial)
function beginInstall(){
 if(S.installing||validateGuest(guestInstallationName()))return
 const planned=guestInstallationName()
 S.installing=1;S.installError=false
 drawWindow()
 installTimer=setInterval(()=>{
  S.installing=Math.min(100,S.installing+5)
  if(S.installing>=100){
   clearInterval(installTimer);S.installing=0
   if(!validateGuest(planned)&&!S.guests.find(x=>x.id==='suse'))S.guests.push({id:'suse',name:planned,color:'green',icon:'cube',on:false,used:1.2,cpu:0,mem:0,units:0})
   drawUI()
  }else if(S.screen==='wsl'&&S.sub==='catalog'){
   const bar=$('#view .progress')
   if(el('installPhase'))el('installPhase').textContent=S.installing<25?L('Checking','Проверка'):S.installing<78?L('Downloading','Загрузка'):L('Registering','Регистрация')
   if(el('installValue'))el('installValue').textContent=S.installing+'%'
   if(bar){bar.setAttribute('aria-valuenow',S.installing);bar.firstElementChild.style.width=S.installing+'%'}
  }
 },320)
}
function draftPanel(){
 if(!S.workDraft)S.workDraft=structuredClone(S.cfg)
 return S.workDraft
}
function layoutChange(){
 if(S.screen==='settings'&&S.prefsTab==='layout'&&!S.workDraft&&!S.min)draftPanel()
 return cfg()
}
function toggleForm(k){
 if(!Object.hasOwn(switchNames(),k))return
 const c=layoutChange()
 c[k]=!c[k]
 if(k==='privacy'&&c.profile===3&&!c[k]){
  // Removing the privacy override must not silently escape a presentation.
  if(ruleData().enabled&&ruleData().observed===3||S.workDraft)c.privacy=true
  else selectVisualProfile(0)
 }
}
function moved(arr,from,to){
 if(from<0||to<0||to>=arr.length||to===from)return arr
 const a=arr.slice()
 a.splice(to,0,a.splice(from,1)[0])
 return a
}
function modMove(k,by=0,target=''){
 const arr=draftPanel().modules
 const allowed=['start','apps','wsl'].includes(k)?['start','apps','wsl']:['metrics','tray']
 const room=arr.filter(x=>allowed.includes(x))
 const other=target||room[room.indexOf(k)+by]
 if(room.includes(k)&&room.includes(other))S.workDraft.modules=moved(arr,arr.indexOf(k),arr.indexOf(other))
}
function prepareRedraw(){
 clearHover()
 if(privacy()){el('toast').className='';el('toast').textContent=''}
}
function dispatch(act,source=null,ev=null){
 if(!act)return
 const [k,v,w]=act.split(':'),a=+v
 const c=cfg()
 const wasMenu=S.panel==='context'
 if(wasMenu)dismiss()
 else S.menuTarget=null
 if(S.screen==='board'&&['node','and','fold','enterGroup','parentGroup','attach','addNode','zoom','clearPick','wrapGraph','unpack','eraseNode','applyGraph','revertGraph','previousGraph'].includes(k))return graphAction(k,v,source,ev)
 if(k==='hit')return visitHit(a)
 if(k==='project'){const tabs=pathsFor(v);tabs.list[tabs.selected]='/home/demo/projects';S.dir={...S.dir,[v]:tabs.list[tabs.selected]};return openGuest(v,'files')}
 if(k==='incoming')return incoming(v)
 if(k==='focusStep'&&S.panel==='visits')return browseFocus(a,true)
 if(k==='pop')return popup(v,source)
 if(k==='dismiss')return dismiss(true)
 if(k==='page'){S.prefsSearch='';return page(v)}
 if(k==='return')return previousPage()
 if(k==='mimic'&&v!=='data')return announce(L('Preview only · no changes','Только пример · без изменений'))
 if(k==='reset'){
  dismiss();clearTimeout(contextTimer);clearInterval(simulationTimer);clearInterval(installTimer);clearTimeout(toastId)
  el('toast').className='';S=blank();prepareRedraw();return drawUI(true)
 }
 if(k==='origin'){dismiss();simulateFallback(S.original?'show':'manual')}
 else if(k==='simFault')simulateFallback(v)
 else if(k==='theme')layoutChange().theme=nightly()?'light':'dark'
 else if(k==='tone')c.theme=['dark','light','auto'][a]
 else if(k==='wall')layoutChange().wall=(c.wall+1)%3
 else if(k==='layout'){layoutChange().layout=layouts[a]}
 else if(k==='quick'&&deviceKeys.includes(v))setDeviceValue(v,!cfg()[v])
 else if(k==='flip'||k==='quick')toggleForm(v)
 else if(k==='deviceMode'){S.deviceMode=a;S.deviceMessage=a===1?deviceMessage(a):''}
 else if(k==='lang')document.documentElement.dataset.lang=langRu()?'en':'ru'
 else if(k==='emergency')return popup('urgent',source)
 else if(k==='allOff'){S.guests.forEach(g=>{g.on=false;g.held=true});dismiss()}
 else if(k==='size')S.max=!S.max
 else if(k==='min'){dismiss();S.min=true;S.active='';el('window').hidden=true;drawOther();return drawDock()}
 else if(k==='desktop'){dismiss();S.active=S.min?'':'pulse';drawOther();return drawDock()}
 else if(k==='always')S.top=!S.top
 else if(k==='hold')S.stopped=!S.stopped
 else if(k==='allApps')S.allApps=true
 else if(k==='clearQuery'){S.query='';S.hit=0;S.allApps=false}
 else if(k==='devices'){S.device=v;return popup('devices',source)}
 else if(k==='device')return selectDevice(a)
 else if(k==='keys')c.keys=c.keys==='ENG'?'РУС':'ENG'
 else if(k==='profile'){selectVisualProfile(a);dismiss()}
 else if(['autoContext','context','editProfile','restoreProfile','saveCustom','dropCustom','dropCancel','replaceCustom'].includes(k))contextChoice(k,v,a)
 else if(planControl(k,v,a)){}
 else if(k==='pref'){S.prefsSearch='';S.prefsTab=v;el('view').scrollTop=0}
 else if(k==='updateExample'){
  const owner=S;S.updateDemo=1
  setTimeout(()=>{if(owner!==S)return;S.updateDemo=2;if(S.screen==='about')drawWindow()},950)
 }
 else if(k==='aboutLinks')S.linksDemo=v
 else if(k==='editLayout')draftPanel()
 else if(k==='saveLayout'){if(S.workDraft){S.cfg=structuredClone(S.workDraft);S.plans=PanelPlan.apply(S.plans,S.display||'primary',S.cfg)}S.workDraft=null}
 else if(k==='revertLayout')S.workDraft=null
 else if(k==='resetLayout'){
  const d=draftPanel(),t=initPanel()
  Object.assign(d,PanelPlan.shape(t))
 }
 else if(k==='module'){
  const d=draftPanel()
  if(PanelPlan.mandatory.includes(v))return
  if(d.modules.includes(v))d.modules=d.modules.filter(q=>q!==v)
  else d.modules.splice(v==='clock'?d.modules.length:d.modules.includes('center')&&v!=='metrics'?d.modules.indexOf('center'):d.modules.indexOf('tray'),0,v)
 }
 else if(k==='modMove')modMove(v,+w)
 else if(k==='organize')S.organize=!S.organize
 else if(k==='widget')S.order=moved(S.order||homePieces,a,a+(+w))
 else if(k==='mimic')S.empty=!S.empty
 else if(k==='route'){
  dismiss()
  if(v==='agent'){S.pin='ask';S.floating='ask';if(itemById('ask'))return popup('visits',$('#middle button'));return page('agents')}
  if(v==='memory'){S.pin='ram';S.floating='ram';return popup('visits',$('#middle button'))}
  if(v==='search'){popup('launch',$('.startBtn'));S.query='@ Debian';el('query').value=S.query;el('hits').innerHTML=results();positionPopup();return}
  return goProcess('project')
 }
 else if(k==='app'||k==='launch')return launch(v,source,k==='launch')
 else if(k==='win')return changeWindow(v,'focus',source)
 else if(k==='windows'){S.group=v;return popup('windows',source)}
 else if(k==='closeWin')return changeWindow(v,'close',source)
 else if(k==='topWin'||k==='moveWin'||k==='priorityWin')return changeWindow(v,k.slice(0,-3),source)
 else if(k==='newWin')return tryNewWindow(v)
 else if(k==='readOnly')return announce(winProblem(v))
 else if(k==='pinApp')pinApplication(v)
 else if(k==='moveApp')S.apps=moved(S.apps,S.apps.indexOf(v),S.apps.indexOf(v)+(+w))
 else if(k==='metric'){S.metric=v;return page('resources')}
 else if(k==='noMetric')S.metric=null
 else if(k==='chartRange')S.overview=(S.overview+1)%3
 else if(k==='onlyFav'||k==='bySystem'){S[k]=!S[k];S.procScroll=0}
 else if(k==='systemFilter'){
  const values=['','Windows','Ubuntu-24.04']
  S.systemFilter=values[(values.indexOf(S.systemFilter||'')+1)%values.length];S.procScroll=0
 }
 else if(k==='sort'){S.reverse=S.sort===v?!S.reverse:['cpu','mem'].includes(v);S.sort=v;S.procScroll=0}
 else if(k==='logToggle')S.extended=!S.extended
 else if(k==='proc')return procPress(v,ev)
 else if(k==='process')return goProcess(v)
 else if(k==='processApp')return goProcess(S.windows.find(x=>x.app===v)?.id)
 else if(k==='favorite'){
  const p=processRows().find(x=>x.id===v)
  if(p){S.favorites??=[];S.favorites=S.favorites.includes(p.pid)?S.favorites.filter(i=>i!==p.pid):S.favorites.concat(p.pid)}
 }
 else if(k==='endAsk'){
  const rows=processRows().filter(x=>S.held.includes(v)?S.held.includes(x.id):x.id===v)
  const reason=rows.map(x=>WindowIndex.capability(x,'terminate')).find(Boolean)
  if(reason)return announce(winProblem(reason))
  if(!rows.length||rows.some(x=>x.id.startsWith('extra')))return announce(L('This example is read-only','Этот пример только для чтения'))
  S.ending=rows.map(r=>({...r,ticket:WindowIndex.intent(r,'terminate')}))
  return popup('end',source)
 }
 else if(k==='finishEnd'){
  dismiss()
  const valid=S.ending.filter(w=>WindowIndex.check(S.windows,w.ticket).window)
  if(valid.length!==S.ending.length)announce(winProblem('gone'))
  S.windows=S.windows.filter(x=>!valid.some(w=>w.pid===x.pid&&w.born===x.born))
  S.held=[];S.selected=null;S.ending=null
 }
 else if(!detailCommand(k,v,w,a,c,source))return
 if((k==='saveLayout'||k==='revertLayout')&&S.profileRules?.enabled&&S.profileRules.manual==null)showContext(S.profileRules.observed)
 prepareRedraw();drawUI()
 if(k==='allApps'||k==='clearQuery')focusSoon(el('query'))
}

function detailCommand(k,v,w,a,c,source){
 if(k==='guest')return openGuest(v)
 if(k==='guestTab')return v==='catalog'&&!selectedGuest()?(S.sub='catalog',page('wsl')):openGuest(selectedGuest()?.id,v)
 if(k==='inspectGuest')return openGuest(v,'manage')
 if(k==='guestFiles')return openGuest(v,'files')
 if(k==='guestRun'){
  const g=S.guests.find(x=>x.id===v)
  if(g){g.on=!g.on;g.held=!g.on;g.mem??=256;g.cpu??=.3}
 }
 else if(guestExtraAction(k,v,a))return true
 else if(k==='askRemove')S.deleting=v
 else if(k==='deleteCancel')S.deleting=null
 else if(k==='remove'){
  if(!el('confirmName')||S.deleting!==v||selectedGuest()?.name!==el('confirmName').value)return
  S.guests=S.guests.filter(x=>x.id!==v);S.dist=S.guests[0]?.id||'';S.sub=S.dist?'summary':'catalog';S.deleting=null
 }
 else if(k==='install')return beginInstall()
 else if(k==='cancelInstall'||k==='interrupt'){clearInterval(installTimer);S.installing=0;S.installError=k==='interrupt'}
 else if(k==='port')return openGuest('ubuntu','net')
 else if(k==='service'||k==='auto'){
  const host=svcById(v)?.[1]
  if(!host)return
  S.branch[host]=true
  if(S.screen===(k==='service'?'services':'startup')&&!S.panel)return updateServiceSelection(v)
  const prev=picture()
  S.serviceNotice='';S.revealService=true
  if(k==='service'){S.serviceId=v;return page('services',prev)}
  S.autoTarget=v;return page('startup',prev)
 }
 else if(k==='branch'){const os=osGroups()[a];S.branch[os]=!(S.branch[os]??(a<=1))}
 else if(k==='toggleSvc'||k==='autoSwitch'||k==='svcMode')serviceCommand(k,v,w)
 else if(k==='why'){
  S.serviceNotice=serviceLock(svcById(v));announce(S.serviceNotice)
 }
 else if(k==='quietPeriod'){
  S.quietPeriod={from:1320,to:480,...S.quietPeriod,enabled:!S.quietPeriod?.enabled}
  if(isQuiet()){el('toast').className='';el('toast').textContent=''}
 }
 else if(k==='category')S.feed=['all','unread','agent','later'][a]
 else if(k==='feedTab')S.feedTab=a
 else if(k==='timeRange')S.timeRange=a
 else if(k==='time'){
  S.timeCursor=clamp(90-17*S.events.findIndex(x=>x.id===v),4,94)
  S.timeId=v;S.pin=v
  if(v==='rollback'||v==='ram')return page('opt')
  S.feedTab=0
 }
 else if(k==='reviewText'){
  if(!privacy()&&v===S.answerKey&&S.needsReview?.[v]){
    delete S.needsReview[v];drawUI();focusSoon(el('reply')||el('replyFull'))
  }
  return
 }
 else if(k==='send'){
  const target=source?.closest('[data-record]')?.dataset.record
  if(target&&target!==S.answerKey){S.pin=target;drawUI();return}
  return sendReply(v)
 }
 else if(k==='focusEvent'||k==='showEvent'){
  S.pin=v
  if(k==='focusEvent')return page('feed')
  if(S.panel==='visits'){S.floating=v;S.hover=false}
 }
 else if(k==='pinEvent'){S.pinned=S.pinned===v?null:v}
 else if(k==='mark'){const e=itemById(v);if(e)e.unread=!e.unread}
 else if(k==='later'){const e=itemById(v);if(e)e.later=!e.later}
 else if(k==='readAll')S.events.forEach(e=>e.unread=false)
 else if(k==='revoke'){
  const id=a?'build':'ask',revoke=!S.revoked?.[a]
  S.revoked={...S.revoked,[a]:revoke}
  if(revoke){
   S.events=S.events.filter(e=>e.id!==id)
   for(const name of ['pin','pinned','floating'])if(S[name]===id)S[name]=null
   removeMessage(id)
  }else if(!itemById(id))S.events.unshift(eventBase().find(x=>x.id===id))
 }
 else if(k==='progress'){
  const build=itemById('build')
  if(build){build.progress=Math.min(100,build.progress+16);build.unread=true}
  else return announce(L('Access revoked','Доступ отозван'))
 }
 else if(k==='fail')newStatus('service')
 else if(k==='history'){S.timeId='rollback';return page('timeline')}
 else if(k==='explain'){if(!trialActive()&&S.scope!==1){S.stage='alert';S.scope=1};return page('opt')}
 else if(k==='originObject')return a===1?openGuest('ubuntu'):page(a===0?'resources':'settings')
 else if(k==='scope'){
  if(S.stage==='trial'||S.stage==='compared')return announce(L('Roll back first','Сначала выполните откат'))
  S.scope=a;S.stage='alert'
 }
 else if(k==='trial')return beginTrial()
 else if(k==='compare'&&S.stage==='trial')S.stage='compared'
 else if(k==='failSample'&&!trialActive())S.failSample=!S.failSample
 else if(k==='rollback')return stopTrial()
 else if(k==='newTrial'&&!trialActive()){S.stage='alert'}
 else if(k==='draft'&&!S.empty&&!trialActive())return beginDraft()
 else return false
 return true
}
