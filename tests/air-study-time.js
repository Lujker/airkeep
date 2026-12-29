// Optional elapsed-time regression. Run on a steady Windows desktop after build.cmd qa.
// Keep it out of the main suite because suspension changes wall-time measurements.
// Isolated volatile fixtures only. No user windows or active client credentials.
'use strict'
const {start,sessions}=require('./mail-fixture')
const assert=require('node:assert/strict')
const pause=ms=>new Promise(r=>setTimeout(r,ms))
const inspect='airkeep_inspect_interface',create='airkeep_propose_actions'
async function main(){
 const hub=start(true,'',true)
 const {issued,client}=await hub.ask({op:'add',name:'Review',explore:true,propose:true,grants:{}})
 assert.ok(issued&&client)
 const api=start(false,issued,true)
 assert((await api.init()).includes(inspect))
 const share=async(minutes,desktop=false)=>{
    const {batch,items}=await hub.ask({op:'scan',desktop,write:true})
    const t=performance.now()
    const grant=await hub.ask({op:'share',batch,client,minutes,elements:items.slice(1).map(({id},i)=>({id,label:i?'Всего':'Обновить'}))})
    assert.equal(grant.seconds,minutes*60)
    const result=await api.invoke(inspect)
    assert.equal(result.elements.length,2)
    assert.deepEqual(result.elements.map(x=>x.label),['Обновить','Всего'])
    assert.equal((await hub.ask({op:'poll'})).code,'read')
    return {start:t,batch,session:result.session,item:result.elements[1].id}
 }
 // No heartbeat after the initial grant. A stalled shell must not hold permission.
 const stale=await share(5,true)
 await pause(5250)
 assert.equal(await api.invoke(inspect),false)
 assert((await hub.ask({op:'poll'})).error)
 assert(await hub.ask({op:'cancel'}))
 console.log('Timed stall rejected despite 5 minute grant')
 const clock=await share(1)
 let left=60,ok=0,stopped=0
 while(performance.now()-clock.start<63000){
    const res=await api.invoke(inspect)
    const elapsed=performance.now()-clock.start
    if(!res){stopped=elapsed;break}
    assert(res.remainingSeconds<=left&&res.remainingSeconds>=1)
    left=res.remainingSeconds
    assert.equal(res.session,clock.session)
    ok++
    if(elapsed<59300)assert.equal(await hub.ask({op:'poll'}),null)
    await pause(elapsed<58300?850:140)
 }
 assert(stopped>59600&&stopped<63000&&ok>20)
 assert.equal(await api.invoke(create,{session:clock.session,steps:[{element:clock.item,action:'read'}]}),false)
 assert((await hub.ask({op:'poll'})).error)
 console.log('One minute of sharing. Access ended at',Math.round(stopped),'ms after',ok,'checks. A late submission was refused.')
 await hub.ask({op:'cancel'})
 const last=await share(3,true)
 assert.notEqual(last.session,clock.session)
 const steps=Array.from({length:20},(_,i)=>({element:last.item,action:'read',delay:i===0?60:0}))
 const result=await api.invoke(create,{session:last.session,steps})
 assert(result.submitted&&!result.executed&&!result.saved)
 assert.deepEqual((await hub.ask({op:'poll'})).steps,steps)
 await hub.ask({op:'cancel'})
 assert.equal(await api.invoke(inspect),false)
 assert((await hub.ask({op:'take',batch:last.batch})).error)
 console.log('Twenty-step boundary accepted for local review only. Cancellation after receipt denied import.')
}
main().catch(e=>{console.error(e.message.slice(0,83));process.exitCode=1}).finally(async()=>{for(const t of [...sessions].reverse())await t.close()})
