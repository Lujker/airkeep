// Real stdio and native memory mapping. Each process sees an isolated, volatile
// registry hive, a synthetic page/window inventory, no accounts or user data.
const {strict:assert}=require('node:assert')
const {start,sessions}=require('./mail-fixture')
const inspect='airkeep_inspect_interface',offer='airkeep_propose_actions'
async function main(){
 const hub=start(true,'',true),ask=hub.ask
 const newUser=(name,propose)=>ask({op:'add',name,grants:{},propose,explore:true})
 const editor=await newUser('Studio',true),reader=await newUser('Viewer',false)
 assert.ok(editor.issued&&reader.issued)
 const team=start(false,editor.issued,true),clone=start(false,editor.issued,true),viewer=start(false,reader.issued,true)
 const [a,b]=await Promise.all([team.init(),viewer.init(),clone.init()])
 assert(a.includes(inspect)&&a.includes(offer)&&b.includes(inspect)&&!b.includes(offer))
 assert(!a.includes('pulse_request_action')&&!a.includes('pulse_summary'))
 assert.equal(await team.invoke(inspect),false)
 const wrong=start(false,'not-a-key',true)
 assert.equal(await wrong.closed,3)
 const prepare=async(desktop=true,write=true,client=editor.client)=>{
   const {batch,items,clients}=await ask({op:'scan',desktop,write})
   assert.equal(items.length,3);assert.equal(items[0].label,'')
   assert(clients.some(c=>c.id===client))
   const elements=items.map(({id},i)=>({id,label:['Search','Refresh','Total'][i]}))
   const share={op:'share',batch,client,minutes:3,elements}
   return {share,items,batch}
 }
 async function startReview(desktop,write,client){
    const fixture=await prepare(desktop,write,client)
    assert.equal((await ask(fixture.share)).seconds,180)
    return fixture
 }
 for(const desktop of [false,true]){
    const {share,batch}=await prepare(desktop)
    for(const input of [{minutes:60},{elements:[]},{client:123},{batch:'stale'},
       {elements:share.elements.slice(0,2).map((e,i)=>({...e,label:i?' ПОлЕ  ввода  ':'Поле ввода'}))},
       ...['password','Пароль','one@two','Token','654321','C:\\\\private','http://example.invalid','\u202eoverwrite',''].map(label=>({elements:[{...share.elements[0],label}]}))])
        assert((await ask({...share,...input})).error)
    assert.equal(await team.invoke(inspect),false)
    assert.equal((await ask(share)).code,'ok')
    assert.equal(await viewer.invoke(inspect),false)
    const page=await team.invoke(inspect)
    assert.equal(page.source,desktop?'desktop':'browser')
    assert(!page.submitted&&page.canPropose&&page.remainingSeconds>100)
    assert.doesNotMatch(JSON.stringify(page),/secret code|private|internal|local-only|selector|identifier|@|aka_|path|#private/i)
    assert.equal((await ask({op:'poll'})).code,'read')
    const [input,button,number]=page.elements
    assert.deepEqual(button.actions,['click','wait'])
    const steps=[{element:input.id,action:'fill'},{element:button.id,action:'click',delay:2},{element:number.id,action:'read'}]
    const plan={session:page.session,steps}
    assert.equal(await viewer.invoke(offer,plan),false)
    for(const payload of [{session:'other'},{steps:[]},{steps:Array(21).fill(steps[0])},{input:'no'},
      ...[{input:'private'},{delay:-1},{delay:61},{delay:0.1},{element:number.id},{element:'old'},{action:'script'},{selector:'input'},{action:'snapshot'}].map(x=>({steps:[{...steps[0],...x}]}))])
      assert.equal(await team.invoke(offer,{...plan,...payload}),false)
    const claims=await Promise.all([team.invoke(offer,plan),clone.invoke(offer,plan)])
    const [claim]=claims.filter(Boolean)
    assert.equal(claims.filter(Boolean).length,1)
    assert(claim.submitted&&!claim.saved&&!claim.executed)
    assert.deepEqual((await ask({op:'poll'})).steps,steps)
    assert((await ask({op:'take',batch:'wrong'})).error)
    const taken=await ask({op:'take',batch})
    assert.equal(taken.steps.length,3)
    assert.equal(taken.steps[1].delay,2)
    assert.equal(taken.steps[0].input,undefined)
    assert(desktop?taken.steps[0].ref:taken.steps[0].selector==='#private')
    assert.equal(await team.invoke(inspect),false)
    assert((await ask({op:'take',batch})).error)
    await startReview(desktop,false)
    const next=await team.invoke(inspect)
    assert.notEqual(page.session,next.session)
    assert.deepEqual(next.elements[1].actions,['wait'])
    assert.equal(await team.invoke(offer,plan),false)
    assert.equal(await team.invoke(offer,{session:next.session,steps}),false)
    assert.equal(await team.invoke(offer,{session:next.session,steps:[{element:next.elements[1].id,action:'click'}]}),false)
    assert.equal(await ask({op:'cancel'}),true)
 }
 for(const op of ['cancel','expire','stall']){
    const {batch}=await startReview(false,false)
    const page=await team.invoke(inspect)
    assert(page.session)
    assert((await team.invoke(offer,{session:page.session,steps:[{element:page.elements[2].id,action:'read'}]})).submitted)
    assert.equal((await ask({op:'poll'})).code,'proposal')
    assert.equal(await ask({op}),true)
    assert.equal(await team.invoke(inspect),false)
    assert((await ask({op:'take',batch})).error)
 }
 await startReview(false,true,reader.client)
 assert.equal((await viewer.invoke(inspect)).canPropose,false)
 assert.equal(await team.invoke(inspect),false)
 const old=await ask({op:'rotate',id:reader.client})
 assert.equal(await viewer.invoke(inspect),false)
 const replacement=start(false,old.issued,true)
 await replacement.init()
 assert.equal(await replacement.invoke(inspect),false)
 assert((await ask({op:'poll'})).error)
 const {batch}=await startReview(true,true)
 const snap=await team.invoke(inspect)
 await team.invoke(offer,{session:snap.session,steps:[{element:snap.elements[1].id,action:'click'}]})
 await ask({op:'poll'})
 await ask({op:'revoke',id:editor.client})
 assert.equal(await team.invoke(inspect),false)
 assert((await ask({op:'take',batch})).error)
 console.log('Isolated agent discovery across processes, consent, two adapters, redaction, expiry, races, replay, rotation and revocation passed')
}
main().catch(e=>{console.error(e);process.exitCode=1}).finally(async()=>{
 for(const proc of [...sessions].reverse())await proc.close()
})
