// An independent draft. No commands or settings are applied by the demo.
function activeGraph(){
 if(!S.graph){
  S.graph=DraftGraph.sample()
  S.savedGraph=structuredClone(S.graph)
 }
 S.path??=[]
 const found=DraftGraph.path(S.graph,S.path)
 if(found)return found
 S.path=[]
 return S.graph
}
const flowWord=()=>L('Workflow','Сценарий')
const nodeName=n=>({services:pageName('services'),startup:pageName('startup'),work:S.draft?L('Trial','Проба'):L('Build','Сборка'),notice:L('Message','Сообщение'),network:L('Network','Сеть')})[n[0]]||n[2]
const boardChoice=()=>S.selectedNodes?.length?S.selectedNodes:S.node?[S.node]:[]
function clearPick(){
 S.node=null;S.selectedNodes=[];S.edge=null;S.attaching=null;S.fold=null
}
function chooseOne(key){
 S.node=key;S.selectedNodes=key?[key]:[];S.edge=null
}
function beginDraft(){
 if(S.draft&&S.graph){page('board');return}
 S.priorGraph=S.graph?{dirty:S.graphDirty,attaching:S.attaching,graph:S.graph,saved:S.savedGraph,zoom:S.boardZoom,node:S.node,path:S.path,selected:S.selectedNodes,edge:S.edge,fold:S.fold}:null
 S.draft=true;S.graph=DraftGraph.recommendation(scopes()[S.scope??1].title)
 S.path=[];clearPick();chooseOne('work');S.savedGraph=structuredClone(S.graph)
 S.graphDirty=false
 page('board')
}
function graphEdge(g,edge,i){
 const [a,b,,lag]=edge
 const o=g.nodes.find(n=>n[0]===a),t=g.nodes.find(n=>n[0]===b)
 if(!o||!t)return ''
 const forward=o[4]<t[4]
 const x=o[4]+(forward?24:0),y=o[5]+8,u=t[4]+(forward?0:24),v=t[5]+8
 const bend=forward?Math.max(4,(u-x)*.55):-Math.max(4,(x-u)*.55)
 const d='M'+x+' '+y+' C'+(x+bend)+' '+y+' '+(u-bend)+' '+v+' '+u+' '+v
 const title=nodeName(o)+' → '+nodeName(t)+(lag?' · '+lag+' s':'')
 return '<g><path class="wire '+(S.edge===i?'focus':'')+'" d="'+d+'" vector-effect="non-scaling-stroke" />'+
  '<path class="wireHit" tabindex="0" role="button" aria-label="'+esc(title)+'" data-edge="'+i+'" d="'+d+'" vector-effect="non-scaling-stroke"/></g>'
}
const conditions=()=>[L('Success','Успех'),L('Failure','Ошибка'),L('Always','Всегда')]
function drawGraphNode(n,g,sel){
 const [k,i,,c,x,y]=n,children=g.children[k]
 const count=g.edges.filter(e=>e[1]===k).length
 const subtitle=count>1?(g.modes[k]||'AND'):children?L('Group','Группа')+' · '+children.nodes.length:
   k==='windows'?L('Sign-in','Вход'):L('On success','При успехе')
 const more=S.fold===k&&children?'<div class="subGraph">'+children.nodes.slice(0,4).map(n=>'<span>'+I(n[1],13)+'</span>').join(I('right',13))+'</div>':''
 return cmd('node:'+k,'<div class="h">'+glyph(i,c,25)+label(nodeName(n),subtitle)+'</div>'+more+'<i class="socket"></i>',
   'node '+c+' '+(sel.includes(k)?'focus':'')+(S.attaching===k?' attaching':''),nodeName(n),
   'aria-pressed="'+sel.includes(k)+'" data-node="'+k+'" style="left:'+x+'%;top:'+y+'%"')
}
function boardDetail(g,cur,sel){
 const edge=g.edges[S.edge]
 if(edge){
  const [a,b,k='success',delay=0]=edge
  const get=id=>g.nodes.find(n=>n[0]===id)
  return titleBar(L('Connection','Связь'),ib('clearPick','close',closeLabel()))+
   '<h3>'+esc(nodeName(get(a)))+' → '+esc(nodeName(get(b)))+'</h3>'+
   '<label class="v fieldLabel">'+L('Condition','Условие')+'<select id="whenEdge">'+['success','failure','always'].map((key,i)=>'<option value="'+key+'"'+(key===k?' selected':'')+'>'+conditions()[i]+'</option>').join('')+'</select></label>'+
   '<label class="v fieldLabel">'+L('Delay in seconds','Задержка в секундах')+'<input type="number" id="delayEdge" min="0" max="86400" value="'+delay+'"></label>'+
   btn('eraseNode',L('Remove link','Убрать связь'),'close','danger')
 }
 if(sel.length>1)return titleBar(L('Selected','Выделено')+' · '+sel.length)+
   btn('wrapGraph',L('Group','Сгруппировать'),'stack')+btn('eraseNode',L('Delete selected','Удалить выбранное'),'close','danger')+
   note(L('Ctrl+click to select, Ctrl+G to group. The Windows root is fixed.','Ctrl+ЛКМ для выбора, Ctrl+G для группы. Windows закреплена.'))
 if(!cur)return titleBar(L('Properties','Свойства'))+note(L('Choose a node or link.','Выберите карточку или связь.'))
 const k=cur[0],sub=g.children[k]
 return titleBar(L('Properties','Свойства'))+'<h2>'+esc(nodeName(cur))+'</h2>'+
   '<small>'+L('Incoming connections','Входящие связи')+'</small>'+split('and',['AND','OR'],g.modes[k]==='OR'?1:0)+
   (sub?'<div class="actions">'+btn('fold:'+k,S.fold===k?L('Collapse','Свернуть'):L('Expand','Раскрыть'),'stack')+
    btn('enterGroup:'+k,L('Edit','Изменить'),'right')+'</div>'+(k.startsWith('grp')?btn('unpack:'+k,L('Ungroup','Разгруппировать'),'stack','link'):''):'')+
   btn('attach:'+k,S.attaching?L('Select a target','Выберите цель'):L('Connect','Соединить'),'right',S.attaching?'on':'')+
   (k==='windows'?'<div class="actions">'+btn('page:services',pageName('services'),'services','link')+btn('page:startup',pageName('startup'),'startup','link')+'</div>':
    k==='services'||k==='startup'?btn('page:'+k,pageName(k),k,'link'):
    DraftGraph.fixed(k)?'':btn('eraseNode',L('Delete','Удалить'),'close','danger link'))
}
function graphTrail(){
 let g=S.graph
 return S.path.map(id=>{
  const n=g.nodes.find(t=>t[0]===id)
  g=g.children[id]
  return n?nodeName(n):flowWord()
 }).join(' / ')
}
function boardPage(){
 const g=activeGraph()
 if(!S.selectedNodes&&!g.nodes.some(n=>n[0]===S.node)&&S.edge==null&&g.nodes.length)chooseOne(g.nodes[0][0])
 const cur=g.nodes.find(n=>n[0]===S.node),sel=boardChoice()
 const nodes=g.nodes.map(n=>drawGraphNode(n,g,sel)).join('')
 const groups=S.path.length?btn('parentGroup',backLabel(),'left'):''
 const trail=groups||S.draft&&S.priorGraph?'<div class="h">'+groups+
  (S.draft&&S.priorGraph?btn('previousGraph',L('Previous workflow','Прежний сценарий'),'back','link'):'')+
  '<span class="cut">'+flowWord()+' '+(S.path.length?' / '+esc(graphTrail()):'')+'</span></div>':''
 return head(pageName('board'),pill(S.draft?L('Draft · disabled','Черновик · выкл.'):S.graphDirty?L('Unsaved','Не сохранено'):L('Sample graph','Пример графа'),'violet')+
   ib('zoom:-1','min',L('Zoom out','Уменьшить'))+'<small>'+S.boardZoom+'%</small>'+ib('zoom:1','plus',L('Zoom in','Увеличить'))+
   btn('revertGraph',L('Revert','Откатить'),'back')+btn('applyGraph',L('Apply to demo','Применить в макете'),'ok','primary'))+
 trail+'<div class="boardWrap"><div class="canvas"><div class="boardSheet" style="width:'+S.boardZoom+'%;height:'+S.boardZoom+'%"><svg viewBox="0 0 100 100" preserveAspectRatio="none">'+
 g.edges.map((e,i)=>graphEdge(g,e,i)).join('')+'</svg>'+nodes+'</div></div>'+
 '<div class="card v">'+boardDetail(g,cur,sel)+'<hr>'+titleBar(L('Library','Библиотека'))+
 '<div class="actions">'+[['ram',L('Memory','Память')],['bell',L('Notify','Уведомить')],['clock',L('Wait','Ждать')],['services',pageName('services')],['stack',L('Group','Группа')]].map(([i,t])=>btn('addNode:'+i,t,i)).join('')+'</div>'+
 (S.draft?'<small>'+L('From diagnostics. No commands will run.','Из диагностики. Ничего не запускается.')+'</small>':'')+'</div></div>'
}
function graphAction(k,v,source,ev){
 const g=activeGraph()
 if(k==='node'){
  if(S.attaching){
   if(!DraftGraph.connect(g,S.attaching,v))announce(L('Cannot create a cycle or duplicate','Связь повторяется или создаёт цикл'))
   else S.graphDirty=true
   S.attaching=null;chooseOne(v)
  }else if(ev?.ctrlKey||ev?.metaKey){
   const arr=boardChoice()
   S.selectedNodes=arr.includes(v)?arr.filter(x=>x!==v):[...arr,v]
   S.node=S.selectedNodes.at(-1);S.edge=null
  }else chooseOne(v)
 }else if(k==='and'&&S.node){g.modes[S.node]=+v?'OR':'AND';S.graphDirty=true}
 else if(k==='fold')S.fold=S.fold===v?'':v
 else if(k==='enterGroup'&&g.children[v]){S.path.push(v);clearPick()}
 else if(k==='parentGroup'){const parent=S.path.pop();clearPick();chooseOne(parent)}
 else if(k==='attach')S.attaching=S.attaching===v?'':v
 else if(k==='clearPick')clearPick()
 else if(k==='wrapGraph'){
  const id='grp'+(++S.clock)
  if(DraftGraph.wrap(g,boardChoice(),id,L('Group','Группа')+' '+S.clock)){chooseOne(id);S.graphDirty=true}
  else announce(L('Choose adjacent editable nodes. No cycles allowed.','Нужны соседние изменяемые блоки. Циклы запрещены.'))
 }else if(k==='unpack'){
  if(DraftGraph.unpack(g,v)){clearPick();S.graphDirty=true}
  else announce(L('This group is empty or too large.','Группа пуста или слишком велика.'))
 }else if(k==='eraseNode'){
  if(S.edge==null&&!boardChoice().some(id=>!DraftGraph.fixed(id)))return
  if(S.edge!=null)g.edges.splice(S.edge,1)
  else DraftGraph.erase(g,boardChoice())
  clearPick();S.graphDirty=true
 }else if(k==='addNode'){
  if(g.nodes.length>=40||S.path.length>=8){announce(L('Demo graph limit reached','Достигнут предел макета'));return}
  const id='n'+(++S.clock)
  const name={ram:L('Memory','Память'),bell:L('Notify','Уведомить'),clock:L('Wait','Ждать'),services:pageName('services'),stack:L('Group','Группа')}[v]
  const occupied=(x,y)=>g.nodes.some(n=>Math.abs(n[4]-x)<24&&Math.abs(n[5]-y)<20)
  const pos=[8,38,66].flatMap(y=>[3,36,68].map(x=>[x,y])).find(([x,y])=>!occupied(x,y))||[8+S.clock%6*8,50]
  g.nodes.push([id,v,name,'green',...pos])
  if(v==='stack')g.children[id]=DraftGraph.frame()
  chooseOne(id);S.graphDirty=true
 }else if(k==='zoom')S.boardZoom=clamp(S.boardZoom+10*Number(v),80,170)
 else if(k==='applyGraph'){S.savedGraph=structuredClone(S.graph);S.graphDirty=false;announce(L('Saved in this demo','Сохранено в макете'))}
 else if(k==='revertGraph'){S.graph=structuredClone(S.savedGraph||DraftGraph.sample());S.path=[];clearPick();S.graphDirty=false}
 else if(k==='previousGraph'&&S.priorGraph){
  const prev=S.priorGraph
  Object.assign(S,{graphDirty:prev.dirty,attaching:prev.attaching,graph:prev.graph,savedGraph:prev.saved,boardZoom:prev.zoom,node:prev.node,selectedNodes:prev.selected,path:prev.path,edge:prev.edge,fold:prev.fold,priorGraph:null,draft:false})
 }
 drawWindow()
 if(k==='enterGroup'||k==='parentGroup'||k==='revertGraph')$('.canvas')?.scrollTo(0,0)
 if(k==='addNode'||k==='zoom')$('.node.focus')?.scrollIntoView({block:'nearest',inline:'nearest',behavior:'instant'})
}
