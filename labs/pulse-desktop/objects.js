// Pure model for a read-only window census. No OS, page or storage dependency.
// Opaque identifiers are scoped to a session. Creation time stays a decimal string
// (FILETIME can exceed JavaScript's integer precision). Never match titles to PIDs.
const WindowIndex=(()=>{
 const key=/^[\da-zA-Z_.-]{1,92}$/
 const appKey=k=>typeof k==='string'&&key.test(k)&&!Object.hasOwn(Object.prototype,k)&&k!=='prototype'
 const processKey=w=>{
  const tick=w?.born
  const acceptable=typeof tick==='string'?/^[1-9]\d{0,19}$/.test(tick):Number.isSafeInteger(tick)&&tick>0
  return acceptable&&Number.isInteger(w.pid)&&w.pid>0&&w.pid<4294967296?w.pid+'@'+tick:''
 }
 function identity(w){
  if(!w||!appKey(w.id)||!processKey(w))return ''
  return w.id+'#'+processKey(w)+'#'+(String(w.serial||0))
 }
 function windowsIndex(records,desktop=null){
  const byWindow=new Map(),groups=new Map(),processes=new Map(),dupes=new Set()
  for(const w of records){
   if(!w||!appKey(w.id)||!appKey(w.app)||w.closed||w.cloaked||desktop!==null&&w.desktop!==desktop)continue
   if(byWindow.has(w.id))dupes.add(w.id)
   byWindow.set(w.id,w)
  }
  for(const id of dupes)byWindow.delete(id)
  for(const w of byWindow.values()){
   if(!groups.has(w.app))groups.set(w.app,[])
   groups.get(w.app).push(w)
   const k=processKey(w)||'unknown#'+w.id
   if(!processes.has(k))processes.set(k,{first:w,windows:[]})
   processes.get(k).windows.push(w)
  }
  return {byWindow,groups,processes}
 }
 function capability(w,action){
  if(!w||w.closed)return 'gone'
  if(action==='info')return ''
  if(!identity(w))return 'unknown'
  if(action==='thumbnail'&&(w.private||w.preview===false||w.minimized))return 'preview'
  if(w.blocked&&action!=='info'&&action!=='focus')return 'restricted'
  if(w.packaged&&['priority','terminate'].includes(action))return 'broker'
  if(w.self&&['terminate','priority','move'].includes(action))return 'self'
  if(!['focus','close','pin','top','move','priority','terminate','thumbnail'].includes(action))return 'unknown'
  return ''
 }
 function intent(w,action){
  const reason=capability(w,action)
  return reason?{reason}:Object.freeze({action,id:w.id,app:w.app,identity:identity(w)})
 }
 function check(records,ticket){
  if(!ticket||ticket.reason)return {reason:ticket?.reason||'unknown'}
  const w=windowsIndex(records).byWindow.get(ticket.id)
  if(!w||w.app!==ticket.app||!ticket.identity||identity(w)!==ticket.identity)return {reason:'gone'}
  const reason=capability(w,ticket.action)
  return reason?{reason}:{window:w}
 }
 function pins(list,known){
  if(!Array.isArray(list))return []
  const keys=new Set(known)
  return Array.from(new Set(list.filter(k=>appKey(k)&&keys.has(k)))).slice(0,128)
 }
 function save(list,known){
  return JSON.stringify({schema:1,pins:pins(list,known)})
 }
 function read(value,known,fallback=[]){
  if(typeof value==='string'&&value.length<=16384){
   try{
    const j=JSON.parse(value)
    if(j?.schema===1&&Array.isArray(j.pins))return pins(j.pins,known)
   }catch{}
  }
  return pins(fallback,known)
 }
 return Object.freeze({processKey,identity,windowsIndex,capability,intent,check,save,read})
})()
if(typeof module!=='undefined'&&module.exports)module.exports=WindowIndex
