// UI-level latency and lifecycle checks for the sample census. Isolated browser only.
const {chromium}=require('playwright-core')
const assert=require('node:assert/strict')
const path=require('node:path')
const {pathToFileURL}=require('node:url')
const fs=require('node:fs')
const {execFileSync}=require('node:child_process')
const root=path.join(__dirname,'..'),dir=path.join(root,'build/desktop-lab')
execFileSync(process.execPath,[path.join(root,'tools/desktop-lab.js')])
function q(a,p){return +a.slice().sort((x,y)=>x-y)[Math.ceil(a.length*p)-1].toFixed(2)}
async function sample(b,lang){
 const p=await b.newPage({offline:true,viewport:{width:1440,height:900}})
 const errors=[]
 const shot=async label=>{if(process.env.PULSE_REPORT)await p.screenshot({path:path.join(root,process.env.PULSE_REPORT,'windows-'+label+'-'+lang+'.png'),animations:'disabled'})}
 p.on('pageerror',err=>errors.push(err.message))
 p.setDefaultTimeout(3800)
 const ctx=await p.context().newCDPSession(p)
 const result={lang}
 async function heap(){
  await ctx.send('HeapProfiler.collectGarbage')
  const h=await ctx.send('Runtime.getHeapUsage')
  return Math.round((h.usedSize+h.backingStorageSize)/1024)
 }
 try{
  await p.goto(pathToFileURL(path.join(dir,'Airkeep-Desktop'+(lang==='ru'?'-RU':'')+'.html')).href)
  if(lang==='en')await p.evaluate(()=>{S.cfg.theme='light';drawUI()})
  const click=act=>p.locator('[data-act="'+act+'"]').first().click()
  const key=k=>p.keyboard.press(k)
  const dock=p.locator('#desktop')
  await dock.locator('[data-app=editor]').hover()
  await p.locator('.winItem').first().waitFor()
  await p.locator('.thumb').first().hover()
  await p.waitForTimeout(300)
  assert.equal(await p.locator('.winItem').count(),2)
  await shot('group')
  await p.mouse.move(7,81)
  await p.locator('.winItem').first().waitFor({state:'detached'})
  assert.equal(await p.locator('.thumb').count(),0)
  await dock.locator('[data-app=editor]').focus()
  await key('Enter')
  await click('topWin:project')
  await click('moveWin:guide')
  await click('closeWin:guide')
  assert.deepEqual(await p.evaluate(()=>[S.windows.some(x=>x.id==='guide'),S.windows.find(x=>x.id==='project')?.top]),[false,true])
  await click('process:project')
  assert.equal(await p.evaluate(()=>selectedProc()?.pid),1204)
  await click('flip:crowd')
  await key('Alt+1')
  const crowded=await p.evaluate(()=>{
   S.guests[0].name='Ubuntu-24.04 '+('дистрибутив-'.repeat(22))
   drawUI()
   return el('view').scrollWidth<=el('view').clientWidth
  })
  assert.ok(crowded)
  await shot('overflow')
  await key('Alt+3')
  await click('proc:project')
  const flags=await p.evaluate(()=>{
   const x=document.activeElement,top=el('processTable').scrollTop
   nextSnapshot()
   return Promise.resolve().then(()=>[S.selected,document.activeElement?.dataset.act,top===el('processTable').scrollTop,filterRows().length,x===document.activeElement])
  })
  assert.deepEqual(flags.slice(0,4),['project','proc:project',true,400])
  result.sameNode=flags[4]
  assert.ok(result.sameNode,'Non-structural update must keep the actual focused row')
  await shot('before')
  await p.evaluate(()=>{for(let i=0;i<20;i++)nextSnapshot()})
  result.warmKiB=await heap()
  const times=await p.evaluate(async()=>{
    const times=[]
    for(let i=0;i<200;i++){
     if(!(i%10))await new Promise(r=>requestAnimationFrame(r))
     const start=performance.now()
     nextSnapshot()
     void el('processTable').offsetHeight
     times.push(performance.now()-start)
    }
    return times
  })
  result.medianMs=q(times,.5);result.p95Ms=q(times,.95)
  result.afterKiB=await heap()
  result.rows=await p.locator('#processTable button').count()
  assert.ok(result.rows<=25)
  await key('Alt+1')
  result.awayKiB=await heap()
  assert.ok(!await p.locator('#processTable').count())
  await p.evaluate(()=>{S.empty=true;S.guests=[];drawUI()})
  assert.equal(await p.locator('.guestTable button.guestGrid').count(),0)
  await key('Alt+3')
  assert.equal(await p.locator('#processTable button').count(),0)
  await p.evaluate(()=>{S=blank();S.cfg.crowd=true;drawUI();S.group='calc';popup('windows')})
  assert.ok(await p.locator('.substitute').isVisible())
  await p.evaluate(()=>{S.group='lab';fillPopup()})
  assert.equal(await p.locator('#floater [data-act^="closeWin"]').count(),0)
  await key('Escape')
  const pinned=await p.evaluate(()=>S.apps.slice())
  const box=await dock.locator('[data-app="browser"]').boundingBox()
  await p.mouse.move(box.x+10,box.y+13)
  await p.mouse.down()
  await p.mouse.move(box.x-91,box.y+14,{steps:10})
  await key('Escape')
  await p.mouse.up()
  assert.deepEqual(await p.evaluate(()=>S.apps),pinned)
  assert.deepEqual(errors,[])
  return result
 }catch(err){
  console.error(errors)
  throw err
 }finally{await p.close()}
}
;(async()=>{
 const b=await chromium.launch({channel:process.env.PULSE_BROWSER||'msedge'})
 try{
  const result=[]
  for(const lang of ['ru','en'])result.push(await sample(b,lang))
  console.table(result)
  fs.writeFileSync(path.join(dir,'Window-cost.json'),JSON.stringify(result,null,2))
 }finally{await b.close()}
})().catch(err=>{console.error(err);process.exitCode=1})
