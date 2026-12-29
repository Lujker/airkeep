// Real renderer, synthetic metric sources including missing Windows events.
const {setup}=require('./diagnostics')
const {open}=require('./air-fixture')
const assert=require('node:assert/strict')
async function run(b,lang,theme,width){
 const {page:p,click,errors}=await setup(b,lang,1,width,840)
 const update=async (state='empty',available=true,impact=null)=>p.evaluate(({state,available,impact})=>{
   const findings=structuredClone(statusData.findings)
   findings.system.login.serial=11
   findings.signin={available,state,delta:{post:1200,wait:-800}}
   sample({findings,comparison:impact&&{start:{free:553,vm:42,pulse:123,cpu:15,appCpu:42},elapsed:123,
     checks:[{seconds:30,missed:true},{seconds:120,missed:true}],impact:{status:impact,margin:10,before:{appCpu:42},after:{appCpu:18}}}})
 },{state,available,impact})
 const shot=async label=>{
   await p.mouse.move(1,1)
   await p.waitForTimeout(140)
   await p.screenshot({path:'build/airkeep/guide-'+theme+'-'+width+'-'+label+'.png'})
   assert.ok(await p.evaluate(()=>{let el=document.querySelector('#main');return el.scrollWidth<=el.clientWidth+2}),label+' overflow')
 }
 await p.evaluate(theme=>document.documentElement.dataset.tone=theme,theme)
 await update()
 await shot('home')
 await click('insight:5')
 const q=p.locator('#akActions')
 const guide=i=>width<=850?q.locator('[data-tool-list]').selectOption(String(i)):click('dxGuide:'+i)
 assert.equal(await q.locator('.akChoices [aria-pressed]').count(),11)
 await shot('startup')
 await click('dxSaveLogin')
 assert.deepEqual(await p.evaluate(()=>sent.find(j=>j.cmd==='signInTiming')),{cmd:'signInTiming',op:'mark',serial:11,wait:6800})
 await update('waiting',false)
 assert.equal(await q.locator('[data-a="dxSaveLogin"]').count(),0)
 await update('ready')
 assert.match(await q.innerText(),/−0\.8/)
 await click('dxClearLogin')
 assert.equal(await p.evaluate(()=>sent.filter(j=>j.cmd==='signInTiming').at(-1).op),'forget')
 for(let i=1;i<5;i++){
   await guide(i)
   await update()
   assert.equal(await q.locator('.akGuideRow').count(),3)
   assert.doesNotMatch(await q.innerText(),/undefined|NaN|Infinity|<|null/)
 }
 await guide(2)
 await shot('cost')
 await click('dxInspectCost')
 assert.ok(await p.locator('#dxPlan').isVisible())
 for(const state of ['missing','mixed','higher','similar','lower']){
   await update('empty',true,state)
   assert.equal(await p.locator('.akEffect').getAttribute('data-state'),state)
 }
 await p.locator('#dxCompare').scrollIntoViewIfNeeded()
 await shot('trial')
 await click('insight:5')
 await guide(4);await click('dxMemory')
 assert.ok(await p.locator('#dxPolicy').getAttribute('open')!==null)
 await click('insight:5')
 await guide(3);await click('dxAppearance')
 assert.ok(await p.locator('[data-a="akTheme:dark"]').isVisible())
 assert.equal(await p.evaluate(()=>sent.filter(x=>['startup','tune','flow'].includes(x.cmd)).length),0)
 assert.deepEqual(errors,[])
 await p.close()
 console.log('Actions, sign-in timing, outcomes, no command side effects',lang,theme,width)
}
;(async()=>{
 const b=await open()
 try{for(const x of [[1,'light',1180],[1,'dark',1100],[0,'dark',825],[1,'light',395]])await run(b,...x)}
 finally{await b.close()}
})().catch(e=>{console.error(e);process.exitCode=1})
