// The lab only models an optional, separate companion alongside Windows.
// This state machine cannot hide Explorer, register shortcuts or launch anything.
const PanelSession=(()=>{
 const faults=['hang','crash','lost','update','interrupted','loginFailed','shellLost']
 const reasons=new Set([...faults,'manual','disabled','recovered','session','started','enabled'])
 function fresh(){
  return {version:1,enabled:false,hold:false,phase:'off',generation:0,explorer:true,monitor:true,last:'',history:[]}
 }
 function log(s,code){
  if(!reasons.has(code))return s
  s.history=[...s.history.slice(-15),code]
  s.last=code
  return s
 }
 function finish(s,reason){
  s.generation++;s.phase='off';s.hold=true
  if(reason==='disabled')s.enabled=false
  if(reason==='shellLost')s.explorer=false
  return log(s,reason)
 }
 function transition(s,action,ticket=s.generation){
  if(!s||s.version!==1)return fresh()
  const next={...s}
  if(action==='ack'){
   if(ticket===s.generation&&s.phase==='opening'&&s.explorer&&!s.hold){
    next.phase='ready'
    return log(next,'started')
   }
   return s
  }
  if(action==='shellBack'){
   next.explorer=true
   return s.explorer?s:log(next,'recovered')
  }
  if(action==='manual'||action==='disabled')return finish(next,action)
  if(action==='enable'){
   next.enabled=true
   return log(next,'enabled')
  }
  if(action==='show'||action==='signIn'){
   if(s.phase!=='off'||!s.explorer)return s
   if(action==='signIn'&&(!s.enabled||s.hold))return s
   next.hold=false;next.phase='opening';next.generation++
   return log(next,'session')
  }
  if(ticket!==s.generation||!faults.includes(action))return s
  if(action!=='shellLost'&&s.phase==='off')return s
  return finish(next,action)
 }
 // No executable, account, page, activity or notification details in a checkpoint.
 function save(s){
  return {version:1,enabled:!!s.enabled,hold:!!s.hold,pending:s.phase!=='off',
    generation:s.generation,history:s.history.filter(v=>reasons.has(v)).slice(-16)}
 }
 function recover(json){
  let j
  try{j=JSON.parse(json)}catch{return fresh()}
  if(j?.version!==1||!['enabled','hold','pending'].every(k=>typeof j[k]==='boolean')||
   !Number.isSafeInteger(j.generation)||j.generation<0||j.generation>1000000000||!Array.isArray(j.history))return fresh()
  const s={...fresh(),enabled:j.enabled,hold:j.hold,generation:j.generation,
    history:j.history.filter(v=>reasons.has(v)).slice(-16)}
  return j.pending?finish(s,'interrupted'):s
 }
 return Object.freeze({fresh,transition,save,recover,faults:Object.freeze(faults)})
})()
if(typeof module!=='undefined'&&module.exports)module.exports=PanelSession
