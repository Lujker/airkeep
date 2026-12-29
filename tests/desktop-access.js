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
 const shot=async label=>{if(process.env.PULSE_REPORT)await p.screenshot({path:path.join(root,process.env.PULSE_REPORT,'access-'+label+'-'+lang+'.png'),animations:'disabled'})}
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
  const assetCount=await p.evaluate(()=>{
   const acts=new Set(),problems=[]
   const audit=()=>{
    for(const t of $$('button,input,textarea,select,[role="button"],[role="switch"],[role="slider"],[role="dialog"]')){
     if(!t.getClientRects().length)continue
     const name=t.labels?.[0]?.textContent.trim()||t.getAttribute('aria-label')||t.getAttribute('aria-labelledby')||t.tagName==='BUTTON'&&t.textContent.trim()
     if(!name)problems.push([S.screen,S.panel,t.tagName,t.id,t.dataset.act])
     if(t.getAttribute('role')==='switch'&&!['true','false'].includes(t.getAttribute('aria-checked')))problems.push(t.dataset.act)
     acts.add(t.dataset.act||t.id||name)
    }
   }
   for(const name of ids){page(name);audit()}
   for(const tab of ['summary','terminal','net','manage','files','catalog']){openGuest('ubuntu',tab);audit()}
   for(const name of ['launch','settings','tray','profiles','guests','visits','help','more','clock','widgets','urgent']){popup(name);audit();dismiss()}
   return [acts.size,problems]
  })
  assert.ok(assetCount[0]>100);assert.deepEqual(assetCount[1],[])
  await reset();await p.emulateMedia({reducedMotion:'reduce'})
  await p.setViewportSize({width:1366,height:850})
  await p.evaluate(()=>{Object.assign(el('window').style,{width:'1024px',height:'640px',left:'171px',top:'78px',bottom:'auto',right:'auto'})})
  for(const name of (await p.evaluate(()=>ids))){
   await click('page:'+name,'#nav')
   assert.deepEqual(await p.evaluate(()=>[el('window').offsetWidth,el('window').offsetHeight,el('view').scrollWidth<=el('view').clientWidth+2]),[1024,640,true],name)
  }
  await p.evaluate(()=>el('window').removeAttribute('style'))
  await reset()
  const size=async(width,height)=>{
   await p.setViewportSize({width,height})
   await p.evaluate(()=>new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(()=>requestAnimationFrame(r)))))
  }
  await click('pop:visits','#middle')
  await field('reply').fill('Selection and text')
  await field('reply').evaluate(n=>n.setSelectionRange(1,8))
  for(const [w,h] of [[1920,1080],[1024,640],[683,384],[512,320],[1366,768]]){
   await size(w,h)
   assert.deepEqual(await p.evaluate(()=>[document.activeElement.id,el('reply').value,el('reply').selectionStart,el('reply').selectionEnd]),['reply','Selection and text',1,8])
   assert.deepEqual(await p.evaluate(()=>['floater','window','desktop'].filter(id=>{
     const r=el(id).getBoundingClientRect()
     return r.x<0||r.right>innerWidth||r.y<0||r.bottom>innerHeight
   })),[])
   if(w===512){
    await shot('compact')
    assert.ok(await p.evaluate(()=>{
     const outer=el('floater').getBoundingClientRect(),inner=$('.replyBox').getBoundingClientRect()
     return inner.bottom<=outer.bottom&&inner.y>=outer.y
    }))
   }
  }
  const cdp=await p.context().newCDPSession(p)
  for(const [w,h,scale] of [[1280,720,1.5],[1024,640,1.25],[683,384,2],[1366,768,1]]){
   await cdp.send('Emulation.setDeviceMetricsOverride',{width:w,height:h,mobile:false,deviceScaleFactor:scale,screenWidth:w,screenHeight:h})
   await p.waitForFunction(([w,h,scale])=>innerWidth===w&&innerHeight===h&&devicePixelRatio===scale,[w,h,scale])
   await p.evaluate(()=>{cfg().theme=nightly()?'light':'dark';keepFocus(()=>drawUI())})
   await p.evaluate(()=>new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(r))))
   assert.deepEqual(await p.evaluate(()=>[document.activeElement.id,el('reply').value,el('reply').selectionStart,el('reply').selectionEnd]),['reply','Selection and text',1,8])
   assert.equal(await p.evaluate(()=>[el('floater'),el('window'),el('desktop')].every(el=>{
    const r=el.getBoundingClientRect()
    return r.x>=0&&r.right<=innerWidth&&r.y>=0&&r.bottom<=innerHeight
   })),true)
  }
  await cdp.send('Emulation.clearDeviceMetricsOverride')
  await cdp.detach()
  await key('Escape')
  const kact=()=>p.evaluate(()=>document.activeElement.dataset.act)
  assert.equal(await kact(),'pop:visits')
  await key('ArrowRight');await key('ArrowLeft');assert.equal(await kact(),'pop:visits')
  await key('Enter')
  assert.equal(await p.evaluate(()=>document.activeElement.id),'floater')
  await key('Shift+Tab')
  const end=await kact()
  assert.ok(end)
  await key('Tab')
  assert.notEqual(await kact(),end)
  await key('Shift+Tab')
  assert.equal(await kact(),end)
  await key('Escape')
  await size(1040,680)
  await key('Alt+8');await click('pref:layout')
  await p.evaluate(()=>{S.windows.find(x=>x.id==='guide').monitor=1})
  await click('flip:localWindows');await click('saveLayout')
  await click('pop:more','#dock')
  assert.equal(await act('win:guide','#floater').count(),0)
  assert.equal(await act('win:project','#floater').count(),1)
  await key('Escape')
  await click('display:1');await click('flip:localWindows');await click('saveLayout')
  await click('pop:more','#dock')
  assert.equal(await act('win:guide','#floater').count(),1)
  assert.equal(await act('win:project','#floater').count(),0)
  await key('Escape')
  await click('display:0')
  await key('Alt+6')
  const original=await p.evaluate(()=>JSON.stringify(S.graph))
  const n=await act('node:wsl').boundingBox()
  await p.mouse.move(n.x+30,n.y+15);await p.mouse.down()
  await p.mouse.move(n.x+76,n.y+68,{steps:5})
  assert.notEqual(await p.evaluate(()=>JSON.stringify(S.graph)),original)
  await size(1024,640);await p.mouse.up()
  assert.equal(await p.evaluate(()=>JSON.stringify(S.graph)),original)
  await p.emulateMedia({forcedColors:'active',reducedMotion:'reduce'})
  await size(1440,900)
  await p.evaluate(()=>{S.cfg.high=true;S.cfg.glass=false;S.cfg.motion=false;drawUI()})
  await act('node:wsl').focus()
  await shot('contrast')
  assert.deepEqual(await p.evaluate(()=>[getComputedStyle(el('window')).backdropFilter,getComputedStyle(el('middle')).animationName,getComputedStyle(el('middle')).transitionDuration]),['none','none','0s'])
  await key('Control+k');await field('query').fill('@ Debian')
  await size(1024,640)
  assert.equal(await field('query').inputValue(),'@ Debian')
  await key('Enter')
  assert.equal((await state())[2],'debian')
  assert.ok(await p.evaluate(()=>selectedGuest().held&&!selectedGuest().on))
  await key('Escape')
  assert.ok(await p.locator('.native').isVisible())
  console.log(assetCount[0]+' accessible actions and fields, reflow, hot unplug, high contrast, tab order and display filter')

  assert.deepEqual(errors,[])
  console.log('access · '+lang+' · passed')
 }catch(err){
  console.error('access · ',await state())
  await shot('failure')
  throw err
 }finally{await p.close()}
}
;(async()=>{
 const b=await chromium.launch({channel:process.env.PULSE_BROWSER||'msedge'})
 try{for(const lang of ['ru','en'])await fixture(b,lang)}
 finally{await b.close()}
})().catch(err=>{console.error(err);process.exitCode=1})
