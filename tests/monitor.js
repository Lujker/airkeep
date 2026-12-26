// Real renderer, inert bridge. Verify both old profiles and the first-run default.
const {chromium}=require('playwright-core')
const assert=require('node:assert/strict')
const fs=require('node:fs'),path=require('node:path')
const {pathToFileURL}=require('node:url')
;(async()=>{
 const b=await chromium.launch({channel:process.env.PULSE_BROWSER||'msedge'})
 try{
  for(const [lang,prefs,rate,mode] of [[0,{interval:10},10,0],[1,{},2,2],[0,{interval:5,pace:1},5,1]]){
   const p=await b.newPage({viewport:{width:lang?740:1060,height:770}})
   const errors=[]
   p.on('pageerror',e=>{errors.push(e.message);console.error(e.stack)})
   p.setDefaultTimeout(4500)
   await p.addInitScript(()=>{
    window.sent=[]
    window.chrome.webview={postMessage:o=>sent.push(o),addEventListener:(k,cb)=>window.emit=data=>cb({data})}
   })
   await p.goto(pathToFileURL(path.resolve('src/dashboard.html')).href)
   for(const file of ['src/studio.js','build/xterm/package/lib/xterm.js','build/addon-fit/package/lib/addon-fit.js'])await p.addScriptTag({path:file})
   await p.addStyleTag({path:'build/xterm/package/css/xterm.css'})
   await p.evaluate(({lang,prefs})=>emit({init:prefs,page:-1,config:{machines:[
    {name:'Test',running:true,managed:true,start:true,keep:true,state:'Running',plan:[]},
    {name:'Sleeping',running:false,managed:true,start:true,keep:true,state:'Stopped',plan:[]}],
    known:true,lang,pulse:true,widget:true,login:'On',history:[],held:['Sleeping'],selected:'Test',rules:[],flow:{steps:[]},logical:8}}),{lang,prefs})
   const last=()=>p.evaluate(()=>sent.findLast(j=>j.cmd==='view'))
   const click=k=>p.locator('[data-a="'+k+'"]').first().click()
   await click('page:4');await click('category:1')
   assert.equal((await last()).interval,rate)
   assert.equal((await last()).pace,mode)
   assert.equal((await last()).costs,true)
   const release=p.locator('[data-switch=idleView]')
   const ask=async hidden=>{
     const reply=await p.evaluate(h=>{
       const token=sent.length+1
       Object.defineProperty(document,'hidden',{configurable:true,get:()=>h})
       try{emit({idleCheck:token})}finally{delete document.hidden}
       const response=sent.at(-1)
       return response?.cmd==='idleState'&&response.token===token?response:null
     },hidden)
     assert.ok(reply)
     return reply.ok
   }
   assert.equal(await release.isChecked(),false)
   await click('page:0')
   assert.equal(await ask(true),false)
   await click('page:4');await click('category:1');await release.click()
   assert.ok((await last()).prefs.idleView)
   assert.equal(await ask(true),false)
   await click('page:0')
   assert.equal(await ask(false),false)
   assert.equal(await ask(true),true)
   await click('widgetEdit')
   assert.equal(await ask(true),false)
   await click('widgetCancel')
   await p.evaluate(()=>emit({prompt:'Example',serial:100}))
   assert.equal(await ask(true),false)
   await p.evaluate(()=>emit({expiredPrompt:100}))
   assert.equal(await ask(true),true)
   await click('page:4');await click('category:1')
   await release.click();assert.equal((await last()).prefs.idleView,false)
   await release.click()
   const select=p.locator('[data-field=pace]')
   await select.selectOption('3')
   assert.equal((await last()).prefs.pace,3)
   assert.equal((await last()).interval,1)
   await p.evaluate(()=>{
    document.querySelector('[data-field=pace]').focus()
    window.heldNode=document.activeElement
    emit({cadenceSeconds:1,cadenceCosts:Array.from({length:8},(_,i)=>i===7?{cpu:1.55,private:80,working:120,n:5}:null)})
   })
   assert.equal(await p.evaluate(()=>document.activeElement===heldNode),true)
   assert.match(await p.locator('[data-pace-cost="7"]').innerText(),/1.55%/)
   assert.ok(await p.evaluate(()=>[...document.querySelectorAll('.paceGrid span')].every(e=>e.scrollWidth<=e.clientWidth+1)))
   if(process.env.PULSE_REPORT)await p.screenshot({path:process.env.PULSE_REPORT+'/monitor-'+lang+'.png'})
   await click('speed');await click('interval:5')
   assert.equal((await last()).prefs.pace,0)
   assert.equal((await last()).interval,5)
   await click('speed');await click('pace:2')
   assert.equal((await last()).prefs.pace,2)
   assert.equal((await last()).interval,2)
   await click('page:2');await click('sub:11')
   await p.evaluate(()=>{window.originalTerminal=window.Terminal;window.Terminal=undefined})
   await click('vtNew')
   assert.equal(await p.evaluate(()=>sent.some(e=>e.cmd==='terminalModule')),true)
   await click('page:0');await click('distro:1')
   await p.evaluate(()=>{window.Terminal=window.originalTerminal;emit({terminalAvailable:true})})
   assert.equal(await p.evaluate(()=>sent.some(e=>e.cmd==='console')),false)
   await click('page:0');await click('distro:0');await click('sub:11')
   await p.evaluate(()=>{window.Terminal=undefined})
   await click('vtNew')
   await p.evaluate(()=>{window.Terminal=window.originalTerminal;emit({terminalAvailable:true})})
   const session=await p.evaluate(()=>sent.findLast(j=>j.cmd==='console'&&j.op==='open'))
   assert.equal(session.machine,'Test')
   await p.evaluate(({id,hex})=>{
    window.node=document.querySelector('#termSlot .xterm')
    let hide=true
    Object.defineProperty(document,'hidden',{configurable:true,get:()=>hide})
    document.dispatchEvent(new Event('visibilitychange'))
    emit({console:{id,online:true,hex}})
    hide=false;document.dispatchEvent(new Event('visibilitychange'))
   },{id:session.id,hex:Buffer.from('test\r\n').toString('hex')})
   await p.waitForFunction(()=>sent.some(j=>j.cmd==='console'&&j.op==='ack'))
   assert.ok(await p.evaluate(()=>node&&node===document.querySelector('#termSlot .xterm')&&sent.filter(j=>j.cmd==='console'&&j.op==='open').length===1&&!sent.some(j=>['start','stop','resume','keep'].includes(j.cmd))))
   await p.evaluate(()=>emit({rendererRestored:[{id:12,machine:'Test',folder:'~',shell:'sh'}]}))
   await click('vtSelect:12')
   await p.evaluate(()=>emit({console:{id:12,online:true,hex:'410d0a'}}))
   await p.waitForFunction(()=>sent.some(e=>e.id===12&&e.cmd==='console'&&e.op==='ack'))
   assert.equal(await p.evaluate(()=>sent.filter(e=>e.cmd==='console'&&e.op==='open').length),1)
   await click('vtNew')
   assert.equal(await p.evaluate(()=>sent.findLast(e=>e.cmd==='console'&&e.op==='open').id),13)
   await click('page:0')
   assert.equal(await ask(true),false)
   assert.deepEqual(errors,[])
   await p.close()
  }
  console.log('Monitoring presets, fixed-interval migration, compact costs, safe opt-in Overview release, and terminal continuity passed.')
 }finally{await b.close()}
})().catch(e=>{console.error(e);process.exitCode=1})
