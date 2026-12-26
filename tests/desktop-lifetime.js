// Exercise a disposable worker and independent observer. Never start, attach
// to, modify or stop Explorer or any Pulse service.
const {fork}=require('node:child_process')
const assert=require('node:assert/strict')
const {once}=require('node:events')
const panel=require('../labs/pulse-desktop/session')
const plan=require('../labs/pulse-desktop/panel-plan')
const go=panel.transition
if(process.argv[2]==='--fixture'){
 process.on('message',m=>{
  if(m.kind==='crash')process.exit(51)
  if(m.kind==='hang'){
   // An intentionally late reply from this disposable child.
   const before=performance.now()
   Atomics.wait(new Int32Array(new SharedArrayBuffer(4)),0,0,320)
   process.send({ticket:m.ticket,spent:performance.now()-before})
  }else if(m.kind==='close'){
   process.disconnect()
   process.exit(0)
  }else process.send({ticket:m.ticket,kind:'ack'})
 })
 process.on('disconnect',()=>process.exit(0))
 process.send({kind:'alive'})
}else main().catch(e=>{console.error(e);process.exitCode=1})
async function verifyWorker(issue){
 const worker=fork(__filename,['--fixture'],{windowsHide:true,stdio:['ignore','ignore','pipe','ipc']})
 const msg=()=>once(worker,'message',{signal:AbortSignal.timeout(6000)}).then(([message])=>message)
 const finished=once(worker,'exit')
 const live=await msg()
 assert.equal(live.kind,'alive')
 let state=go(go(panel.fresh(),'enable'),'signIn')
 const token=state.generation
 const send=kind=>worker.send({kind,ticket:token})
 try{
  send('open')
  state=go(state,'ack',(await msg()).ticket)
  assert.equal(state.phase,'ready')
  send(issue)
  if(issue==='crash'){
   assert.deepEqual(await finished,[51,null])
   state=go(state,'crash',token)
  }else{
   const late=msg()
   const first=await Promise.race([late,new Promise(r=>setTimeout(()=>r(null),85))])
   assert.equal(first,null)
   state=go(state,'hang',token)
   const result=await late
   assert.ok(result.spent>=300)
   assert.strictEqual(go(state,'ack',result.ticket),state)
   send('close')
   assert.deepEqual(await finished,[0,null])
  }
  assert.equal(state.monitor,true)
  assert.equal(state.phase,'off')
  assert.equal(state.hold,true)
  assert.strictEqual(go(state,'signIn'),state)
  assert.equal(go(go(state,'show'),'ack',token).phase,'opening')
 }finally{
  if(worker.connected)worker.disconnect()
  await finished
 }
}
async function main(){
 const fresh=panel.fresh()
 assert.strictEqual(go(fresh,'signIn'),fresh)
 const open=go(go(go(fresh,'enable'),'show'),'ack')
 assert.equal(open.phase,'ready')
 const synthetic={v:2,lang:'ru',permissions:{service:true,tasks:false},manualStop:['Test'],queue:['Windows','Guest'],rules:[{disabled:true}],panels:{top:true}}
 const old=JSON.stringify(synthetic)
 const {desktop,...prior}=plan.upgrade(synthetic)
 assert.deepEqual(prior,synthetic)
 for(const issue of ['manual','disabled',...panel.faults]){
  const failed=go(open,issue)
  assert.equal(failed.phase,'off')
  assert.equal(failed.monitor,true)
  const trace=panel.save({...failed,history:failed.history.concat(['text body','secret']),query:'not available',profile:synthetic})
  assert.equal(/secret|body|query|profile/.test(JSON.stringify(trace)),false)
  let restart=panel.recover(JSON.stringify(trace))
  for(let i=0;i<240;i++)restart=go(restart,'signIn')
  assert.equal(restart.phase,'off')
  assert.equal(restart.hold,true)
  assert.ok(restart.history.length<=16)
  assert.equal(go(restart,'ack',open.generation).phase,'off')
  if(issue==='shellLost'){
   assert.equal(go(failed,'show').phase,'off')
   const back=go(failed,'shellBack')
   assert.equal(back.phase,'off')
   assert.equal(go(back,'signIn').phase,'off')
  }
  const recovered=go(go(restart,'show'),'ack')
  assert.equal(recovered.phase,'ready')
  assert.strictEqual(go(recovered,'crash',open.generation),recovered)
  assert.deepEqual(plan.load(desktop),desktop)
  assert.equal(JSON.stringify(synthetic),old)
 }
 for(const s of [go(fresh,'show'),open]){
  const restored=panel.recover(JSON.stringify(panel.save(s)))
  assert.equal(restored.last,'interrupted')
  assert.equal(go(restored,'signIn').phase,'off')
 }
 for(const bad of ['{','null','[]','{"version":1,"enabled":true,"pending":"0"}'])assert.deepEqual(panel.recover(bad),fresh)
 await verifyWorker('crash')
 await verifyWorker('hang')
 console.log('Independent fixture exit, stale response, manual hold, shell loss, interrupted update/login, monitor independence and recovery passed')
}
