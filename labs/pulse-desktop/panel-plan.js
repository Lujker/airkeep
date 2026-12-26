// Panel preferences are separate from device values and automation graphs.
// Persist only presentation fields. Whitelist both module names and gestures.
const PanelPlan=(()=>{
 const basic=['start','apps','wsl','center','metrics','tray','clock']
 const mandatory=['start','center','tray']
 const metrics=['cpu','ram','disk','net','gpu']
 const custom=['center','metrics','wsl','clock','tray']
 const targets=['default','activity','settings','resources','wsl','quick','calendar','tray']
 const areas=['left','right','hover']
 const menu={layout:['Islands','Classic','Minimal'],panelTheme:['match','dark','light'],density:['small','normal','large'],tint:['cyan','violet','mint']}
 const limits={radius:[6,25],blur:[0,48],opacity:[65,100],gap:[4,14]}
 const switches=['localWindows','top','wrap','autoHide','separators','zoom','crowd']
 const clean=(list,valid)=>Array.from(new Set((Array.isArray(list)?list:[]).filter(k=>valid.includes(k))))
 function shape(input={}){
  const c={layout:'Islands',modules:basic.slice(),widgets:['cpu','ram','net'],bindings:{},radius:22,gap:8,blur:32,opacity:92,localWindows:false,autoHide:false,top:false,wrap:false,
   zoom:true,separators:false,crowd:false,panelTheme:'match',density:'normal',tint:'cyan'}
  if(input==null||typeof input!=='object')return c
  for(const [k,allowed] of Object.entries(menu))if(allowed.includes(input[k]))c[k]=input[k]
  for(const [k,[lo,hi]] of Object.entries(limits))if(Number.isInteger(input[k]))c[k]=Math.max(lo,Math.min(hi,input[k]))
  for(const k of switches)if(typeof input[k]==='boolean')c[k]=input[k]
  if(Array.isArray(input.modules)){
   const list=clean(input.modules,basic)
   if(mandatory.every(k=>list.includes(k)))c.modules=sequence(list)
  }
  if(Array.isArray(input.widgets))c.widgets=clean(input.widgets,metrics)
  for(const k of custom){
   const b=input.bindings?.[k]
   if(!b)continue
   const x={}
   for(const kind of areas){
    if((kind==='hover'?['default','activity','off','guests','quick']:targets).includes(b[kind])&&b[kind]!=='default')x[kind]=b[kind]
   }
   if(Object.keys(x).length)c.bindings[k]=x
  }
  return c
 }
 function sequence(group){
  const k=clean(group,basic)
  return k.filter(x=>['start','apps','wsl'].includes(x)).concat(['center'],k.filter(x=>['metrics','tray'].includes(x)),k.includes('clock')?['clock']:[])
 }
 function resetGroup(c,area){
  const data=shape(c),fresh=shape()
  if(area==='appearance'){
   for(const key of ['density','tint','radius','gap','opacity','blur','panelTheme'])data[key]=fresh[key]
  }
  if(area==='modules')data.modules=fresh.modules
  if(area==='metrics')data.widgets=fresh.widgets
  if(area==='bindings')data.bindings={}
  return data
 }
 function load(source){
  const out={}
  for(const k of ['primary','secondary']){
   if(source?.version===1&&source?.displays?.[k])out[k]=shape(source.displays[k])
  }
  return {version:1,displays:out}
 }
 function apply(source,id,cfg){
  const j=load(source)
  if(['primary','secondary'].includes(id))j.displays[id]=shape(cfg)
  return j
 }
 // No mutation or remapping of old widget, language or automation settings.
 function upgrade(old){
  if(!old||typeof old!=='object'||Array.isArray(old))return {desktop:load()}
  return {...old,desktop:load(old.desktop)}
 }
 return Object.freeze({shape,sequence,load,apply,upgrade,resetGroup,metrics,custom,mandatory,targets})
})()
if(typeof module!=='undefined'&&module.exports)module.exports=PanelPlan
