// The preview is an inert copy of the exact bar DOM, measured after layout.
// It has no providers and can't dispatch a second action or start a poll.
const screenNumber=()=>S.display==='secondary'?1:0
const availableWidth=()=>screenNumber()?Math.min(innerWidth,1024):innerWidth
const panelTheme=()=>cfg().panelTheme==='match'||cfg().high?'':cfg().panelTheme
const customLabel=()=>L('Customize panel','Настроить панель')
function adjustBar(element,c=cfg()){
 const tone=panelTheme()
 if(tone)element.dataset.tone=tone
 else delete element.dataset.tone
 element.dataset.density=c.density
 element.style.setProperty('--radius',c.radius+'px')
 element.style.setProperty('--panel-gap',c.gap+'px')
 element.style.setProperty('--dock-title',c.tint==='violet'?'var(--violet)':c.tint==='mint'?'var(--green)':'var(--sky)')
 element.style.setProperty('--panel-alpha',c.glass&&!c.high?c.opacity+'%':'100%')
 element.style.setProperty('--glass',c.glass&&!c.high&&c.blur?'blur('+c.blur+'px) saturate(135%)':'none')
 element.classList.toggle('separated',c.separators)
}
function decorateBar(){
 const c=cfg(),root=el('desktop')
 adjustBar(root,c)
 root.style.maxWidth=Math.max(280,availableWidth()-(c.layout==='Classic'?0:24))+'px'
 root.style.marginInline='auto'
 root.classList.toggle('slim',availableWidth()<1100)
 root.classList.toggle('autohide',c.autoHide&&!S.original&&!S.panel&&!S.workDraft)
 root.toggleAttribute('data-trial',!!S.workDraft)
 if(S.original){root.style.maxWidth='';return}
 const bar=el('dock')
 if(!bar)return
 const after=$('#dock .rightTray'),middle=el('middle')
 for(const [role,n] of [['center',middle],['clock',$('#dock .timeBtn')],['metrics',$('#dock .miniMeters')],['wsl',$('#dock .guestStat')],['tray',$('#dock .sysBtn')]]){
  if(n)n.dataset.component=role
 }
 const centre=middle.getBoundingClientRect()
 const crowd=box=>box.scrollWidth>box.clientWidth+1||Array.from(box.children).some(n=>n.getBoundingClientRect().right>centre.left+1&&n.getBoundingClientRect().left<centre.right-1)
 const right=$('#dock .end'),left=$('#dock .start')
 if(!right||!left)return
 // Drop text widths first. Secondary metrics remain reachable in the overflow panel.
 if(crowd(right)||crowd(left))root.classList.add('slim')
 const hidden=[]
 const list=$('#dock .miniMeters')
 const overflow=()=>{
  if(!after.querySelector('[data-act="pop:widgets"]'))after.insertAdjacentHTML('afterbegin',ib('pop:widgets','more',L('More widgets','Ещё виджеты')))
 }
 if(list){
  while(crowd(right)&&list.children.length){
   overflow()
   const n=list.lastElementChild
   hidden.unshift(n.dataset.act)
   n.remove()
   if(!list.children.length)list.remove()
  }
 }
 if(crowd(right)){$('#dock .timeBtn')?.remove();overflow()}
 const apps=$('#dock .appGroup')
 if(apps){
  while(crowd(left)&&apps.querySelector('.app')){
   const xs=Array.from(apps.querySelectorAll('.app')).reverse()
   const target=xs.find(x=>x.dataset.app!=='pulse')||xs[0]
   target.remove()
   if(!apps.querySelector('[data-act="pop:more"]'))apps.insertAdjacentHTML('beforeend',ib('pop:more','more',L('More windows','Ещё окна')))
  }
 }
 S.overflow=hidden
}
function showPanelPreview(){
 const box=el('layoutPreview'),dock=el('dock')
 if(!box||!dock)return
 const root=box.shadowRoot||box.attachShadow({mode:'open'})
 const style=document.createElement('style')
 style.textContent=document.querySelector('head style').textContent.replace(/#(dock|middle|desktop)\b/g,'#copy-$1').replaceAll('[data-act','[data-demo')+
  ' :host{display:block;position:relative;min-height:64px} .replica{position:absolute;inset:0;display:grid;align-content:center;justify-content:center;pointer-events:none} .railCopy{transform-origin:center} #copy-desktop{position:static;inset:auto} .island{box-shadow:0 2px 6px #0001}'
 const replica=document.createElement('div')
 replica.className='replica '+document.documentElement.className
 replica.inert=true
 const shadow=el('desktop').cloneNode(true)
 shadow.classList.remove('autohide')
 shadow.id='copy-desktop'
 for(const n of shadow.querySelectorAll('[id]'))n.id='copy-'+n.id
 for(const n of shadow.querySelectorAll('[data-act]')){n.dataset.demo=n.dataset.act;n.removeAttribute('data-act');n.tabIndex=-1}
 const width=Math.ceil(dock.getBoundingClientRect().width)
 const scale=Math.min(1,Math.max(1,box.clientWidth-4)/Math.max(1,width))
 shadow.style.cssText+=';width:'+width+'px!important;display:block;max-width:none;transform-origin:center;transform:scale('+scale+')'
 replica.append(shadow)
 root.replaceChildren(style,replica)
 box.dataset.width=width
 box.dataset.scale=scale.toFixed(3)
}
function renderPanelGroup(){
 const c=cfg(),group=S.builderGroup||'center'
 const page=S.builderPage||0
 const names=[L('Modules','Модули'),L('Style','Вид'),L('Actions','Действия')]
 const selectable=PanelPlan.custom.filter(k=>c.modules.includes(k))
 const section=selectable.includes(group)?group:'center'
 const top='<div class="h wrap">'+split('builderTab',names,page)+'<span class="push"></span>'+
    btn('resetGroup:'+['modules','appearance','bindings'][page],L('Reset this group','Сбросить группу'),'back','link')+'</div><hr>'
 if(page===1){
  const slide=(k,t,lo,hi,unit)=>'<div class="slide"><label for="sl-'+k+'">'+t+'</label><input id="sl-'+k+'" type="range" min="'+lo+'" max="'+hi+'" data-slide="'+k+'" value="'+c[k]+'"><output>'+c[k]+unit+'</output></div>'
  return top+titleBar(L('Panel theme','Тема панели'),split('panelTheme',[L('Follow Airkeep','Как у Airkeep'),...themes().slice(0,2)],['match','dark','light'].indexOf(c.panelTheme)))+
   titleBar(L('Scale','Размер'),split('panelDensity',[L('Small','Малый'),L('Normal','Обычный'),L('Large','Крупный')],['small','normal','large'].indexOf(c.density)))+
   titleBar(L('Accent','Акцент'),split('panelTint',[L('Sky','Небо'),L('Violet','Сирень'),L('Mint','Мята')],['cyan','violet','mint'].indexOf(c.tint)))+
   slide('radius',L('Corners','Скругление'),6,25,' px')+slide('gap',L('Spacing','Промежутки'),4,14,' px')+
   (c.glass&&!c.high?slide('opacity',L('Opacity','Непрозрачность'),65,100,'%')+slide('blur',L('Blur','Размытие'),0,48,' px'):
   note(L('Transparency and blur are disabled by appearance settings.','Прозрачность и размытие выключены в оформлении.')))+
   settingRow('top','desk')+settingRow('autoHide','hide')+settingRow('separators','stack')
 }
 if(page===2){
  const words={default:L('Default','Обычное'),activity:activityTitle(),settings:settingsLabel(),resources:pageName('resources'),wsl:'WSL',quick:quickLabel(),calendar:L('Calendar','Календарь'),tray:L('Tray','Трей'),guests:L('Distributions','Дистрибутивы'),off:L('Nothing','Ничего')}
  const select=(k,t,allowed,current)=>'<label class="setting"><span class="grow">'+esc(t)+'</span><select data-select="'+k+'" aria-label="'+esc(t)+'">'+allowed.map(v=>'<option value="'+v+'"'+(v===current?' selected':'')+'>'+esc(words[v]||moduleLabel(v))+'</option>').join('')+'</select></label>'
  return top+select('module',L('Module','Модуль'),selectable,section)+
   [['hover',L('Hover','Наведение')],['left',L('Left click','ЛКМ')],['right',L('Right click','ПКМ')]].map(([k,t])=>select('binding:'+section+':'+k,t,k==='hover'?['default','activity','off','guests','quick']:PanelPlan.targets,c.bindings?.[section]?.[k]||'default')).join('')+
   '<hr>'+note(L('Actions affect only the selected module. The bell still opens Activity.','Изменения действуют только на выбранный модуль. Колокольчик всегда открывает активность.'))
 }
 const allowed=k=>['apps','wsl','start','metrics','tray'].includes(k)
 const active=k=>c.modules.includes(k)
 const list=c.modules.concat(PanelPlan.shape().modules.filter(k=>!active(k)))
 const selected=PanelPlan.mandatory
 return top+list.map(k=>'<div class="setting module" data-drop="panel:'+k+'" '+(active(k)&&allowed(k)?'draggable="true" data-order="panel:'+k+'"':'')+'>'+
   glyph(mIcon(k),'blue',25)+label(moduleLabel(k))+
   (active(k)&&allowed(k)?ib('modMove:'+k+':-1','left',L('Move left','Сдвинуть влево'))+ib('modMove:'+k+':1','right',L('Move right','Сдвинуть вправо')):'')+
   (selected.includes(k)?pill(L('Required','Обязательно'),'sky'):toggle('module:'+k,active(k),moduleLabel(k)))+'</div>').join('')+
  '<hr>'+titleBar(pageName('resources'),btn('resetGroup:metrics',L('Reset','Сбросить'),'back','link'))+
  '<div class="actions">'+baseDials().map(([k,t])=>btn('dataTile:'+k,t,k,c.widgets.includes(k)?'on':'','',active('metrics')?'':'disabled')).join('')+'</div>'+
  (!active('metrics')?note(L('Enable Resources to edit these widgets.','Включите «Ресурсы» для настройки виджетов.')):'')+
  settingRow('crowd','stack')+settingRow('localWindows','desk')
}
function panelBuilder(){
 const c=cfg(),active=screenNumber()
 return '<div class="card panelDesign">'+titleBar(layoutLabel(),split('layout',layouts,layouts.indexOf(c.layout)))+
   titleBar(L('Display','Экран'),split('display',[L('Primary','Основной'),L('Second','Второй')],active))+
   '<div class="previewDock"><div class="previewBg"><div class="previewTip">'+I('bell',17)+'<span>'+esc(eventText(selectedEvent()||eventBase()[0])[0])+'</span>'+countBadge()+'</div><div id="layoutPreview" aria-hidden="true"></div></div></div>'+
   '<div class="h wrap">'+btn('pop:profiles',profiles()[c.profile],'point')+btn('pop:visits',activityTitle(),'bell')+
   btn('resetLayout',L('Reset layout','Сбросить раскладку'),'back','push link')+'</div>'+
   (S.workDraft?note(L('Apply or discard this preview before switching displays.','Примените или отмените изменения перед сменой экрана.')):'')+'</div>'+
   '<div class="card panelControls">'+renderPanelGroup()+'</div>'+contextPanel()
}
function configureBinding(n){
 const [kind,role,action]=n.dataset.select.split(':')
 if(kind==='module')S.builderGroup=n.value
 if(kind==='binding'&&PanelPlan.custom.includes(role)){
  const c=draftPanel()
  c.bindings[role]={...c.bindings[role],[action]:n.value}
  c.bindings=PanelPlan.shape(c).bindings
 }
 drawUI()
 focusSoon($$('[data-select]').find(x=>x.dataset.select===n.dataset.select))
}
function planControl(k,v,a){
 if(k==='builderTab')S.builderPage=a
 else if(k==='display'){
  if(S.workDraft)return announce(L('Apply or cancel changes first.','Сначала примените или отмените изменения.'))||true
  S.plans=PanelPlan.apply(S.plans,S.display||'primary',S.cfg)
  S.display=a?'secondary':'primary'
  Object.assign(S.cfg,PanelPlan.shape(S.plans.displays[S.display]))
 }else if(k==='panelTheme')draftPanel().panelTheme=['match','dark','light'][a]
 else if(k==='panelDensity')draftPanel().density=['small','normal','large'][a]
 else if(k==='panelTint')draftPanel().tint=['cyan','violet','mint'][a]
 else if(k==='dataTile'){
  const d=draftPanel()
  d.widgets=d.widgets.includes(v)?d.widgets.filter(x=>x!==v):[...d.widgets,v]
 }else if(k==='resetGroup'){
  const d=draftPanel()
  Object.assign(d,PanelPlan.resetGroup(d,v))
 }else return false
 return true
}
function moduleAction(b,kind){
 const key=b.closest('[data-component]')?.dataset.component
 const val=cfg().bindings?.[key]?.[kind]
 const acts={activity:'pop:visits',quick:'pop:settings',calendar:'pop:clock',resources:'page:resources',wsl:'page:wsl',tray:'pop:tray',settings:'page:settings',guests:'pop:guests',off:'off'}
 return val&&Object.hasOwn(acts,val)?acts[val]:''
}
function extraWidgets(){
 return popHeading(L('Widgets','Виджеты'))+baseDials().filter(([k])=>cfg().widgets.includes(k)).map(([k,t,n,u,,shade])=>
 row('metric:'+k,glyph(k,shade,25),t,'',S.empty?'—':n+u)).join('')+
 row('pop:guests',I('wsl'),'WSL')+row('pop:clock',I('calendar'),L('Calendar','Календарь'))+row('page:settings',I('settings'),customLabel())
}
