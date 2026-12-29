// Real stdio handshakes and process-shared snapshots. Only the screen
// transitions in this suite are synthetic. The native guide tests use windows.
'use strict'
const {strict:assert}=require('node:assert')
const {start,sessions}=require('./mail-fixture')
const inspect='airkeep_inspect_interface',visit='airkeep_visit_section',offer='airkeep_propose_actions'
async function main(){
 const hub=start(true,'',true),ask=hub.ask
 const profile=(name,navigate,propose=true)=>ask({op:'add',name,explore:true,navigate,propose,grants:{}})
 const a=await profile('Studio',true),b=await profile('Manual',false),c=await profile('Inspect',true,false)
 const [team,clone,manual,read]=[a,a,b,c].map(x=>start(false,x.issued,true))
 for(const client of [team,clone,manual,read]){
    const tools=await client.init()
    assert.equal(tools.includes(visit),client!==manual)
    assert.equal(tools.includes(offer),client!==read)
 }
 async function startTour(client,desktop=false,journey=true){
   const {batch,items}=await ask({op:'scan',desktop,write:true,journey:true})
   const result=await ask({op:'share',batch,client:client.client,minutes:3,...(journey?{journey}:{elements:[{id:items[0].id,label:'Input'}]})})
   return {batch,result}
 }
 assert((await startTour(b)).result.error)
 for(const desktop of [false,true]){
    const {batch,result}=await startTour(a,desktop)
    assert.equal(result.code,'ok');assert(result.journey)
    assert.equal(await manual.invoke(inspect),false)
    const page=await team.invoke(inspect)
    const matches=await team.invoke(inspect,{query:'ord'})
    assert.equal(matches.elements.length,1)
    assert.equal(matches.elements[0].role,desktop?'tab':'link')
    assert.equal(await team.invoke(inspect,{query:'https://example.invalid'}),false)
    assert(!JSON.stringify(page).match(/private|internal|local-only|selector|\/orders|#sum/))
    const {session,screen}=page
    const req={session,screen,element:matches.elements[0].id}
    const target=page.elements.find(x=>x.label==='Total')
    const invalid=[{element:target.id},{screen:'old'},{session:'stale'},{url:'https://example.invalid'},{code:'free input'}]
    for(const bad of invalid)assert.equal(await team.invoke(visit,{...req,...bad}),false)
    assert.equal(await team.invoke(offer,{session,steps:[{element:req.element,action:'visit'}]}),false)
    const pair=await Promise.all([team.invoke(visit,req),clone.invoke(visit,req)])
    assert.equal(pair.filter(x=>x.queued).length,1)
    assert((await team.invoke(inspect)).pending)
    assert.equal((await ask({op:'poll'})).op,'visit')
    assert.equal(await team.invoke(visit,req),false)
    assert.equal((await ask({op:'arrive'})).code,'screen')
    const next=await team.invoke(inspect)
    assert.notEqual(next.screen,screen)
    assert.equal(next.trail[0].label,'Orders')
    assert.equal(await team.invoke(visit,req),false)
    assert.equal(await team.invoke(offer,{session,steps:[{element:target.id,action:'read'}]}),false)
    const item={element:next.elements.find(x=>x.role==='number').id,action:'read'}
    assert.equal(await team.invoke(offer,{session,steps:Array(20).fill(item)}),false)
    for(const extras of [{condition:'changed'}, {condition:'on',waitSeconds:3}, {waitSeconds:2}, {condition:'changed',waitSeconds:121},
          {condition:'ready',waitSeconds:0}, {condition:'changed',waitSeconds:3,input:'no'}])
       assert.equal(await team.invoke(offer,{session,steps:[{...item,...extras}]}),false)
    assert((await team.invoke(offer,{session,steps:[{...item,condition:'positive',waitSeconds:12}]})).submitted)
    assert.equal(await team.invoke(inspect),false)
    const draft=await ask({op:'poll'})
    assert.equal(draft.code,'proposal')
    assert.deepEqual(draft.steps.map(x=>x.action),[desktop?'tab':'navigate','read'])
    const kept=await ask({op:'take',batch})
    assert.equal(kept.steps[0].label,'Orders')
    assert.equal(kept.steps[1].waitSeconds,12);assert.equal(kept.steps[1].condition,'positive')
 }
 // Two maximum-length routes with 40 controls per screen. Back-links with
 // a fresh element id, a new label and the original destination stay hidden.
 for(const desktop of [false,true]){
   const t=performance.now(),{batch}=await startTour(a,desktop)
   let page=await team.invoke(inspect)
   const screens=new Set([page.screen])
   for(let i=1;i<=8;i++){
      const section=page.elements.filter(el=>el.actions.includes('visit'))
      assert.equal(section.length,1)
      const req={session:page.session,screen:page.screen,element:section[0].id}
      assert((await team.invoke(visit,req)).queued)
      assert.equal((await ask({op:'poll'})).op,'visit')
      assert.equal((await ask({op:'arrive',many:true})).code,'screen')
      page=await team.invoke(inspect)
      assert(!screens.has(page.screen));screens.add(page.screen)
      assert(page.limited&&page.remainingVisits===8-i&&page.trail.length===i)
      assert(!page.elements.find(el=>el.label==='Repeat'))
      assert.equal(await team.invoke(visit,req),false)
   }
   assert(!page.elements.some(el=>el.actions.includes('visit')))
   const target=page.elements.find(el=>el.label==='Amount')
   const plan=n=>({session:page.session,steps:Array.from({length:n},()=>({element:target.id,action:'read',condition:'ready',waitSeconds:3}))})
   assert.equal(await team.invoke(offer,plan(13)),false)
   assert((await team.invoke(offer,plan(12))).submitted)
   assert.equal((await ask({op:'poll'})).steps.length,20)
   assert.equal((await ask({op:'take',batch})).steps.length,20)
   console.log('Eight '+(desktop?'tab':'link')+' visits, 20 steps with stdio round trips in '+Math.round(performance.now()-t)+' ms (synthetic inventories)')
 }
 await startTour(a,false,false)
 const manualPage=await team.invoke(inspect)
 assert.equal(await team.invoke(visit,{session:manualPage.session,element:manualPage.elements[0].id,screen:'fake'}),false)
 for(const stop of ['cancel','stall','expire','revoke']){
    await startTour(c)
    const page=await read.invoke(inspect)
    const dest={session:page.session,screen:page.screen,element:page.elements.find(e=>e.role==='link').id}
    assert((await read.invoke(visit,dest)).queued)
    await ask({op:stop,id:c.client})
    assert.equal(await read.invoke(inspect),false)
    assert.notEqual((await ask({op:'poll'}))?.op,'visit')
 }
 console.log('Timed navigation: separate client, search, one move at a time, no address or stale IDs, two adapters, automatic trail, cancellation, timeout, revocation passed')
}
main().catch(e=>{console.error(e);process.exitCode=1}).finally(async()=>{for(const proc of [...sessions].reverse())await proc.close()})
