// Offline center tile. No OS interaction, no sending replies, no sample credentials.
const {chromium}=require('playwright-core')
const assert=require('node:assert/strict')
const path=require('node:path')
const {pathToFileURL}=require('node:url')
const {execFileSync}=require('node:child_process')
const model=require('../labs/pulse-desktop/activity-model')
const root=path.join(__dirname,'..'),dir=path.join(root,'build/desktop-lab')
execFileSync(process.execPath,[path.join(root,'tools/desktop-lab.js')])

const items=[{id:'later',urgent:true,unread:true,later:true},{id:'read'},{id:'work',progress:0},
 {id:'q',kind:'question'},{id:'a',kind:'alarm',unread:true},{id:'u',urgent:true,unread:true},{id:'f',kind:'failure',unread:true}]
for(const pin of ['',...items.map(x=>x.id)]){
 const copy=JSON.stringify(items),q=model.focusQueue(items,pin)
 assert.equal(q[0],model.current(items,pin))
 assert.equal(q.length,6)
 assert.equal(new Set(q).size,q.length)
 assert.ok(!q.some(x=>x.later))
 assert.equal(JSON.stringify(items),copy)
}
assert.deepEqual(model.focusQueue(items).map(x=>x.id),['u','f','q','a','work','read'])

async function fixture(browser,lang,width){
 const ru=lang==='ru',narrow=width<700
 const p=await browser.newPage({offline:true,viewport:{width,height:narrow?764:890}})
 const errors=[]
 p.on('pageerror',err=>{errors.push(err.message);console.error(err.stack)})
 p.on('request',req=>{if(!req.url().startsWith('file://'))errors.push(req.url())})
 p.setDefaultTimeout(4800)
 const c=p.locator('#middle button'),input=p.locator('#reply')
 const key=k=>p.keyboard.press(k),act=k=>p.locator('#floater [data-act="'+k+'"]')
 const step=dir=>act('focusStep:'+dir).click(),active=()=>p.evaluate(()=>S.floating)
 const focused=()=>c.evaluate(n=>n===document.activeElement)
 const shot=async label=>{if(process.env.PULSE_REPORT)await p.screenshot({path:path.join(root,process.env.PULSE_REPORT,'focus-'+label+'-'+lang+'-'+width+'.png'),animations:'disabled'})}
 try{
  await p.goto(pathToFileURL(path.join(dir,'Airkeep-Desktop'+(ru?'-RU':'')+'.html')).href)
  if(!ru)await p.evaluate(()=>dispatch('theme'))
  const rect=await c.boundingBox()
  assert.ok(rect&&rect.x>=0&&rect.x+rect.width<=width)
  await p.mouse.move(1,1)
  await c.focus()
  await key('ArrowDown')
  assert.equal(await active(),'ram')
  assert.ok(await focused())
  await key('PageDown')
  assert.equal(await active(),'build')
  assert.match(await c.getAttribute('aria-label'),/3\/4/)
  assert.equal(await c.locator('[role=progressbar]').getAttribute('aria-valuenow'),'68')
  await key('PageUp')
  await key('Enter')
  assert.equal(await p.evaluate(()=>selectedEvent().id),'ram')
  await shot('wsl')
  await step(-1)
  assert.equal(await active(),'ask')
  await input.fill('My local draft')
  await key('F2')
  await key('F3')
  assert.equal(await input.inputValue(),'My local draft')
  assert.equal(await p.locator('#floater .focusArrows [role=status]').textContent(),'2 / 5')
  assert.match(await c.getAttribute('aria-label'),/2\/5/)
  assert.ok(await input.evaluate(n=>n===document.activeElement))
  assert.equal(await active(),'ask')
  await c.hover()
  await p.mouse.wheel(0,120)
  await p.evaluate(()=>new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(r))))
  assert.equal(await active(),'ask')
  await step(-1)
  assert.equal(await active(),'service')
  await step(1)
  assert.equal(await input.inputValue(),'My local draft')
  assert.ok(await p.evaluate(()=>!S.testReply&&!S.pinned&&itemById('ask').unread&&itemById('service').unread))
  await shot('ask')
  await key('Escape')
  assert.equal(await active(),null)
  assert.ok(await focused())
  assert.match(await c.getAttribute('aria-label'),/1\/5/)
  assert.deepEqual(await c.boundingBox(),rect)
  await p.mouse.move(2,2)
  await p.evaluate(()=>document.activeElement.blur())
  await c.hover()
  await p.mouse.wheel(0,120)
  await p.waitForFunction(()=>S.floating==='ask'&&S.panel==='visits'&&S.hover)
  assert.equal(await input.inputValue(),'My local draft')
  await p.mouse.wheel(0,120)
  await p.waitForFunction(()=>S.floating==='ram'&&selectedEvent().id==='ram')
  await p.mouse.move(1,1)
  await p.waitForFunction(()=>!S.panel&&!S.floating)
  assert.match(await c.getAttribute('aria-label'),/1\/5/)

  // Two independent drafts, a user pin and a later item.
  await p.evaluate(()=>{
   const now=Date.now(),first=now-30000
   replaceActivity([{id:4600000008502,first,expires:now+360000,e:[now],by:'Demo fixture',text:'Question <A>',title:'Before <review>',question:true,reply:true}])
   S.pinned='ask';itemById('ram').later=true;drawUI()
  })
  await c.focus();await key('ArrowUp')
  assert.equal(await active(),'os')
  await key('ArrowDown');await key('Enter')
  assert.equal(await input.inputValue(),'My local draft')
  await step(1);await step(1)
  assert.match(await active(),/^rc/)
  await input.fill('Second draft')
  await step(-1);await step(-1)
  assert.equal(await input.inputValue(),'My local draft')
  await step(1);await step(1)
  assert.equal(await input.inputValue(),'Second draft')
  await key('Escape')
  await p.evaluate(()=>{S.cfg.privacy=true;drawUI()})
  await c.focus();await key('PageUp')
  assert.equal(await active(),null)
  assert.doesNotMatch(await c.evaluate(n=>n.outerHTML),/local draft|Second draft|review|Demo fixture|focusPosition|[0-9]\/[0-9]/)
  await key('Enter')
  assert.equal(await act('focusStep:1').count(),0)
  await key('Escape')
  await p.emulateMedia({reducedMotion:'reduce'})
  await p.evaluate(()=>{S.cfg.privacy=false;drawUI()})
  await c.focus();await key('PageUp')
  assert.equal(await c.evaluate(n=>n.getAnimations({subtree:true}).length),0)
  assert.equal(await p.evaluate(()=>S.pinned),'ask')
  assert.equal(await p.evaluate(()=>S.events.find(e=>e.id===S.floating).id),'os')
  await p.evaluate(()=>{replaceActivity([]);S.events.forEach(e=>e.later=true);S.floating=null;drawUI()})
  assert.equal(await c.locator('.focusPosition').count(),0)
  assert.match(await c.innerText(),ru?/Активность/:/Activity/)
  assert.deepEqual(errors,[])
  console.log('focus · '+lang+' '+width+' · input, order, WSL, drafts, privacy, reduced motion passed')
 }catch(e){
  console.error(await p.evaluate(()=>[S.screen,S.panel,S.pin,S.floating,S.hover,document.activeElement.id]))
  await shot('failure')
  throw e
 }finally{await p.close()}
}
async function readability(browser,lang){
 const ru=lang==='ru'
 const p=await browser.newPage({offline:true,viewport:{width:1280,height:800}})
 const errors=[]
 p.on('pageerror',err=>errors.push(err.message))
 p.on('request',req=>{if(!req.url().startsWith('file://'))errors.push('external request')})
 const check=async stage=>{
   await p.mouse.move(8,30)
   await p.waitForFunction(()=>!document.getAnimations().some(a=>
     Number.isFinite(a.effect?.getTiming().iterations)&&(a.pending||a.playState==='running')))
   const measured=await require('./air-contrast').measure(p)
   assert.ok(!measured.bad.length,JSON.stringify(measured.bad.slice(0,5)))
   console.log('Desktop contrast',lang,stage,measured.count,measured.min.toFixed(2))
 }
 p.setDefaultTimeout(5800)
 try{
   await p.goto(pathToFileURL(path.join(dir,'Airkeep-Desktop'+(ru?'-RU':'')+'.html')).href)
   if(!ru)await p.evaluate(()=>dispatch('theme'))
   await check('home')
   await p.locator('#middle button').click()
   await p.locator('#floater #reply').waitFor()
   await check('question')
   if(process.env.PULSE_REPORT)await p.screenshot({path:path.join(root,process.env.PULSE_REPORT,'desktop-lab'+(ru?'-ru':'')+'.png'),animations:'disabled'})
   await p.locator('#floater [data-act="page:feed"]').first().click()
   await check('feed')
   assert.deepEqual(errors,[])
 }finally{await p.close()}
}
;(async()=>{
 const b=await chromium.launch({channel:process.env.PULSE_BROWSER||'msedge'})
 try{for(const lang of ['ru','en']){
   for(const width of [1440,390])await fixture(b,lang,width)
   await readability(b,lang)
 }}
 finally{await b.close()}
})().catch(err=>{console.error(err);process.exitCode=1})
