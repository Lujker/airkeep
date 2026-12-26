// Demo datasets are generated lazily and use stable per-instance keys.
function processRows(){
 if(S.empty)return []
 if(cfg().crowd&&!S.extras)S.extras=Array.from({length:400},(_,i)=>({id:'extra'+i,app:['agent','chat','editor','terminal'][i%4],title:'Worker '+(i+1),pid:20000+i,born:80000+i,mem:6+i%70,cpu:(i%20)/10,desktop:0,monitor:0}))
 let data=[...S.windows]
 data=Array.from(WindowIndex.windowsIndex(data).processes.values(),v=>v.first)
 if(cfg().crowd)data=data.concat(S.extras.slice(0,Math.max(0,400-data.length)))
 const titles=apps()
 return data.map(w=>({...w,name:titles[w.app]?.[0]||w.app,os:w.app==='terminal'?'Ubuntu-24.04':'Windows'}))
}
function selectedProc(){
 if(S.empty||!S.selected)return
 const w=S.windows.find(x=>x.id===S.selected)||S.extras?.find(x=>x.id===S.selected)
 if(!w)return
 const full=WindowIndex.processKey(w)
 const x=(full?S.windows.find(x=>WindowIndex.processKey(x)===full):null)||w
 return {...x,name:appNames(x.app),os:x.app==='terminal'?'Ubuntu-24.04':'Windows'}
}
function filterRows(){
 let data=processRows()
 const text=S.filter.trim().toLowerCase()
 if(text)data=data.filter(w=>(w.name+' '+w.pid+' '+w.os).toLowerCase().includes(text))
 if(S.systemFilter)data=data.filter(w=>S.systemFilter===w.os)
 if(S.onlyFav)data=data.filter(w=>S.favorites?.includes(w.pid))
 const key=S.sort
 return data.sort((a,b)=>{
  const v=typeof a[key]==='number'?a[key]-b[key]:String(a[key]).localeCompare(String(b[key]))
  if(S.bySystem&&a.os!==b.os)return a.os.localeCompare(b.os)
  return ((S.favorites?.includes(b.pid)?1:0)-(S.favorites?.includes(a.pid)?1:0))||v*(S.reverse?-1:1)||a.pid-b.pid
 })
}
const headings=()=>[['name',L('Process','Процесс')],['pid','PID'],['cpu','CPU'],['mem',L('Memory','Память')],['os',L('System','Система')]]
function drawProcessRows(){
 const table=el('processTable')
 if(!table)return
 const rows=filterRows(),height=35
 const begin=Math.max(0,Math.floor(table.scrollTop/height)-3),end=begin+Math.ceil((table.clientHeight||350)/height)+7
 const w=selectedProc(),selected=new Set(S.held.length?S.held:w?[w.id]:[])
 const before=begin*height,after=Math.max(0,rows.length-end)*height
 const count=el('processCount'),summary=rows.length+' · '+L('selected ','выбрано ')+selected.size
 if(summary!==count.textContent)count.textContent=summary
 const portion=rows.slice(begin,end)
 // Keep pointer capture, visible keyboard focus and the selected element when
 // CPU/RAM change. Rebuild only when the visible identities actually change.
 const bounds=before+'-'+after+'-'+lang()
 const stamp=x=>WindowIndex.identity(x)+'#'+x.app+'#'+(S.favorites?.includes(x.pid)?1:0)
 const same=portion.length>0&&table.dataset.range===bounds&&table.children.length===portion.length+2&&
  portion.every((x,i)=>table.children[i+1].dataset.instance===stamp(x))
 if(same){
  for(const [i,x] of portion.entries()){
   const n=table.children[i+1],taken=selected.has(x.id)
   if(n.classList.contains('on')!==taken){n.classList.toggle('on',taken);n.setAttribute('aria-pressed',String(taken))}
   const load=x.cpu+'%'
   if(n.children[2].textContent!==load)n.children[2].textContent=load
   if(n.dataset.mem!==String(x.mem)){
    n.dataset.mem=String(x.mem)
    n.children[3].textContent=units(x.mem)
   }
  }
  return
 }
 table.dataset.range=bounds
 table.innerHTML=rows.length?'<div style="height:'+before+'px"></div>'+portion.map(x=>{
  const selectedStyle=selected.has(x.id)
  return cmd('proc:'+x.id,'<span class="h cell">'+pad(x.app,21)+'<span class="cut">'+esc(x.name)+'</span>'+(S.favorites?.includes(x.pid)?I('pin',13):'')+'</span>'+
  '<span>'+x.pid+'</span><span class="tint sky">'+x.cpu+'%</span><span class="tint violet">'+units(x.mem)+'</span><span class="cut">'+esc(x.os)+'</span>','tProc '+(selectedStyle?'on':''),
  x.name+' · PID '+x.pid,'aria-pressed="'+selectedStyle+'" data-pid="'+x.pid+'" data-born="'+x.born+'" data-mem="'+x.mem+'" data-instance="'+esc(stamp(x))+'"')
 }).join('')+'<div style="height:'+after+'px"></div>':empty(L('No matching processes','Процессы не найдены'))
}
function processInfo(){
 const w=selectedProc()
 if(!w)return empty(L('Select a process','Выберите процесс'))
 return titleBar(L('Properties','Свойства'),ib('favorite:'+w.id,'pin',L('Favorite','Избранное'),S.favorites?.includes(w.pid)?'on':''))+
 '<div class="h">'+pad(w.app,38)+label(w.name,'PID '+w.pid+' · '+w.os)+'</div><hr>'+
 '<div class="keyList">'+[[L('Path','Путь'),privacy()?masked():'…/'+w.app+'.exe'],['CPU',w.cpu+'%'],[L('Memory','Память'),units(w.mem)],[L('Windows','Окна'),S.windows.filter(x=>x.pid===w.pid).length],[L('Priority','Приоритет'),w.priority||L('Normal','Обычный')]]
 .map(([k,v])=>'<div class="between"><small>'+k+'</small><span class="cut">'+esc(v)+'</span></div>').join('')+'</div><hr>'+
 (WindowIndex.capability(w,'terminate')?note(winProblem(WindowIndex.capability(w,'terminate')),'shield'):'')+
 '<div class="actions">'+btn('windows:'+w.app,L('Windows','Окна'),'stack')+(WindowIndex.capability(w,'terminate')?'':btn('endAsk:'+w.id,L('End task…','Завершить…'),'stop','danger'))+'</div>'
}
function resourcePage(){
 const metric=baseDials().find(d=>d[0]===S.metric)
 const props='<div class="card procInfo">'+processInfo()+'</div>'
 return head(pageName('resources'),cmd('chartRange',['5 min','1 h','24 h'][S.overview]+I('down',12),'link')+flag('bySystem','stack',L('Group by system','Сгруппировать по ОС'),S.bySystem)+btn('logToggle',L('Events','События'),'clock',S.extended?'on':'')+
  flag('hold',S.stopped?'play':'pause',S.stopped?L('Resume','Продолжить'):pauseLabel(),S.stopped))+
 dials(S.metric)+
 (metric?'<div class="card">'+titleBar(metric[1]+' · '+metric[4],ib('noMetric','close',closeLabel()))+'<div class="plot '+metric[5]+'">'+(S.empty?empty(noData()):chart(baseDials().findIndex(d=>d[0]===S.metric)+S.overview*3))+'</div></div>':'')+
 '<div class="grid processGrid"><div class="card tableCard">'+
 '<div class="h filters">'+inputSearch('processQuery',L('Process, PID or system','Процесс, PID или ОС'),S.filter,'grow')+
 '<span id="processCount"></span>'+flag('systemFilter','desk',S.systemFilter||L('Filter by OS','Фильтр по ОС'),S.systemFilter)+flag('onlyFav','pin',L('Favorites','Избранное'),S.onlyFav)+flag('mimic:data','record',L('Toggle missing data','Показать пропуски'),S.empty)+'</div>'+
 '<div class="tProc header">'+headings().map(([k,t])=>cmd('sort:'+k,t+(S.sort===k?I(S.reverse?'down':'up',12):''),'',L('Sort · ','Сортировка · ')+t)).join('')+'</div>'+
 '<div id="processTable" tabindex="0" aria-label="'+pageName('resources')+'"></div></div>'+
 (S.extended?'<div class="card v">'+titleBar(L('Process events','События процессов'),ib('logToggle','close',closeLabel()))+
  S.windows.slice(-5).reverse().map(w=>row('process:'+w.id,pad(w.app),appNames(w.app),L('Started','Запущен')+' · '+w.pid,'')).join('')+'</div>':props)+'</div>'
}
function guestPage(){
 const g=selectedGuest(),catalog=S.sub==='catalog'||!g
 const side='<div class="card side">'+titleBar('WSL',pill(nowRunning()+' / '+S.guests.length,'green'))+
 S.guests.map(x=>row('guest:'+x.id,glyph(x.icon,x.color,26),x.name,guestState(x),dot(x.on?'green':'slate'),!catalog?chosen(g.id,x.id):'')).join('')+
 '<hr>'+row('guestTab:catalog',I('plus',17),L('Catalog','Каталог'),'','',catalog?'on':'')+'</div>'
 const names=[['summary',L('Summary','Сводка'),'home'],['terminal',L('Terminal','Терминал'),'terminal'],['files',L('Storage','Хранилище'),'folder'],
 ['net',L('Network','Сеть'),'net'],['services',pageName('services'),'services'],['packages',L('Packages','Пакеты'),'cube'],['journal',L('Log','Журнал'),'clock'],['manage',L('Manage','Управление'),'sliders']]
 const os=catalog?catalogPage():head(g.name,(g.held?pill(L('Manual stop','Остановлен вручную'),'amber'):'')+btn('guestRun:'+g.id,g.on?L('Stop','Остановить'):L('Start','Запустить'),g.on?'stop':'play',g.on?'':'primary'))+
 '<div class="actions localTabs">'+names.map(([k,t,i])=>btn('guestTab:'+k,t,i,'link '+chosen(k,S.sub))).join('')+'</div>'+
 '<div class="card">'+guestContent(g)+'</div>'
 return '<div class="rail">'+side+'<div class="v">'+os+'</div></div>'
}
function guestContent(g){
 if(S.sub==='manage'){
  if(S.deleting===g.id)return '<div class="v">'+titleBar(L('Delete','Удалить')+' '+g.name+'?')+
   note(L('A simulation of permanent removal. Type the full distribution name to confirm.','Пример безвозвратного удаления. Для подтверждения введите полное имя дистрибутива.'),'alert')+
   '<label>'+esc(g.name)+'<input id="confirmName" class="field" placeholder="'+esc(g.name)+'"></label>'+
   '<label><input id="copyFirst" type="checkbox" checked> '+L('Save a backup first','Сначала сохранить резервную копию')+'</label><p id="backupHint">'+L('With backup','С резервной копией')+'</p>'+
   '<div class="actions">'+btn('deleteCancel',cancelLabel())+btn('remove:'+g.id,L('Remove in demo','Удалить в макете'),'stop','danger','','disabled id="removeGuest"')+'</div></div>'
  return titleBar(L('Management','Управление'))+row('mimic:backup',I('stack'),L('Backups','Копии'),'TAR · 14:15')+
   row('mimic:config',I('sliders'),L('Configuration','Конфигурация'),'.wslconfig · /etc/wsl.conf')+
   row('askRemove:'+g.id,I('stop'),L('Delete distribution…','Удалить дистрибутив…'),g.name)
 }
 if(!g.on)return note(L('This distribution is stopped. Viewing details will not start it.','Дистрибутив остановлен. Просмотр настроек его не запустит.'),'pause')+
 '<div class="setting">'+glyph('disk')+label(L('On disk','На диске'),units(g.used,'GB'))+btn('guestTab:manage',L('Manage','Управление'),'sliders')+'</div>'
 if(S.sub==='summary')return titleBar(L('Last 5 minutes','Последние 5 минут'),pill(guestState(g),'green'))+
 '<div class="guestStats">'+[['CPU',g.cpu+'%','sky'],[L('Memory','Память'),units(g.mem/1024,'GB'),'violet'],[L('Disk','На диске'),units(g.used,'GB'),'amber']].map(([t,v,c],i)=>'<div class="stat '+c+'">'+label(t,v)+chart(i)+'</div>').join('')+'</div><hr>'+
 row('guestTab:services',I('services'),pageName('services'),g.units+' · systemd')+
 row('guestTab:net',I('net'),L('Network','Сеть'),g.id==='docker'?'Docker Engine':'localhost · 8080')+
 row('explain',I('ram'),L('Memory details','Анализ памяти'),units(g.mem))
 if(S.sub==='terminal')return titleBar(L('Terminal preview','Макет терминала'),pill(L('Offline','Автономно')))+
 '<div class="term"><code>$ pwd<br>/home/demo<br>$ </code><input id="consoleDraft" aria-label="'+L('Unexecuted text','Текст без выполнения')+'" value="'+esc(S.term?.[g.id]||'')+'"></div>'+
 '<p>'+L('Text stays in the mock terminal. Commands are not executed.','Текст сохраняется в макете терминала. Команды не выполняются.')+'</p>'
 if(S.sub==='files')return titleBar(S.dir?.[g.id]||'/home/demo',ib('folder:home','up',L('Parent directory','Вверх')))+['projects','src','docs','build'].map((t,i)=>row('folder:'+t,pad('files'),t,'drwxr-xr-x',units(145-i*23))).join('')
 if(S.sub==='services')return serviceRows(g.name)
 if(S.sub==='net')return titleBar(L('Listening ports','Открытые порты'))+row('service:nginx',I('globe'),'nginx','127.0.0.1 · TCP','8080')+row('service:ssh',I('terminal'),'OpenSSH','127.0.0.1 · TCP','22')
 if(S.sub==='packages')return titleBar(L('Packages','Пакеты'))+['nginx','bash','systemd'].map((p,i)=>row('mimic:package',I('cube'),p,'apt · amd64',['1.26','5.2','255'][i])).join('')
 return titleBar(L('Journal','Журнал'))+note('14:32 · systemd · '+L('Started','Запущено')+' nginx')+note('14:28 · '+g.name+' · '+L('Ready','Готово'))
}
function catalogPage(){
 const id='openSUSE-Tumbleweed',exists=S.guests.some(g=>g.id==='suse')
 return head(L('Distribution catalog','Каталог дистрибутивов'))+
 '<div class="card v">'+note(L('Example installation only. No download.','Пример установки. Ничего не скачивается.'))+
 '<div class="h">'+glyph('cube','green',38)+label(id,'Microsoft WSL · x64')+
 (exists?btn('guest:suse',openLabel(),'right'):S.installing?'<div class="v grow">'+progress(S.installing)+btn('cancelInstall',cancelLabel(),'close','link')+'</div>':btn('install',L('Install in demo','Установить в макете'),'plus'))+'</div>'+
 (S.installError?note(L('Download interrupted. Try again.','Загрузка прервана. Можно повторить.'),'alert'):'')+
 (S.installing?btn('interrupt',L('Simulate failure','Проверить ошибку'),'alert','link'):'')+'</div>'
}

function serviceRows(os){
 const visible=serviceData.filter(([,host])=>host===os)
 return visible.map(([k,host,t,origin,mode])=>{
  const active=S.serviceStatus?.[k]||origin
  const tag=active==='unknown'?noData():active==='running'?L('Running','Работает'):L('Stopped','Остановлена')
  return row('service:'+k,glyph('services',host==='Windows'?'sky':'green',24),k,t,'<span class="svcTail">'+dot(active==='running'?'green':'slate')+tag+'</span>',chosen(S.serviceId,k))
 }).join('')||empty(noData())
}
const osGroups=()=>['Windows',...S.guests.map(g=>g.name)]
function servicePage(){
 const x=serviceData.find(([k])=>k===S.serviceId)||serviceData[0]
 const [k,host,t,base,mode]=x,state=S.serviceStatus?.[k]||base
 const available=state!=='unknown'&&(host==='Windows'||S.guests.find(g=>g.name===host)?.on)
 return head(pageName('services'),btn('page:startup',pageName('startup'),'startup'))+
 '<div class="grid"><div class="card lists">'+osGroups().map((os,i)=>groupBlock(os,i,()=>serviceRows(os))).join('')+'</div>'+
 '<div class="card v">'+titleBar(k,pill(host))+'<p>'+esc(t)+'</p><div class="setting">'+glyph('clock')+label(pageName('startup'),mode)+btn('auto:'+k,openLabel(),'right','link')+'</div>'+
 (available?'<div class="actions">'+btn('toggleSvc:'+k,state==='running'?L('Stop','Остановить'):L('Start','Запустить'),state==='running'?'stop':'play')+'</div>':note(L('Unavailable while the guest is stopped.','Недоступно, пока дистрибутив остановлен.')))+
 note(L('Right-click a service or press Shift+F10 to see its actions.','ПКМ по службе или Shift+F10 открывает меню действий.'))+'</div></div>'
}
function groupBlock(os,i,content){
 const open=S.branch[os]??(i<=1)
 return cmd('branch:'+i,I(open?'down':'right',14)+glyph(i===0?'start':S.guests[i-1].icon,i===0?'sky':S.guests[i-1].color,22)+'<b>'+esc(os)+'</b>','groupTitle','','aria-expanded="'+open+'"')+(open?'<div class="groupItems">'+content()+'</div>':'')
}
function startupPage(){
 return head(pageName('startup'),btn('page:board',pageName('board'),'board'))+
 '<div class="card bounded lists">'+osGroups().map((os,i)=>groupBlock(os,i,()=>{
  const data=serviceData.filter(x=>x[1]===os)
  const on=!i||S.guests[i-1].on
  return (on?'':note(L('Read-only until manually started.','Только чтение до ручного запуска.'),'shield'))+
   (data.length?data.map(([k,,t,,mode])=>'<div class="setting">'+
   row('auto:'+k,glyph('services','violet',22),k,t,mode,chosen(k,S.autoTarget))+
   (on?toggle('autoSwitch:'+k,S.startup?.[k]??(['Enabled','Automatic'].includes(mode)),pageName('startup')+' · '+k):I('shield',17))+'</div>').join(''):empty(noData()))
 })).join('')+'</div>'
}
// The board is an independent visual draft. Never feed sample objects to a runtime.
const makeNodes=()=>[['windows','start','Windows','sky',3,29],['wsl','ubuntu','Ubuntu-24.04','coral',37,12],['work','braces','Build','violet',68,35],['pulse','pulse','Pulse','sky',30,66]]
function boardPage(){
 if(!S.graph)S.graph={nodes:makeNodes(),edges:[['windows','wsl'],['windows','pulse'],['wsl','work'],['pulse','work']],and:true}
 const g=S.graph,cur=g.nodes.find(n=>n[0]===S.node)||g.nodes[0]
 const lines=g.edges.map(([a,b],i)=>{
  const o=g.nodes.find(n=>n[0]===a),t=g.nodes.find(n=>n[0]===b)
  if(!o||!t)return ''
  const x=o[4]+11,y=o[5]+8,u=t[4]+11,v=t[5]+8
  return '<path class="wire '+(S.edge===i?'focus':'')+'" data-edge="'+i+'" d="M'+x+' '+y+' C'+(x+26)+' '+y+' '+(u-26)+' '+v+' '+u+' '+v+'" vector-effect="non-scaling-stroke" />'
 }).join('')
 const nodes=g.nodes.map(([k,i,t,c,x,y])=>cmd('node:'+k,'<div class="h">'+glyph(i,c,25)+label(t,k==='windows'?L('Sign-in','Вход'):k==='work'?(g.and?'AND':'OR'):L('On success','При успехе'))+'</div>'+
   (S.fold===k?'<div class="subGraph"><span>'+I('play',13)+'</span>'+I('right',13)+'<span>'+I('services',13)+'</span>'+I('right',13)+'<span>'+I('ok',13)+'</span></div>':'')+'<i class="socket"></i>',
   'node '+c+' '+(cur?.[0]===k?'focus':''),t,'data-node="'+k+'" style="left:'+x+'%;top:'+y+'%"')).join('')
 return head(pageName('board'),pill(S.draft?L('Draft · disabled','Черновик · выкл.'):L('Sample graph','Пример графа'),'violet')+
   ib('zoom:-1','min',L('Zoom out','Уменьшить'))+'<small>'+S.boardZoom+'%</small>'+ib('zoom:1','plus',L('Zoom in','Увеличить'))+
   btn('revertGraph',L('Revert','Откатить'),'back')+btn('applyGraph',L('Apply to demo','Применить в макете'),'ok','primary'))+
 '<div class="boardWrap"><div class="canvas"><div class="boardSheet" style="width:'+S.boardZoom+'%;height:'+S.boardZoom+'%"><svg viewBox="0 0 100 100" preserveAspectRatio="none">'+lines+'</svg>'+nodes+'</div></div>'+
 '<div class="card v">'+titleBar(L('Properties','Свойства'))+(cur?'<h2>'+esc(cur[2])+'</h2>'+
 (S.edge!=null?'<small>'+L('Connection','Связь')+' '+(S.edge+1)+'</small>':'')+
 '<small>'+L('Incoming connections','Входящие связи')+'</small>'+split('and',['AND','OR'],g.and?0:1)+
 btn('fold:'+cur[0],S.fold===cur[0]?L('Collapse','Свернуть'):L('Expand','Раскрыть'),'stack')+
 btn('attach:'+cur[0],S.attaching?L('Select a target','Выберите цель'):L('Connect','Соединить'),'right')+
 (cur[0]==='windows'?'<div class="actions">'+btn('page:services',pageName('services'),'services','link')+btn('page:startup',pageName('startup'),'startup','link')+'</div>':''):'')+
 '<hr>'+titleBar(L('Library','Библиотека'))+btn('addNode:ram',L('Memory','Память'),'ram')+btn('addNode:bell',L('Notify','Уведомить'),'bell')+
 (S.draft?'<small>'+L('From diagnostics. No commands will run.','Из диагностики. Ничего не запускается.')+'</small>':'')+'</div></div>'
}
