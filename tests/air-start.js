const {load,open}=require('./air-fixture')
const assert=require('node:assert/strict')
async function run(b,lang){
 const {p,emit,errors,click}=await load(b,{lang,width:1075,theme:lang?'dark':'light',page:6})
 const path='D:\\Tools\\My Client.exe'
 await p.evaluate(path=>emit({config:{...cfg,startup:[{path,on:true,delay:5}]}}),path)
 await emit({sources:{apps:[],external:[
  {name:'Sample',source:'HKCU · Run',on:true,editable:true,canToggle:true,target:path.toUpperCase()},
  {name:'Independent',source:'HKCU · Run',on:true,editable:true,canToggle:true,target:'D:\\Other\\My Client.exe'},
  {name:'Not active',source:'HKCU · Run',on:false,canToggle:true,target:path},
  {name:'Shared service',source:'HKLM · Run',on:true,adminToggle:true,target:'D:\\Tools\\Shared.exe'},
  {name:'Protected',source:'System',on:true,reason:'protected'}],
 tasks:[{name:'Log in',on:true,editable:true,image:path,delay:'PT5S'},
 {name:'On Boot',on:true,editable:false,image:path,boot:true,delay:'PT5S'}]}})
 assert.equal(await p.locator('.akMulti').count(),2)
 // Windows may present a 660 px wide frame at 200% zoom. Always retain a
 // readable target and visible actions even when the sidebar changes sides.
 for(const width of [330,390,490,556,680,820,1075]){
    await p.setViewportSize({width,height:750})
    const geometry=await p.evaluate(()=>{
      const all=q=>[...document.querySelectorAll(q)]
      const viewport=document.querySelector('.tablearea')
      const clearance=viewport.getBoundingClientRect().right
      const names=all('.treeleaf .namecell').map(el=>el.clientWidth)
      const labels=all('.treeleaf .labelStack').map(el=>el.clientWidth)
      const actions=all('.treeleaf .treeActions :is(button,input)').filter(el=>el.offsetWidth)
      return {
        names:Math.min(...names),labels:Math.min(...labels),
        visible:actions.length&&actions.every(el=>el.getBoundingClientRect().right<=clearance+1),
        overflow:viewport.scrollWidth-viewport.clientWidth,
        heading:document.querySelector('.pageHeading').clientWidth,
        nav:document.querySelector('.rail').scrollWidth-document.querySelector('.rail').clientWidth
      }
    })
    const info=JSON.stringify({width,lang,...geometry})
    assert.ok(geometry.names>=80&&geometry.labels>=46&&geometry.heading>=67,info)
    assert.ok(geometry.visible&&geometry.overflow<=1&&geometry.nav<=1,info)
 }
 assert.equal(await p.locator('.treeleaf').filter({hasText:'Sample'}).locator('.labelStack>.cut').first().textContent(),'Sample')
 const sent=()=>p.evaluate(()=>window.sent.filter(m=>m.cmd==='flow'||m.cmd==='startup').length)
 const row=p.locator('.treeleaf').filter({hasText:'Not active'})
 const before=await sent()
 await row.locator('[data-switch]').click()
 assert.equal(await sent(),before)
 await p.locator('[data-field="startupState"]').selectOption('5')
 assert.equal(await p.locator('.akMulti').count(),3)
 assert.equal(await p.locator('.treeleaf').count(),3)
 await p.locator('.treeleaf').filter({hasText:'Sample'}).click({button:'right'})
 assert.ok(await p.locator('.akConflict').isVisible())
 assert.ok((await p.locator('.akConflict').innerText()).includes('Log in'))
 await p.keyboard.press('Escape')
 await p.locator('[data-field="startupState"]').selectOption('0')
 const lock=p.locator('.treeleaf').filter({hasText:'Shared service'}).locator('.readOnly')
 assert.match(await lock.getAttribute('aria-label'),/разрешениях|Permissions/)
 await p.locator('.treeleaf').filter({hasText:'Sample'}).locator('[data-switch]').click()
 assert.equal(await sent(),before+1)
 const last=await p.evaluate(()=>window.sent.findLast(m=>m.cmd==='flow'))
 assert.equal(last.enable,false);assert.equal(last.name,'Sample')
 // Compare the effective OS permission across all sign-in surfaces.
 const update=(issue,pulse=false)=>p.evaluate(({issue,pulse})=>emit({config:{...cfg,pulse,pulseIssue:issue}}),{issue,pulse})
 const action=key=>p.locator('[data-a="'+key+'"]').first().click()
 const commands=()=>p.evaluate(()=>window.sent.filter(m=>m.cmd==='pulse'))
 await p.mouse.move(1,1)
 await update('disabled')
 const self=p.locator('.treeleaf').filter({hasText:'Airkeep'}).first()
 assert.equal(await self.locator('.readOnly').count(),1)
 await self.locator('.readOnly').click()
 assert.match(await p.locator('.dialog').innerText(),/Диспетчере задач|Task Manager/)
 await p.keyboard.press('Escape')
 await action('page:4')
 assert.match(await p.locator('[data-login-blocked]').innerText(),/Откл|Blocked/)
 assert.equal(await p.locator('[data-switch="pulse"]').count(),0)
 for(const state of ['conflict','unknown']){
    await update(state)
    assert.equal(await p.locator('[data-switch="pulse"]').count(),0)
    assert.match(await p.locator('[data-login-blocked]').innerText(),state==='conflict'?/Конфликт|Conflict/:/Нет данных|Unverified/)
 }
 await update('disabled')
 await action('page:3')
 await emit({studio:{},windows:[]})
 await p.locator('#pulse-studio [data-move="1"]').first().click()
 await p.waitForSelector('#pulse-studio [data-login-blocked]')
 assert.equal(await p.locator('#pulse-studio [data-native="pulse"]').count(),0)
 assert.deepEqual(await commands(),[])
 await p.mouse.move(1,1)
 await update('',true)
 await p.locator('#pulse-studio [data-native="pulse"]').click()
 assert.deepEqual(await commands(),[{cmd:'pulse',value:false}])
 assert.deepEqual(errors,[])
 console.log('Startup risk filter, permissions, same basename, task, duplicate guard, disable path',lang)
 await p.close()
}
;(async()=>{const b=await open()
 try{for(const lang of [0,1])await run(b,lang)}finally{await b.close()}
})().catch(e=>{console.error(e);process.exitCode=1})
