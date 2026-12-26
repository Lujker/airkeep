// End-to-end contract: actual canvas request -> application validator/forecast
// vs the same workflow built independently by the opt-in stdio test client.
const {chromium}=require('playwright-core')
const {spawnSync}=require('node:child_process')
const {pathToFileURL}=require('node:url')
const assert=require('node:assert/strict')
const path=require('node:path')
const invoke=(op,body)=>{
 const out=spawnSync('build/widget.exe',[op],{input:body+'\n',encoding:'utf8',windowsHide:true,timeout:15000})
 assert.equal(out.status,0,out.stderr)
 return out.stdout.trim().split('\n').map(x=>JSON.parse(x))
}
const mcp=(name,args)=>{
 const messages=[
  {id:1,method:'initialize',params:{protocolVersion:'2025-11-25'}},
  {method:'notifications/initialized'},
  {id:2,method:'tools/call',params:{name,arguments:args}}
 ]
 const output=invoke('--test-stdio',messages.map(x=>JSON.stringify({jsonrpc:'2.0',...x})).join('\n'))
 const result=output.at(-1).result
 assert.ok(!result.isError,result.content[0].text)
 return JSON.parse(result.content[0].text)
}
const {revision}=mcp('pulse_summary',{})
const steps=[
 {name:'Profile CPU',kind:'probe',sensor:'cpu',out:'usage',okTo:1},
 {name:'Check',kind:'compare',arg:'usage',op:'lt',value:70,out:'free',okTo:2},
 {name:'Decide',kind:'branch',arg:'free',okTo:3,failTo:4},
 {name:'Ready',kind:'wait',gate:'net',delay:2,timeout:4,okTo:5,failTo:4},
 {name:'Fallback',kind:'log',okTo:-1},
 {name:'Memory',kind:'wait',gate:'ram',limit:1000,timeout:3,okTo:-1,failTo:4}
]
const workflow={revision,requestId:'parallel-views',name:'Checks',trigger:'manual',startAt:0,steps}
const graph=steps.map(n=>({on:true,delay:0,limit:50,timeout:90,gate:'time',origin:'',args:'',machine:'',skip:false,...n}))
const rule={name:'Checks',t:7,graph,on:true,windows:true,limit:85,v:2,startAt:0,unit:'',a:2,next:-1,script:0,machine:'',c:0,time:'11:00'}
;(async()=>{
 const b=await chromium.launch({channel:process.env.PULSE_BROWSER||'msedge'})
 try{
  const p=await b.newPage({viewport:{width:1300,height:820}})
  p.setDefaultTimeout(5000)
  const errors=[]
  p.on('pageerror',e=>errors.push(e.message))
  await p.addInitScript(()=>{window.sent=[];window.chrome.webview={postMessage:o=>sent.push(o),addEventListener:(k,cb)=>window.emit=data=>cb({data})}})
  await p.goto(pathToFileURL(path.resolve('src/dashboard.html')).href)
  await p.addScriptTag({path:'src/studio.js'})
  const emit=o=>p.evaluate(x=>emit(x),o)
  await emit({init:{},page:-1,config:{known:true,lang:0,pulse:true,login:'On',machines:[],history:[],held:[],rules:[rule],flow:{steps:[],runs:[]}}})
  await p.locator('[data-a="page:3"]').first().click()
  await emit({studio:{}})
  const root=p.locator('#pulse-studio')
  await root.locator('button[data-move][aria-label=Checks]').click()
  await root.locator('.testRoute summary').click()
  for(const [cpu,online,freeMiB,outcome,target,want] of [
     [30,true,4000,'ok',0,'ok ok yes wait ok wait ok'],
     [76,true,4000,'ok',0,'ok ok no ok'],
     [30,false,4000,'ok',0,'ok ok yes wait timeout ok'],
     [30,true,500,'ok',0,'ok ok yes wait ok wait timeout ok'],
     [40,true,1000,'fail',3,'ok ok yes wait failed ok'],
     [40,true,1000,'cancel',3,'ok ok yes cancelled'],
     [40,true,1000,'timeout',1,'ok timeout']
  ]){
     await root.locator('[data-sample-cpu]').fill(String(cpu))
     await root.locator('[data-sample-free]').fill(String(freeMiB))
     await root.locator('[data-sample-net]').selectOption(online?'1':'0')
     await root.locator('.testRoute select').first().selectOption(outcome)
     await root.locator('[data-sample-index]').fill(String(target+1))
     await root.locator('[data-preview-route]').click()
     const req=await p.evaluate(()=>sent.findLast(x=>x.cmd==='forecast'))
     assert.ok(req)
     assert.equal(req.rule.t,7)
     assert.deepEqual(req.options,{cpu,memory:70,online,freeMiB,outcome,...(outcome!=='ok'?{target}:{})})
     const [forecast]=invoke('--test-forecast',JSON.stringify(req))
     const check=mcp('pulse_check_workflow',{...workflow,sample:req.options})
     assert.deepEqual(check.forecast,forecast)
     assert.equal(check.queued,false);assert.equal(forecast.executed,false)
     assert.equal('variables' in check.forecast,false)
     assert.equal(forecast.trace.map(x=>x[1]).join(' '),want)
     await emit({forecast:{id:req.id,valid:true,result:forecast}})
     assert.equal(await root.locator('.forecastStep').count(),forecast.trace.length)
     if(!online)assert.equal(forecast.seconds,6)
     if(freeMiB<1000)assert.equal(forecast.seconds,5)
     assert.match(await root.locator('[data-forecast]').innerText(),/Profile CPU/)
     if(process.env.PULSE_FORMS&&!online){
       await p.waitForTimeout(460)
       await p.screenshot({path:path.join(process.env.PULSE_FORMS,'forecast.png')})
     }
  }
  assert.deepEqual(errors,[])
  assert.equal(await p.evaluate(()=>sent.filter(x=>['studio','runManual','flow','connections'].includes(x.cmd)).length),0)
  console.log('Seven scenarios match across Edge, native engine and MCP. No writes, requests or execution.')
 }finally{await b.close()}
})()
