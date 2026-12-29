// An inert, hierarchical draft. Grouping keeps boundary endpoints for undo.
// Graph editing has no effects outside this in-memory data structure.
const DraftGraph=(()=>{
 const frame=(nodes=[],edges=[])=>({nodes,edges,modes:{},children:{}})
 function sample(){
  const root=frame([['windows','start','Windows','sky',3,29],['wsl','ubuntu','Ubuntu-24.04','coral',37,12],['work','braces','Build','violet',68,35],['pulse','pulse','Airkeep','sky',30,66]],
    [['windows','wsl'],['windows','pulse'],['wsl','work'],['pulse','work']])
  root.children.windows=frame([['logon','start','Windows','blue',4,24],['services','services','Services','green',38,10],['startup','startup','Startup','sky',67,60]],[['logon','services'],['logon','startup']])
  root.children.wsl=frame([['boot','play','Ubuntu','coral',4,32],['units','services','systemd','green',43,15],['network','net','Network','blue',69,60]],[['boot','units'],['units','network']])
  return root
 }
 function recommendation(title){
  const g=frame([['cause','ram',title,'amber',3,36],['guard','clock','30 s','sky',34,16],['work','sliders','Trial','green',66,20],['notice','bell','Message','violet',47,67]],[['cause','guard'],['guard','work'],['work','notice']])
  g.disabled=true
  return g
 }
 function path(root,keys=[]){
  let active=root
  for(const key of keys){
   if(!Object.hasOwn(active.children,key))return null
   active=active.children[key]
  }
  return active
 }
 function reachable(g,from,to){
  const stack=[from],seen=new Set()
  while(stack.length){
   const cur=stack.pop()
   if(cur===to)return true
   if(seen.has(cur))continue
   seen.add(cur)
   for(const [a,b] of g.edges)if(a===cur)stack.push(b)
  }
  return false
 }
 function connect(g,from,to){
  if(g.edges.length>=160||!g.nodes.some(n=>n[0]===from)||!g.nodes.some(n=>n[0]===to))return false
  if(g.edges.some(([a,b])=>a===from&&b===to)||reachable(g,to,from))return false
  g.edges.push([from,to,'success',0])
  return true
 }
 const fixed=id=>['windows','logon','services','startup'].includes(id)
 function erase(g,list){
  const keys=new Set(list.filter(k=>!fixed(k)))
  g.nodes=g.nodes.filter(n=>!keys.has(n[0]))
  g.edges=g.edges.filter(([a,b])=>!keys.has(a)&&!keys.has(b))
  for(const k of keys){delete g.modes[k];delete g.children[k]}
 }
 function wrap(g,list,id,title){
  if(!/^[a-z][a-z0-9]{0,20}$/.test(id)||g.nodes.some(n=>n[0]===id)||Object.hasOwn(Object.prototype,id))return false
  const keep=new Set(list)
  const nodes=g.nodes.filter(n=>keep.has(n[0]))
  if(nodes.length<2||nodes.some(n=>fixed(n[0])))return false
  const sub=frame(structuredClone(nodes)),edges=[]
  for(const e of g.edges){
   const [a,b,cond='success',delay=0,via]=e
   const left=keep.has(a),right=keep.has(b)
   if(left&&right)sub.edges.push(structuredClone(e))
   else if(!left&&!right)edges.push(structuredClone(e))
   else edges.push([left?id:a,right?id:b,cond,delay,{child:left?a:b,group:id,from:!!left,via:via||null}])
  }
  // Reject a non-contiguous selection if contracting it would produce a cycle.
  if(edges.some(([a,b])=>reachable({edges},b,a)))return false
  for(const [k] of nodes){
   if(g.children[k])sub.children[k]=g.children[k]
   if(g.modes[k])sub.modes[k]=g.modes[k]
  }
  const pos=i=>Math.max(1,Math.min(75,Math.round(nodes.reduce((n,x)=>n+x[i],0)/nodes.length)))
  erase(g,list)
  g.nodes.push([id,'stack',title,'violet',pos(4),pos(5)])
  g.children[id]=sub
  g.edges=edges
  return true
 }
 // Either end of a boundary edge may have been wrapped repeatedly.
 // Unpack in any order, retaining the opposite endpoint and all ancestors.
 function peel(link,id){
  if(!link)return {via:null}
  const nested=peel(link.via,id)
  if(link.group===id)return {via:nested.via,child:link.child}
  return {...nested,via:{...link,via:nested.via}}
 }
 function unpack(g,id){
  const src=g.children[id]
  if(!src||fixed(id)||!src.nodes.length||g.nodes.length+src.nodes.length>41||g.edges.length+src.edges.length>160)return false
  if(src.nodes.some(n=>g.nodes.some(t=>n[0]===t[0])))return false
  const edges=[]
  for(const e of g.edges){
   const [a,b,cond='success',delay=0,via]=e
   if(a!==id&&b!==id){edges.push(e);continue}
   const info=peel(via,id)
   // Loss of an original endpoint must never relink to an unrelated child.
   if(info.child&&!src.nodes.some(n=>n[0]===info.child))continue
   const name=info.child||(a===id?src.nodes.at(-1):src.nodes[0])[0]
   const edge=[a===id?name:a,b===id?name:b,cond,delay]
   if(info.via)edge.push(info.via)
   edges.push(edge)
  }
  erase(g,[id])
  g.nodes.push(...src.nodes);g.edges=edges.concat(src.edges)
  Object.assign(g.modes,src.modes);Object.assign(g.children,src.children)
  return true
 }
 return Object.freeze({frame,sample,recommendation,path,connect,erase,wrap,unpack,fixed})
})()
if(typeof module!=='undefined'&&module.exports)module.exports=DraftGraph
