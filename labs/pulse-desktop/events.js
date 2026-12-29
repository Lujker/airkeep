let pointing=null,dragged=null,dragNode=null,lastDrag=0
function keepFocus(fn){
 const n=document.activeElement,k=n?.dataset.act,id=n?.id
 const typed=n instanceof HTMLInputElement
 const start=typed?n.selectionStart:0,end=typed?n.selectionEnd:0
 const area=n?.closest('#floater,#lab,#desktop,#window')?.id,tag=focusTicket
 fn()
 if(n?.isConnected||focusTicket!==tag)return
 const target=id?el(id):k&&area?Array.from(el(area).querySelectorAll('button')).find(x=>x.dataset.act===k):null
 if(!target||target.disabled||target.hidden)return
 target.focus({preventScroll:true})
 if(typed&&start!=null&&target.setSelectionRange)target.setSelectionRange(start,end)
}
function dispatchFrom(act,b,e){
 keepFocus(()=>dispatch(act,b,e))
}
document.addEventListener('pointerdown',e=>{
 const target=e.target
 if(target.closest('#floater')){S.hover=false;clearTimeout(leaveId);return}
 const bar=target.closest('#desktop')
 if(S.panel&&!bar&&!target.closest('#lab,#title,#nav'))dismiss()
 const node=target.closest('[data-node]')
 if(node&&e.button===0){
  const area=node.parentElement.getBoundingClientRect(),data=activeGraph().nodes.find(x=>x[0]===node.dataset.node)
  dragNode={pointer:e.pointerId,x:e.clientX,y:e.clientY,node,area,data,px:data[4],py:data[5],moving:false}
  node.setPointerCapture(e.pointerId)
 }
})
document.addEventListener('pointermove',e=>{
 const d=dragNode
 if(!d||d.pointer!==e.pointerId)return
 if(Math.hypot(e.clientX-d.x,e.clientY-d.y)>4)d.moving=true
 if(!d.moving)return
 d.data[4]=clamp(d.px+(e.clientX-d.x)*100/d.area.width,1,77)
 d.data[5]=clamp(d.py+(e.clientY-d.y)*100/d.area.height,1,80)
 d.node.style.left=d.data[4]+'%';d.node.style.top=d.data[5]+'%'
 if(!d.raf)d.raf=requestAnimationFrame(()=>{
  d.raf=0
  if(dragNode!==d||!d.node.isConnected)return
  const g=activeGraph()
  d.node.parentElement.querySelector('svg').innerHTML=g.edges.map((e,i)=>graphEdge(g,e,i)).join('')
 })
})
function finishNode(cancel=false){
 const d=dragNode
 if(!d)return
 dragNode=null
 if(d.moving){
  if(cancel){d.data[4]=d.px;d.data[5]=d.py}
  else{chooseOne(d.data[0]);S.graphDirty=true}
  lastDrag=performance.now();drawWindow()
 }
}
document.addEventListener('pointerup',()=>finishNode())
document.addEventListener('pointercancel',()=>finishNode(true))
document.addEventListener('click',e=>{
 if(lastDrag&&performance.now()-lastDrag<80)return
 const edge=e.target.closest('[data-edge]')
 if(edge){S.edge=+edge.dataset.edge;drawWindow();focusSoon(el('whenEdge'));return}
 const b=e.target.closest('[data-act]')
 if(b&&!b.disabled){hush();dispatchFrom(moduleAction(b,'left')||b.dataset.act,b,e)}
})
function menuFor(target,x,y){
 const b=target?.closest('[data-act]')
 if(!b||b.disabled)return false
 const custom=moduleAction(b,'right')
 if(custom){dispatchFrom(custom,b);return true}
 const act=b.closest('#middle')?'event:'+(itemById(S.floating)||currentEvent())?.id:b.dataset.act
 if(!/^(app|launch|proc|win|guest|service|auto|showEvent|focusEvent|event):/.test(act)&&!b.closest('#dock'))return false
 S.menuFor=act
 const instance=/^(proc|win):/.test(act)?S.windows.find(x=>x.id===act.split(':')[1]):null
 S.menuTarget=instance?{identity:WindowIndex.identity(instance),id:instance.id}:null
 const r=b.getBoundingClientRect()
 S.context={x:x??r.left,y:y??r.bottom}
 popup('context',b)
 return true
}
document.addEventListener('contextmenu',e=>{if(menuFor(e.target,e.clientX||null,e.clientY||null))e.preventDefault()})
document.addEventListener('change',e=>{if(e.target.id==='profileLayout')changeProfileLayout(e.target.value)
 if(e.target.dataset.select)configureBinding(e.target);if(e.target.dataset.hour)adjustHour(e.target.dataset.hour,e.target.value)
 if(['whenEdge','delayEdge'].includes(e.target.id)){
  const edge=activeGraph().edges[S.edge]
  if(!edge)return
  if(e.target.id==='whenEdge')edge[2]=e.target.value
  else edge[3]=clamp(Math.round(Number(e.target.value)||0),0,86400)
  S.graphDirty=true
  if(e.target.id==='delayEdge')e.target.value=String(edge[3])
  const badge=$('.screen-board .pageHead .chip')
  if(badge&&!S.draft)badge.textContent=L('Unsaved','Не сохранено')
 }})
document.addEventListener('input',e=>{
 const t=e.target
 if(t.id==='delayEdge'&&t.value!==''&&Number.isFinite(t.valueAsNumber)){
  const edge=activeGraph().edges[S.edge]
  if(edge){edge[3]=clamp(Math.round(t.valueAsNumber),0,86400);S.graphDirty=true}
 }
 if(t.id==='query'){
  S.query=t.value;S.hit=0;S.allApps=false;el('lookupNotice').hidden=true
  el('hits').innerHTML=results();el('hits').scrollTop=0;positionPopup()
 }
 if(t.dataset.answer){
  const next=itemById(t.dataset.answer)
  if(!activeQuestion(next)||privacy())return
  selectAnswer(next);S.answer=t.value;S.pin=S.answerKey
  for(const n of $$('[data-answer]'))if(n!==t&&n.dataset.answer===S.answerKey)n.value=S.answer
 }
 if(t.id==='prefsQuery'){
  S.prefsSearch=t.value
  el('prefsMatches').innerHTML=preferenceSearch();el('prefsMatches').hidden=!S.prefsSearch
  el('prefsSections').hidden=!!S.prefsSearch
 }
 if(t.id==='svcQuery'){S.svcFilter=t.value;el('serviceTable').scrollTop=0;paintServiceList()}
 if(t.id==='processQuery'){S.filter=t.value;S.procScroll=0;el('processTable').scrollTop=0;drawProcessRows()}
 if(t.id==='consoleDraft')S.term={...S.term,[S.dist]:t.value}
 if(t.id==='installName'){S.nextName=t.value;guestFormState()}
 if(t.id==='confirmName')el('removeGuest').disabled=t.value!==selectedGuest()?.name
 if(t.id==='copyFirst')el('backupHint').textContent=t.checked?L('With backup','С резервной копией'):L('Permanent · no backup','Безвозвратно · без копии')
 if(t.dataset.slide)changeSlide(t)
})
function selectHit(next){
 const hits=S.hits
 if(!hits.length)return
 const prev=el('hit'+S.hit)
 if(prev){prev.classList.remove('sel');prev.querySelector('kbd')?.remove()}
 S.hit=(next+hits.length)%hits.length
 const n=el('hit'+S.hit)
 if(!n)return
 n.classList.add('sel')
 const hint=document.createElement('kbd')
 hint.textContent='Enter';n.append(hint)
 n.scrollIntoView({block:'nearest',behavior:'instant'})
}
document.addEventListener('keydown',e=>{
 const k=e.key,id=e.target.id,typing=e.target.matches('input,textarea,select,[contenteditable]')
 if(e.isComposing)return
 if(k==='Escape'){
  if(dragNode)finishNode(true)
  else if(dragged){dragged=null;clearHover()}
  else if(S.panel)dismiss(true)
  else if(S.workDraft)dispatchFrom('revertLayout')
  else if(S.attaching){S.attaching=null;drawWindow()}
  else if(S.deleting)dispatchFrom('deleteCancel')
  else if(!el('other').hidden)dispatch('desktop')
  else dispatchFrom('origin')
  }else if(k==='F4'&&!e.altKey&&!e.ctrlKey&&!typing)nextSnapshot()
 else if(k==='F2')incoming('service')
 else if(k==='F3')incoming('build')
 else if(k==='F1')popup('help',$('.badge'))
 else if(e.ctrlKey&&e.code==='KeyK')popup('launch',$('.startBtn')||$('.find'))
 else if(e.altKey&&e.code==='KeyN')page('feed')
 else if(e.altKey&&k==='ArrowLeft')previousPage()
 else if(e.altKey&&/^[1-9]$/.test(k))page(ids[Number(k)-1])
 else if(k==='F10'&&e.shiftKey){if(!menuFor(e.target))return}
 else if(id==='query'&&['ArrowDown','ArrowUp','Enter'].includes(k)){
   if(k==='Enter'){
    visitHit(S.hit)
   }else if(S.hits.length)selectHit(S.hit+(k==='ArrowDown'?1:-1))
   else $('#hits button')?.focus()
 }else if(e.target.dataset.answer&&k==='Enter')dispatch('send:custom',e.target)
 else if(k==='Tab'&&S.panel&&!S.hover&&e.target.closest('#floater')){
  const focusables=$$('#floater :is(button,input,select,textarea):not(:disabled)').filter(n=>n.getClientRects().length)
  if(!focusables.length)return
  if(e.target===el('floater'))(e.shiftKey?focusables.at(-1):focusables[0]).focus()
  else if(e.target===focusables.at(-1)&&!e.shiftKey)focusables[0].focus()
  else if(e.target===focusables[0]&&e.shiftKey)focusables.at(-1).focus()
  else return
 }else if(typing)return
 else if(S.screen==='board'&&!S.panel&&!S.min&&(e.target===document.body||e.target.closest('.boardWrap'))&&['Delete','Backspace'].includes(k))graphAction('eraseNode')
 else if(S.screen==='board'&&!S.panel&&!S.min&&e.ctrlKey&&e.code==='KeyG')graphAction('wrapGraph')
 else if(e.target.dataset.edge&&['Enter',' '].includes(k)){S.edge=+e.target.dataset.edge;drawWindow();focusSoon(el('whenEdge'))}
 else if(e.target.closest('#serviceTable')&&['ArrowUp','ArrowDown'].includes(k)){
  const rows=serviceList(),at=rows.findIndex(x=>x.k===e.target.dataset.act)
  const target=clamp(at+(k==='ArrowDown'?1:-1),0,rows.length-1)
  if(rows[target]){
   const box=el('serviceTable')
   if(target*40<box.scrollTop)box.scrollTop=target*40
   else if((target+1)*40>box.scrollTop+box.clientHeight)box.scrollTop=(target+1)*40-box.clientHeight
   paintServiceList()
   focusSoon($$('#serviceTable [data-act]').find(n=>n.dataset.act===rows[target].k))
  }
 }else if(e.target.closest('#processTable')&&['ArrowUp','ArrowDown'].includes(k)){
  const rows=filterRows(),p=rows.findIndex(x=>x.id===S.selected),next=clamp(p+(k==='ArrowDown'?1:-1),0,rows.length-1)
  if(rows[next]){
   const table=el('processTable')
   if(next*35<table.scrollTop)table.scrollTop=next*35
   else if((next+1)*35>table.scrollTop+table.clientHeight)table.scrollTop=(next+1)*35-table.clientHeight
   S.procScroll=table.scrollTop;procPress(rows[next].id,e)
  }
 }else if(e.target.closest('#middle')&&!e.ctrlKey&&!e.metaKey&&!e.altKey&&['ArrowUp','ArrowDown','PageUp','PageDown'].includes(k)){
  if(!browseFocus(k.endsWith('Down')?1:-1))return
 }else if(e.target.closest('#dock')&&['ArrowLeft','ArrowRight'].includes(k)){
  const n=e.target.closest('button'),list=$$('#dock button:not(:disabled)').filter(b=>b.getClientRects().length),dir=k==='ArrowLeft'?-1:1
  if(e.ctrlKey&&n?.dataset.app)dispatchFrom('moveApp:'+n.dataset.app+':'+dir,n,e)
  else list[(list.indexOf(n)+dir+list.length)%list.length]?.focus()
 }else if(k==='Enter'&&S.screen==='resources'&&!e.target.closest('button')&&S.selected)goProcess(S.selected)
 else return
 e.preventDefault()
})
document.addEventListener('scroll',e=>{
 hush()
 if(e.target.id==='serviceTable'&&e.target.isConnected){
  S.tableOffsets={...S.tableOffsets,[S.screen]:e.target.scrollTop}
  paintServiceList()
 }
 if(e.target.id==='processTable'&&e.target.isConnected){
  S.procScroll=e.target.scrollTop
  const act=document.activeElement?.dataset.act
  drawProcessRows()
  if(act?.startsWith('proc:'))focusSoon($$('#processTable button').find(b=>b.dataset.act===act)||el('processTable'))
 }
},true)
let wheelDistance=0,wheelLast=0,wheelTurn=-Infinity
el('desktop').addEventListener('wheel',e=>{
 if(e.ctrlKey||e.altKey||e.metaKey||!e.target.closest('#middle')||!e.deltaY||Math.abs(e.deltaX)>Math.abs(e.deltaY))return
 if(privacy()||S.panel&&(!S.hover||S.panel!=='visits')||document.activeElement?.dataset.answer)return
 if(e.cancelable)e.preventDefault()
 // Pixel deltas on a trackpad can arrive in a burst for a single notch.
 if(e.timeStamp-wheelLast>180||wheelDistance*e.deltaY<0)wheelDistance=0
 wheelLast=e.timeStamp
 if(e.timeStamp-wheelTurn<105)return
 wheelDistance+=e.deltaMode===0?e.deltaY:Math.sign(e.deltaY)*48
 if(Math.abs(wheelDistance)<36)return
 if(browseFocus(Math.sign(wheelDistance)))wheelTurn=e.timeStamp
 wheelDistance=0
},{passive:false})
el('desktop').addEventListener('focusout',e=>{
 if(!S.panel&&e.target.isConnected&&e.target.closest('#middle')&&!e.target.matches(':hover'))releaseFocus()
})
function tooltip(b){
 if(!b?.isConnected||!b.dataset.tip||b.closest('#middle')||S.panel&&b.closest('#desktop'))return
 const tip=el('tip'),r=b.getBoundingClientRect()
 tip.textContent=b.dataset.tip;tip.hidden=false
 tip.style.left=clamp(r.left+r.width/2-tip.offsetWidth/2,6,innerWidth-tip.offsetWidth-6)+'px'
 tip.style.top=(r.top>=tip.offsetHeight+12?r.top-tip.offsetHeight-7:r.bottom+7)+'px'
}
document.addEventListener('pointerover',e=>{
 if(e.pointerType==='touch'||dragged||dragNode)return
 const b=e.target.closest('button')
 if(e.target.closest('#floater'))clearTimeout(leaveId)
 if(!b||b===pointing)return
 pointing=b;hush();clearTimeout(hoverId)
 if(b.dataset.tip)tipId=setTimeout(()=>tooltip(b),520)
 if(S.panel&&!S.hover||b.closest('#floater')||document.activeElement?.dataset.answer)return
 const custom=moduleAction(b,'hover')
 if(custom==='off')return
 if(custom){
  clearTimeout(leaveId)
  hoverId=setTimeout(()=>{if(b.isConnected&&pointing===b&&(!S.panel||S.hover))popup(custom.slice(4),b,true)},300)
  return
 }
 if(b.closest('#middle')||b.dataset.app&&activeWindows().some(x=>x.app===b.dataset.app)){
  clearTimeout(leaveId)
  if(b.closest('#middle')&&!S.floating)S.floating=currentEvent()?.id
  hoverId=setTimeout(()=>{
   if(!b.isConnected||pointing!==b||S.panel&&!S.hover)return
   if(b.dataset.app){S.group=b.dataset.app;popup('windows',b,true)}
   else popup('visits',b,true)
  },300)
 }
})
document.addEventListener('pointerout',e=>{
 const b=e.target.closest('button')
 if(b&&b.contains(e.relatedTarget))return
 if(pointing===b){pointing=null;clearTimeout(hoverId);hush()}
 if(b?.closest('#middle')){
  wheelDistance=0;wheelTurn=-Infinity
  if(!S.panel&&document.activeElement!==b)releaseFocus()
 }
 if(S.hover&&!e.relatedTarget?.closest?.('#floater,#middle,.app,[data-component]')){
  clearTimeout(leaveId)
  leaveId=setTimeout(()=>{if(S.hover)dismiss()},240)
 }
})
function orderData(b){
 const value=b?.closest('[data-order]')?.dataset.order||b?.closest('[data-drop]')?.dataset.drop
 if(value)return value.split(':')
 const k=b?.closest('[data-app]')?.dataset.app
 if(k&&S.apps.includes(k))return ['app',k]
}
document.addEventListener('dragstart',e=>{
 dragged=orderData(e.target);clearHover()
 if(!dragged)return e.preventDefault()
 e.dataTransfer.effectAllowed='move'
 e.dataTransfer.setData('text/plain','Airkeep')
})
document.addEventListener('dragover',e=>{if(dragged&&orderData(e.target)?.[0]===dragged[0])e.preventDefault()})
document.addEventListener('drop',e=>{
 const target=orderData(e.target)
 if(!dragged||!target||target[0]!==dragged[0])return
 e.preventDefault()
 const [kind,key]=dragged,to=target[1]
 if(kind==='app')S.apps=moved(S.apps,S.apps.indexOf(key),S.apps.indexOf(to))
 else if(kind==='home')S.order=moved(S.order||homePieces,+key,+to)
 else if(kind==='panel')modMove(key,0,to)
 dragged=null
 keepFocus(()=>drawUI())
})
document.addEventListener('dragend',()=>{dragged=null})
let resizeFrame=0
function reflowScene(){
 resizeFrame=0
 dragged=null;pointing=null;finishNode(true);clearHover()
 const focus=document.activeElement,inBar=focus?.closest('#desktop')
 keepFocus(()=>{
  drawDock();positionPopup()
  if(el('processTable'))drawProcessRows()
  if(el('serviceTable'))paintServiceList()
 })
 if(inBar&&!document.activeElement?.closest('#desktop'))($('#dock .startBtn')||$('.native button'))?.focus({preventScroll:true})
 if(S.panel&&el('floater').contains(document.activeElement))document.activeElement.scrollIntoView({block:'nearest',behavior:'instant'})
}
window.addEventListener('resize',()=>{if(!resizeFrame)resizeFrame=requestAnimationFrame(reflowScene)})
window.addEventListener('blur',()=>{dragged=null;finishNode(true);clearHover();if(S.hover)dismiss()})
matchMedia('(prefers-color-scheme:dark)').addEventListener('change',()=>{if(cfg().theme==='auto')applyTheme()})
drawUI()
