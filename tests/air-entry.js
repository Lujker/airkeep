// UI transport only. No shell calls or startup rules are dispatched.
'use strict'
const {open,load}=require('./air-fixture')
const assert=require('node:assert/strict')
const path=require('node:path')
async function run(b,lang){
 const {p,emit,errors,click}=await load(b,{lang,theme:lang?'dark':'light',deferBoard:true})
 const messages=name=>p.evaluate(name=>sent.filter(c=>c.cmd===name),name)
 const mount=p.locator('#pulse-studio')
 const board=()=>p.addScriptTag({path:path.resolve('src/studio.js')})
 try{
    assert.equal(await p.evaluate(()=>typeof createPulseStudio),'undefined')
    assert.equal((await messages('studioModule')).length,0)
    await p.evaluate(()=>emit({init:{},page:1,presentWhenRendered:267,config:cfg}))
    assert.equal((await messages('present')).at(-1).token,267)
    assert.equal(await p.locator('[data-nav="1"][aria-current]').count(),1)
    await click('page:0')
    // A settings handoff can include layout before the editor is visited.
    if(lang)await emit({studio:{token:4}})
    assert.equal((await messages('studioModule')).length,0)
    await click('page:3');await click('page:0');await click('page:3')
    assert.equal((await messages('studioModule')).length,1)
    assert.equal((await messages('studioLoad')).length,lang?0:1)
    if(!lang){
       await emit({studio:{token:3}})
       await emit({studioModule:false})
       assert.equal(await p.locator('[data-a=studioRetry]').count(),1)
       await click('studioRetry')
       assert.equal((await messages('studioModule')).length,2)
    }
    await click('page:2')
    await board()
    await emit({studioModule:true})
    assert.equal(await mount.count(),0)
    await click('page:3')
    await mount.waitFor()
    await p.evaluate(()=>{window.canvasHost=document.querySelector('#studioMount > div')})
    await click('page:0');await click('page:3')
    assert.ok(await p.evaluate(()=>window.canvasHost===document.querySelector('#studioMount > div')))
    assert.equal((await messages('studioModule')).length,lang?1:2)
    assert.equal((await messages('studio')).length,0)
    assert.deepEqual(errors,[])
 }finally{await p.close()}
}
;(async()=>{
 const b=await open()
 try{for(const lang of [0,1])await run(b,lang)}
 finally{await b.close()}
 console.log('On-demand editor RU/EN · normal, late, overlapping, retry and restore-first handoff passed')
})().catch(err=>{console.error(err);process.exitCode=1})
