// Current Studio, never the archived legacy renderer. The fixture imitates a
// 1.11 profile and drives only the in-memory bridge on a file:// test page.
const {chromium}=require('playwright-core')
const {pathToFileURL}=require('node:url')
const path=require('node:path')
const assert=require('node:assert/strict')
const row=(name,patch={})=>({kind:'note',name,delay:0,limit:50,args:'',machine:'',origin:'',skip:false,gate:'time',timeout:90,on:true,...patch})
const scenario=(name,t=7,patch={})=>({v:1,name,t,a:2,c:0,next:-1,script:0,windows:true,machine:'',unit:'',time:'10:20',limit:80,
 on:true,graph:[row(name+'-1'),row(name+'-2',{delay:4,delivery:'silent'})],...patch})
const windows=[{id:'DemoService',name:'Demo service',mode:2,state:1}]
const ubuntu={name:'Ubuntu',managed:true,running:true,start:true,keep:true,recover:true,delay:23,boot:true,paused:true,revision:'one',
 plan:[{id:'system/demo.service',optional:false},{id:'user/worker.timer',optional:true}]}
const first=scenario('Manual')
const sleep=scenario('Wake',5,{on:false,canvasHost:'Missing',folders:['Tools','Morning']})
const old=scenario('Legacy',0,{beforeQueue:true,graph:[row('First',{delay:12,skip:true}),row('Off',{on:false}),row('Third',{gate:'cpu',limit:75})]})
const empty={name:'Alarm',windows:true,machine:'',t:3,c:2,a:2,next:-1,script:0,limit:70,on:false,unit:''}
const opaque=scenario('Unknown',7,{on:false,graph:[row('Opaque',{kind:'future',extra:{n:7}})]})
const cfg={known:true,lang:0,pulse:true,widget:true,login:'On',machines:[ubuntu,{...ubuntu,name:'Debian',revision:'two',paused:false,start:false,boot:false,plan:[]},
    {name:'docker-desktop',managed:false,running:false}],history:[],held:['Ubuntu'],selected:'Ubuntu',rules:[first,sleep,old,empty,opaque],
    flow:{steps:[row('Queue A',{delay:9}),row('Queue B',{on:false})],runs:[{id:'r',time:'2026-01-15 17:20:00',duration:250,status:'ok'}]},
    canvasState:{profile:'Eco',draft:true,rules:[{id:'r',allowed:true},{allowed:false},{allowed:true}],queue:[true,false]}}
;(async()=>{
 const b=await chromium.launch({channel:process.env.PULSE_BROWSER||'msedge'})
 try{
   const errors=[]
   const open=async(config,layout={})=>{
     const p=await b.newPage({viewport:{width:1480,height:910}})
     p.setDefaultTimeout(4500);p.on('pageerror',e=>{errors.push(e.message);console.error(e.stack)})
     await p.addInitScript(()=>{window.sent=[];window.chrome.webview={postMessage:o=>sent.push(o),addEventListener:(k,cb)=>window.emit=data=>cb({data})}})
     await p.goto(pathToFileURL(path.resolve('src/dashboard.html')).href)
     await p.addScriptTag({path:'src/studio.js'})
     const emit=o=>p.evaluate(x=>emit(x),o)
     await emit({init:{},page:-1,config})
     await p.locator('[data-a="page:3"]').first().click()
     const start=Date.now()
     await emit({windows});await emit({studio:layout})
     const r=p.locator('#pulse-studio'),act=a=>r.locator('[data-a="'+a+'"]').first().click()
     await r.locator('[data-node="1"]').waitFor()
     return {p,r,act,emit,ms:Date.now()-start,post:()=>p.evaluate(()=>sent.findLast(j=>j.cmd==='studio'))}
   }
   const {p,r,act,emit,post}=await open(cfg)
   const pick=async n=>r.locator('[data-move][aria-label="'+n+'"]').first().click()
   const field=k=>r.locator('[data-k="'+k+'"]').first()
   const card=n=>r.locator('[data-node]').filter({has:p.locator(':scope > .heading [aria-label="'+n+'"]')}).first()
   const trigger=field('trigger')
   assert.equal(await post(),undefined)
   await act('routes')
   const routes=await r.locator('.routes').innerText()
   assert.match(routes,/Before sign-in/)
   assert.match(routes,/MCP proposal/)
   assert.match(routes,/Skip · hold/)
   await r.locator('.routes [data-visit]').filter({hasText:'Manual'}).click()
   await field('context').selectOption('Ubuntu')
   assert.equal(await trigger.inputValue(),'Вручную')
   await trigger.selectOption('При входе')
   assert.match(await r.locator('aside').innerText(),/automatically/)
   await act('undo')
   assert.equal(await trigger.inputValue(),'Вручную')
   await act('apply')
   const moved=await post()
   assert.deepEqual(moved.rules,[{...first,canvasHost:'Ubuntu'},sleep,old,empty,opaque])
   assert.deepEqual(moved.steps,cfg.flow.steps)
   assert.deepEqual(moved.plans,[])
   const childTitle=n=>moved.layout.nodes.find(a=>a.title===n)
   assert.equal(childTitle('Wake').p,childTitle('Morning').id)
   assert.equal(childTitle('Morning').p,childTitle('Tools').id)
   assert.equal(childTitle('Tools').t,'frame')
   assert.equal(moved.layout.rules[childTitle('Ubuntu').id+'-'+childTitle('Manual').id].when,'ref')
   const current=structuredClone(cfg);current.rules=moved.rules
   await emit({studioResult:true,config:current,studio:{...moved.layout,token:1}})
   const manualId=moved.layout.nodes.find(n=>n.title==='Manual').id
   const anchors=moved.layout.nodes.filter(n=>[1,manualId].includes(n.id)).map(n=>({id:n.id,x:n.x,y:n.y}))
   const {p:p2,r:r2,post:again}=await open(current,{...moved.layout,token:1})
   assert.equal(await again(),undefined)
   for(const a of anchors){
      const xy=await r2.locator('[data-node="'+a.id+'"]').evaluate(el=>[parseFloat(el.style.left),parseFloat(el.style.top)])
      assert.deepEqual(xy,[a.x,a.y])
   }
   await r2.locator('[data-node="'+manualId+'"] .heading [data-move]').first().click()
   assert.equal(await r2.locator('[data-k="context"]').inputValue(),'Ubuntu')
   assert.equal(await r2.locator('[data-k="trigger"]').inputValue(),'Вручную')
   await p2.close()
   const idByName=n=>moved.layout.nodes.find(x=>x.title===n).id
   const uid=idByName('Ubuntu')
   // Visiting a card focuses the camera. Use the same fit gesture as a user.
   await act('fit')
   if(await r.locator('[data-fold="'+uid+'"]').getAttribute('aria-expanded')!=='true')await r.locator('[data-fold="'+uid+'"]').click()
   if(await r.locator('[data-fold="'+manualId+'"]').getAttribute('aria-expanded')!=='true')await r.locator('[data-fold="'+manualId+'"]').click()
   assert.equal(await r.locator('[data-node="1"].expanded').count(),1)
   assert.equal(await r.locator('[data-node="'+uid+'"].expanded').count(),1)
   const edge=idByName('Manual-1')+'-'+idByName('Manual-2')
   await r.locator('[data-edge="'+edge+'"]').first().dispatchEvent('pointerdown',{button:0})
   await act('cut');await act('undo')
   await r.locator('[data-edge="'+edge+'"]').first().dispatchEvent('pointerdown',{button:0})
   await act('between')
   await r.locator('[data-find]').fill('DemoService')
   await r.locator('[data-type=ws]').first().click()
   await act('apply')
   const service=await post()
   assert.equal(service.rules[0].t,7)
   assert.equal(service.rules[0].graph.length,3)
   const graph=service.rules[0].graph
   const serviceStep=graph[graph[service.rules[0].startAt].okTo]
   assert.equal(serviceStep.kind,'service')
   assert.equal(serviceStep.name,'DemoService')
   assert.equal(graph[serviceStep.okTo].name,'Manual-2')
   assert.equal(new Set(graph.map(row=>row.stepId)).size,3)
   assert.deepEqual(service.rules.slice(1),cfg.rules.slice(1))
   assert.deepEqual(service.plans,[])
   await emit({studioResult:false})
   await act('revert')
   const hot=r.locator('[data-node="1"] .heading button').first()
   const original=await hot.elementHandle()
   for(let i=0;i<20;i++)await emit({config:{...current,flow:{...current.flow,elapsed:i*50}}})
   assert.ok(await hot.evaluate((el,node)=>node===el,original),'live updates replaced the hovered control')
   assert.equal(await p.evaluate(()=>sent.filter(x=>['flow','runManual','profile','rules','boot'].includes(x.cmd)).length),0)
   await p.close()
   {
     // Import via the visible review path and check structural diff locally.
     const e=await open(cfg)
     const click=k=>e.p.locator('[data-a="'+k+'"]').first().click()
     await e.act('routes');await e.act('agentReview')
     const proposal={name:'Board review',v:2,windows:true,t:7,a:2,next:-1,script:0,c:0,machine:'',unit:'',time:'10:20',
        limit:80,startAt:0,on:false,canvasHost:'Ubuntu',folders:['Tools','Tests'],
        graph:[row('Nested',{kind:'sub',okTo:-1,parts:[{name:'Inner',on:true,startAt:0,v:2,graph:[row('Local content',{kind:'log',delay:4,okTo:-1})]}]})]}
     const agent={level:2,requests:false,path:'Pulse.exe',token:'batch-stamp',draft:{workflow:true,value:proposal,index:-1}}
     await e.emit({agent})
     const review=await e.p.locator('.agentDelta').textContent()
     assert.ok(review.includes('Tools / Tests')&&review.includes('Ubuntu')&&review.includes('› 1 /'))
     assert.ok(!review.includes('Local content'))
     await click('agentRequests')
     assert.deepEqual(await e.p.evaluate(()=>sent.filter(x=>x.cmd==='agent').at(-1).on),true)
     await click('agentDraft')
     assert.equal(await e.p.evaluate(()=>sent.filter(x=>x.cmd==='agent').at(-1).op),'review')
     await e.emit({agent:{...agent,review:true}})
     assert.equal(await e.post(),undefined)
     await e.act('apply')
     const approved=await e.post()
     assert.equal(approved.proposal,agent.token);assert.equal(approved.layout.proposal,undefined)
     assert.equal(approved.rules.length,cfg.rules.length+1)
     const draft=approved.rules.at(-1),box=approved.layout.nodes.find(z=>z.title==='Board review')
     assert.equal(draft.t,7);assert.equal(draft.on,false);assert.equal(draft.graph[0].parts[0].graph[0].delay,4)
     assert.equal(approved.layout.nodes.find(z=>z.id===box.p).title,'Tests')
     assert.equal(approved.layout.rules[approved.layout.nodes.find(t=>t.host==='Ubuntu').id+'-'+box.id].when,'ref')
     assert.ok(!await e.p.evaluate(()=>sent.some(t=>t.cmd==='flow')))
     await e.p.close()
   }
   const many=structuredClone(cfg)
   many.rules=Array.from({length:60},(_,i)=>scenario('Group '+i,i%3?7:0,{graph:Array.from({length:16},(_,j)=>row('Task '+i+' '+j))}))
   many.canvasState={rules:many.rules.map((_,i)=>({id:'r'+i,allowed:true})),queue:[true,true]}
   const large=await open(many)
   await large.act('atlas');await large.act('routes')
   assert.ok(await large.r.locator('.routes [data-visit]').count()>=60)
   await large.r.locator('.routes [data-visit]').filter({hasText:'Group 59'}).click()
   await large.p.keyboard.press('Escape')
   assert.equal(await large.post(),undefined)
   await large.act('arrange');await large.act('apply')
   const bigSave=await large.post()
   assert.ok(bigSave,'A large valid board must be saveable, not just viewable')
   assert.deepEqual(bigSave.rules,many.rules)
   assert.ok(JSON.stringify(bigSave).length>320000)
   assert.ok(Buffer.byteLength(JSON.stringify(bigSave.layout))<=420000)
   await large.emit({studioResult:true,config:many,studio:{...bigSave.layout,token:1}})
   assert.ok(await large.r.locator('[data-a=apply]').isDisabled())
   assert.ok(large.ms<7000,'large canvas mount took '+large.ms+'ms')
   assert.deepEqual(errors,[])
   console.log('Legacy, unknown fields, manual context, WSL hold, restart, insertion, wire undo and 1,020-node canvas passed. Mount '+large.ms+'ms.')
 }finally{await b.close()}
})()
