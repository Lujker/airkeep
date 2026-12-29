// UI-level scenarios in a separate offline Edge profile using artificial objects.
const {chromium}=require('playwright-core')
const assert=require('node:assert/strict')
const path=require('node:path')
const {pathToFileURL}=require('node:url')
const fs=require('node:fs')
const {execFileSync}=require('node:child_process')
const root=path.join(__dirname,'..'),dir=path.join(root,'build/desktop-lab')
execFileSync(process.execPath,[path.join(root,'tools/desktop-lab.js')])
async function fixture(b,lang){
 const ru=lang==='ru'
 const p=await b.newPage({offline:true,viewport:{width:ru?1040:1440,height:ru?680:900}})
 const errors=[]
 const shot=async label=>{if(process.env.PULSE_REPORT)await p.screenshot({path:path.join(root,process.env.PULSE_REPORT,'recovery-'+label+'-'+lang+'.png'),animations:'disabled'})}
 p.on('pageerror',err=>{errors.push(err.message);console.error(err.stack)})
 p.on('request',req=>{if(!req.url().startsWith('file://'))errors.push(req.url())})
 p.setDefaultTimeout(3600)
 const act=(a,ctx='')=>p.locator(ctx+' [data-act="'+a+'"]').first()
 const click=async(a,ctx='')=>act(a,ctx).click()
 const key=k=>p.keyboard.press(k)
 const field=id=>p.locator('#'+id)
 const state=()=>p.evaluate(()=>[S.screen,S.panel,S.dist,S.sub])
 const reset=async()=>{await click('reset','#lab');if(!ru)await click('theme','#lab')}
 try{
  await p.goto(pathToFileURL(path.join(dir,'Airkeep-Desktop'+(ru?'-RU':'')+'.html')).href)
  await reset()
  await key('Alt+2');await click('guestTab:terminal')
  await field('consoleDraft').fill('keep this edit')
  await key('Alt+6');await click('addNode:clock')
  const baseline=()=>p.evaluate(()=>JSON.stringify([S.cfg,S.graph,S.term,S.guests,S.windows,S.events,S.held,rights]))
  const entry=await baseline()
  const check=async(reason)=>{
   assert.equal(await p.evaluate(()=>S.original),true)
   assert.ok(await p.locator('.native').isVisible())
   assert.equal(await p.evaluate(()=>panelState().phase),'off')
   assert.equal(await p.evaluate(()=>panelState().last),reason)
   assert.equal(await baseline(),entry)
  }
  for(const reason of ['crash','hang','shellLost','lost','interrupted','loginFailed','manual']){
   await key('F1');await click('pop:recovery','#floater')
   await click('simFault:'+reason,'#floater')
   await check(reason)
   if(reason==='shellLost'){
    await shot('lost')
    await click('simFault:shellBack');await check('recovered')
   }
   await click('simFault:show')
   assert.equal(await p.evaluate(()=>panelState().phase),'ready')
   await key('Escape')
   assert.ok(await field('dock').isVisible())
   assert.equal(await baseline(),entry)
  }
  await key('Alt+2')
  assert.equal(await field('consoleDraft').inputValue(),'keep this edit')
  await click('origin','#lab')
  await click('layout:1','#lab')
  assert.ok(await p.locator('.native').isVisible())
  await click('origin','#lab')
  assert.ok(await field('dock').isVisible())
  assert.equal(await p.evaluate(()=>cfg().layout),'Classic')
  assert.equal(await p.evaluate(()=>panelState().history.length),16)
  await shot('recovered')

  assert.deepEqual(errors,[])
  console.log('recovery · '+lang+' · passed')
 }catch(err){
  console.error('recovery · ',await state())
  await shot('failure')
  throw err
 }finally{await p.close()}
}
;(async()=>{
 const b=await chromium.launch({channel:process.env.PULSE_BROWSER||'msedge'})
 try{for(const lang of ['ru','en'])await fixture(b,lang)}
 finally{await b.close()}
})().catch(err=>{console.error(err);process.exitCode=1})
