// Services and startup read one catalog. Only the visible range is mounted.
const modes=()=>({Automatic:L('Automatic','Автоматически'),Delayed:L('Delayed','Отложенный'),Manual:L('Manual','Вручную'),Disabled:L('Disabled','Отключено'),Enabled:L('Enabled','Включено')})
const serviceLabel=k=>modes()[k]||k
const osGroups=()=>['Windows',...S.guests.map(g=>g.name)]
function serviceInventory(){
 if(!cfg().crowd)return serviceData
 if(!S.allServices)S.allServices=serviceData.concat(Array.from({length:850-serviceData.length},(_,i)=>[
  'SampleService'+String(i+1).padStart(3,'0'),i%11?'Windows':'Ubuntu-24.04','Sample '+(i+1),i%4?'running':'stopped',i%3?'Automatic':'Manual'
 ]))
 return S.allServices
}
const svcById=k=>serviceInventory().find(x=>x[0]===k)
const preset=x=>S.serviceMode?.[x[0]]||x[4]
const statusOf=x=>S.serviceStatus?.[x[0]]||x[3]
const serviceActive=x=>S.startup?.[x[0]]??['Enabled','Automatic','Delayed'].includes(preset(x))
function serviceLock(x){
 if(!x)return L('No current service data','Нет актуальных данных службы')
 if(x[0]==='Airkeep')return L('This protected monitor is managed in Permissions.','Защищённый монитор настраивается в разделе разрешений.')
 if(x[1]!=='Windows'&&!S.guests.some(g=>g.name===x[1]&&g.on))return L('Read-only. Distribution stopped.','Только чтение. Дистрибутив остановлен.')
 if(S.deviceMode===2)return deviceMessage(2)
 return ''
}
function serviceCommand(k,id,parameter){
 const x=svcById(id)
 let reason=serviceLock(x)
 if(!reason&&S.deviceMode===3)reason=deviceMessage(3)
 if(reason){S.serviceNotice=reason;announce(reason);return}
 S.serviceNotice=''
 if(k==='toggleSvc'){
  S.serviceStatus={...S.serviceStatus,[id]:statusOf(x)==='running'?'stopped':'running'}
 }else if(k==='autoSwitch'){
  const enabled=!serviceActive(x)
  S.startup={...S.startup,[id]:enabled}
  S.serviceMode={...S.serviceMode,[id]:enabled?(x[1]==='Windows'?'Automatic':'Enabled'):'Disabled'}
 }else if(k==='svcMode'&&Object.hasOwn(modes(),parameter)){
  const permitted=x[1]==='Windows'?['Automatic','Delayed','Manual','Disabled']:['Enabled','Disabled']
  if(!permitted.includes(parameter))return
  S.serviceMode={...S.serviceMode,[id]:parameter}
  S.startup={...S.startup,[id]:['Automatic','Delayed','Enabled'].includes(parameter)}
 }
}
function kindBar(x){
 const key=x[0],os=x[1]
 const modes=os==='Windows'?['Automatic','Delayed','Manual','Disabled']:['Enabled','Disabled']
 return '<div class="actions svcModes">'+modes.map(k=>btn('svcMode:'+key+':'+k,serviceLabel(k),'',chosen(preset(x),k))).join('')+'</div>'
}
function serviceRows(os){
 const visible=serviceInventory().filter(([,host])=>host===os)
 return visible.slice(0,12).map(x=>{
  const [k,,t]=x,active=statusOf(x)
  const tag=active==='unknown'?noData():active==='running'?L('Running','Работает'):L('Stopped','Остановлена')
  return row('service:'+k,glyph('services',os==='Windows'?'sky':'green',24),k,t,'<span class="svcTail">'+dot(active==='running'?'green':'slate')+tag+'</span>',chosen(S.serviceId,k))
 }).join('')+(visible.length>12?btn('service:'+visible[0][0],L('See all','Все службы')+' · '+visible.length,'right','link'):'')+(!visible.length?empty(noData()):'')
}
function serviceList(){
 const rows=[],q=String(S.svcFilter||'').trim().toLowerCase(),all=serviceInventory()
 osGroups().forEach((os,i)=>{
  const items=all.filter(x=>x[1]===os&&(!q||[x[0],x[2],x[1]].some(t=>t.toLowerCase().includes(q))))
  const open=S.branch[os]??(i<=1)
  if(q&&!items.length)return
  rows.push({k:'branch:'+i,os,i,open,count:items.length})
  if(open)for(const x of items)rows.push({k:(S.screen==='startup'?'auto:':'service:')+x[0],x})
 })
 return rows
}
function serviceItem(r){
 if(!r.x){
  const g=S.guests[r.i-1]
  return cmd(r.k,I(r.open?'down':'right',14)+glyph(!r.i?'start':g.icon,!r.i?'sky':g.color,22)+'<b class="cut">'+esc(r.os)+'</b><small>'+r.count+'</small>',
   'groupTitle',r.os,'aria-expanded="'+r.open+'"')
 }
 const x=r.x,[k,os,t]=x,kind=S.screen==='startup',active=statusOf(x)
 const lock=serviceLock(x),yes=serviceActive(x)
 const side=kind?serviceLabel(preset(x)):active==='unknown'?noData():active==='running'?L('Running','Работает'):L('Stopped','Остановлена')
 const id=kind?S.autoTarget:S.serviceId
 const extra=lock?ib('why:'+k,'shield',lock,'smallIb'):kind?toggle('autoSwitch:'+k,yes,pageName('startup')+' · '+k):''
 return '<div class="svcEntry h">'+row(r.k,glyph('services',os==='Windows'?'sky':'green',23),k,t,
  '<span class="svcTail">'+dot((kind?yes:active==='running')?'green':'slate')+esc(side)+'</span>',chosen(id,k))+extra+'</div>'
}
function paintServiceList(restore=false){
 const list=el('serviceTable')
 if(!list)return
 const rows=serviceList(),count=rows.filter(r=>r.x).length,h=40
 const head=el('svcCount'),selected=S.screen==='startup'?S.autoTarget:S.serviceId
 if(head)head.textContent=count+' / '+serviceInventory().length
 let top=restore?(S.tableOffsets?.[S.screen]||0):list.scrollTop
 if(S.revealService){
  const place=rows.findIndex(r=>r.x?.[0]===selected)
  if(place>=0&&(place*h<top||(place+1)*h>top+list.clientHeight))top=Math.max(0,place*h-80)
  S.revealService=false
 }
 top=Math.min(top,Math.max(0,rows.length*h-list.clientHeight))
 const first=Math.max(0,Math.floor(top/h)-3),end=first+Math.ceil((list.clientHeight||330)/h)+7
 const slice=rows.slice(first,end)
 const bands=[first,end,rows.length,lang(),S.screen].join('-')
 const stamp=r=>!r.x?[r.os,r.count,r.open].join('|'):[r.k,statusOf(r.x),preset(r.x),serviceActive(r.x),serviceLock(r.x),selected===r.x[0]].join('|')
 const existing=Array.from(list.querySelectorAll('.svcLine'))
 const reuse=existing.length===slice.length&&bands===list.dataset.band&&slice.every((r,i)=>existing[i].dataset.key===r.k)
 const current=document.activeElement?.dataset.act
 if(reuse){
  for(const [i,r] of slice.entries()){
   const n=existing[i],s=stamp(r)
   if(n.dataset.stamp!==s){n.dataset.stamp=s;n.innerHTML=serviceItem(r)}
  }
 }else{
  list.dataset.band=bands
  list.innerHTML=!rows.length?empty(L('No matches','Совпадений нет')):
    '<div style="height:'+(first*h)+'px"></div>'+slice.map(r=>'<div class="svcLine" data-key="'+esc(r.k)+'" data-stamp="'+esc(stamp(r))+'">'+serviceItem(r)+'</div>').join('')+
    '<div style="height:'+Math.max(0,(rows.length-end)*h)+'px"></div>'
  if(top!==list.scrollTop)list.scrollTop=top
 }
 if(current&&document.activeElement===document.body)focusSoon(Array.from(list.querySelectorAll('[data-act]')).find(n=>n.dataset.act===current))
}
function selectedService(){
 const aut=S.screen==='startup',id=aut?S.autoTarget:S.serviceId
 return svcById(id)||serviceInventory().find(x=>x[1]==='Windows')
}
function servicePane(x,aut){
 if(!x)return empty(noData())
 const [k,host,t]=x,state=statusOf(x),lock=serviceLock(x)
 return titleBar(k,pill(host))+'<p>'+esc(t)+'</p>'+
 '<div class="setting">'+glyph('clock')+label(pageName('startup'),serviceLabel(preset(x)))+
 btn((aut?'service:':'auto:')+k,aut?L('Source','Источник'):openLabel(),'right','link')+'</div>'+
 (S.serviceNotice?note(S.serviceNotice,'alert'):'')+
 (lock?note(lock,'shield'):kindBar(x)+(aut?'':'<div class="actions">'+btn('toggleSvc:'+k,state==='running'?L('Stop','Остановить'):L('Start','Запустить'),state==='running'?'stop':'play')+'</div>'))+
 '<hr>'+note(aut?L('Edits this source only. The Airkeep queue stays unchanged.','Меняется только выбранный источник. Очередь Airkeep не затрагивается.'):
 L('Right-click a service or press Shift+F10 to see its actions.','ПКМ по службе или Shift+F10 открывает меню действий.'))
}
function serviceArea(aut=false){
 const x=selectedService()
 if(x){if(aut)S.autoTarget=x[0];else S.serviceId=x[0]}
 return head(pageName(aut?'startup':'services'),btn(aut?'page:board':'page:startup',pageName(aut?'board':'startup'),aut?'board':'startup'))+
 '<div class="grid svcWrap"><div class="card lists">'+
 '<div class="h filters">'+inputSearch('svcQuery',L('Find a service or source','Найти службу или источник'),S.svcFilter,'grow')+
 '<small id="svcCount"></small>'+flag('flip:crowd','stack',L('Show 850 sample services','Показать 850 тестовых служб'),cfg().crowd)+'</div>'+
 '<div id="serviceTable" tabindex="0" aria-label="'+pageName(S.screen)+'"></div></div>'+
 '<div class="card v" id="svcDetails">'+servicePane(x,aut)+'</div></div>'
}
function servicePage(){return serviceArea()}
function startupPage(){return serviceArea(true)}
function updateServiceSelection(name){
 if(!el('serviceTable'))return
 if(S.screen==='startup')S.autoTarget=name
 else S.serviceId=name
 S.serviceNotice=''
 paintServiceList()
 el('svcDetails').innerHTML=servicePane(selectedService(),S.screen==='startup')
 focusSoon($$('#serviceTable [data-act]').find(n=>n.dataset.act===(S.screen==='startup'?'auto:':'service:')+name))
}
function serviceActions(target,k){
 const x=svcById(k)
 if(!x)return []
 const open=[target==='auto'?['service:'+k,'services',L('Open source','Открыть источник')]:['auto:'+k,'startup',pageName('startup')]]
 if(serviceLock(x))return open.concat([['why:'+k,'shield',L('Why read-only?','Почему только чтение?')]])
 const states=x[1]==='Windows'?['Automatic','Delayed','Manual','Disabled']:['Enabled','Disabled']
 return open.concat([['toggleSvc:'+k,statusOf(x)==='running'?'stop':'play',statusOf(x)==='running'?L('Stop','Остановить'):L('Start','Запустить')]],
  states.map(m=>['svcMode:'+k+':'+m,preset(x)===m?'ok':'clock',serviceLabel(m)]))
}
