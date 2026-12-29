// A simulated renderer restart restores only an inert local draft on request.
const {load,open}=require('./air-fixture')
const {row,flow}=require('./air-forecast')
const assert=require('node:assert/strict')
async function run(b,lang){
 const scenario={...flow([row('wait',{delay:4})]),name:'Night report',t:1,time:'18:00'}
 const cfg=[scenario,{...scenario,name:'Health report',graph:[row('wait',{delay:3})]}]
 async function setup(available){
   const {p,emit,errors,click}=await load(b,{lang,width:1120,height:840,theme:lang?'dark':'light'})
   await p.evaluate(w=>{cfg.rules=w;emit({config:cfg})},cfg)
   await click('page:3');await emit({studio:{token:5},boardRecovery:available})
   const r=p.locator('#pulse-studio'),act=a=>r.locator(a).first().click()
   return {p,emit,errors,r,act}
 }
 const first=await setup(false)
 await first.act('[data-a=routes]')
 assert.equal(await first.r.locator('.routes [data-issue]').count(),2)
 await first.act('.routes [data-issue]')
 const title=first.r.locator('input[data-k=title]').first()
 await title.fill('Draft 19')
 await title.press('Tab')
 await first.p.waitForFunction(()=>sent.some(j=>j.cmd==='studioWorking'&&j.op==='keep'))
 const saved=await first.p.evaluate(()=>sent.findLast(j=>j.cmd==='studioWorking'))
 assert.equal(saved.token,5);assert.equal(saved.data.v,6)
 assert(!first.errors.length)
 await first.p.close()
 const {p,r,emit,act,errors}=await setup(true)
 await act('[data-draft-recover=open]')
 assert.equal(await r.locator('[data-a=apply]').isDisabled(),true)
 await emit({workingBoard:{token:4,data:saved.data}})
 assert.equal(await r.locator('[data-a=apply]').isDisabled(),true)
 await emit({workingBoard:{token:5,data:saved.data}})
 assert.equal(await r.locator('[data-a=apply]').isDisabled(),false)
 assert.equal(await r.locator('input[data-k=title]').first().inputValue(),'Draft 19')
 await act('[data-a=revert]')
 assert.equal(await r.locator('[data-a=apply]').isDisabled(),true)
 assert.ok(await p.evaluate(()=>sent.some(j=>j.cmd==='studioWorking'&&j.op==='forget')))
 assert.deepEqual(await p.evaluate(()=>sent.filter(j=>['studio','flow','runManual'].includes(j.cmd))),[])
 assert.deepEqual(errors,[])
 await p.close()
 console.log('PASS schedule collisions, inert session recovery, stale revision, discard and no activation',lang)
}
;(async()=>{const b=await open();try{for(const lang of [0,1])await run(b,lang)}finally{await b.close()}})()
 .catch(e=>{console.error(e);process.exitCode=1})
