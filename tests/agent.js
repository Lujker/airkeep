// The fixture redirects HKCU to a volatile key before enabling the MCP endpoint.
const {spawnSync}=require('node:child_process')
const assert=require('node:assert/strict')
const rpc=(method,id,params)=>({jsonrpc:'2.0',method,id,params})
const requests=[
 rpc('initialize',1,{protocolVersion:'2025-11-25',capabilities:{},clientInfo:{name:'Pulse-Test',version:'1'}}),
 rpc('notifications/initialized'),rpc('tools/list',2),
 rpc('tools/call',3,{name:'pulse_summary',arguments:{}}),
 rpc('tools/call',4,{name:'invalid',arguments:{}}),rpc('ping',5),
 rpc('tools/call',6,{name:'pulse_check_optimization',arguments:{}})
]
const child=spawnSync(process.env.PULSE_WIDGET||'build/widget.exe',['--test-stdio'],{input:requests.map(j=>JSON.stringify(j)+'\n').join(''),encoding:'utf8',timeout:15000})
assert.equal(child.status,0,child.stderr)
const res=child.stdout.trim().split('\n').map(line=>JSON.parse(line))
assert.deepEqual(res.map(j=>j.id),[1,2,3,4,5,6])
assert.equal(res[0].result.protocolVersion,'2025-11-25')
assert.equal(res[1].result.tools.length,10)
assert.equal(res[1].result.tools.at(-5).name,'pulse_propose_workflow')
const summary=JSON.parse(res[2].result.content[0].text)
assert.ok(summary.revision&&summary.profiles.length===6)
assert.deepEqual(summary.profiles.map(p=>p.preset),['Original','Work','Development','Gaming','Eco','Night'])
assert.equal(summary.profiles[3].index,3)
assert.equal(res[3].result.isError,true)
assert.deepEqual(res[4].result,{})
assert.deepEqual(JSON.parse(res[5].result.content[0].text),{available:false,queued:false})
// Replay the documented branch through the isolated stdio fixture.
const example=JSON.parse(require('node:fs').readFileSync('docs/guides/access.md','utf8').split('```json')[1].split('```')[0])
example.revision=summary.revision
const submit=rpc('tools/call',6,{name:'pulse_propose_workflow',arguments:example})
const roundTrip=spawnSync(process.env.PULSE_WIDGET||'build/widget.exe',['--test-stdio'],{input:[...requests.slice(0,2),submit,submit,requests[3]].map(j=>JSON.stringify(j)+'\n').join(''),encoding:'utf8',timeout:15000})
assert.equal(roundTrip.status,0,roundTrip.stderr)
const [,proposal,repeat,after]=roundTrip.stdout.trim().split('\n').map(line=>JSON.parse(line).result)
const draft=JSON.parse(proposal.content[0].text)
assert.ok(draft.queued&&!draft.applied)
assert.equal(repeat.isError,true)
const state=JSON.parse(after.content[0].text)
assert.equal(state.draftPending,true)
assert.equal(state.revision,summary.revision)
assert.deepEqual(state.rules,summary.rules)
const advanced={...example,requestId:'typed-1',steps:[
 {kind:'probe',name:'CPU',sensor:'cpu',out:'load',okTo:1},
 {kind:'compare',name:'High',arg:'load',value:60,op:'ge',out:'high',okTo:2},
 {kind:'branch',name:'Route',arg:'high',okTo:3,failTo:4},
 {kind:'note',name:'CPU {load}%',format:true,okTo:-1},
 {kind:'log',name:'CPU {load}%',format:true,okTo:-1}
]}
const attempt=(arg,name='pulse_propose_workflow')=>{
 const input=[...requests.slice(0,2),rpc('tools/call',7,{name,arguments:arg})].map(j=>JSON.stringify(j)+'\n').join('')
 const result=spawnSync(process.env.PULSE_WIDGET||'build/widget.exe',['--test-stdio'],{input,encoding:'utf8',timeout:15000})
 assert.equal(result.status,0,result.stderr)
 return JSON.parse(result.stdout.trim().split('\n').at(-1)).result
}
assert.equal(JSON.parse(attempt(advanced).content[0].text).queued,true)
assert.equal(summary.canvas.manualTrigger,7)
assert.equal(summary.capabilities.directExecution,false)
assert.equal(summary.capabilities.requestActions,false)
assert.deepEqual(summary.capabilities.triggers,['login','daily','service','memory','app','resume','wsl','manual','system'])
const sources=[
 {trigger:'login',beforeQueue:true},{trigger:'daily',time:'10:15'},{trigger:'service',triggerService:'DemoService'},
 {trigger:'memory',threshold:80},{trigger:'app',triggerApp:'Demo.exe'},{trigger:'resume'},
 {trigger:'wsl',triggerMachine:'PrivateDemoWSL'},{trigger:'manual'},{trigger:'system',event:'cpu',eventValue:80}
]
for(const [i,data] of sources.entries()){
 const response=attempt({...advanced,...data},'pulse_check_workflow')
 assert.ok(!response.isError,'Source '+i+' failed')
 const report=JSON.parse(response.content[0].text)
 assert.equal(report.trigger,i)
 assert.equal(report.source,i===6?'wsl':'windows')
 assert.equal(report.forecast.executed,false)
 if(!i)assert.equal(report.beforeQueue,true)
 assert.ok(!response.content[0].text.includes('PrivateDemoWSL'))
}
assert.equal(JSON.parse(attempt({...advanced,trigger:'service',triggerMachine:'Demo',triggerService:'system/demo.service'},'pulse_check_workflow').content[0].text).source,'wsl')
for(const data of [{trigger:'service'},{trigger:'wsl'},{trigger:'wsl',triggerMachine:'docker-desktop'},
 {trigger:'manual',triggerMachine:'Demo'},{trigger:'daily',time:'24:01'},{trigger:'resume',beforeQueue:true}]){
 assert.equal(attempt({...advanced,...data},'pulse_check_workflow').isError,true)
}
assert.deepEqual(summary.capabilities.connections,[])
assert.deepEqual(Object.keys(summary.capabilities.contract).sort(),[...summary.capabilities.kinds].sort())
assert.equal(summary.capabilities.contract.browser.executor,'webview2')
assert.equal(summary.capabilities.contract.desktop.executor,'uia')
assert.equal(summary.capabilities.contract.compare.output,'boolean')
assert.equal(attempt({...advanced,steps:advanced.steps.map(s=>({...s,hidden:'secret'}))}).isError,true)
assert.equal(attempt({...advanced,steps:advanced.steps.map(s=>({...s,payload:'not a channel'}))}).isError,true)
assert.equal(summary.canvas.contextStartsWorkflow,false)
const manual={...advanced,trigger:'manual',folders:['AI','Services'],canvasHost:'Demo'}
assert.equal(JSON.parse(attempt(manual).content[0].text).queued,true)
assert.equal(attempt({...manual,folders:['a/b']}).isError,true)
const wrap=steps=>[{kind:'sub',name:'Group',okTo:-1,parts:[{name:'Private name',startAt:0,steps}]}]
const nested={...manual,steps:wrap(wrap(manual.steps))}
const optimized={...advanced,trigger:'system',event:'game',eventApp:'PrivateGame.exe',steps:[
 {kind:'tune',name:'Private action',tune:'profile',level:3,minutes:15,okTo:-1}
]}
const review=JSON.parse(attempt(optimized,'pulse_check_workflow').content[0].text)
assert.ok(review.review.disabled&&review.review.localApproval&&!review.queued)
assert.equal(review.review.after,1)
assert.ok(!JSON.stringify(review).includes('Private'))
assert.equal(review.steps[0].setting,'profile')
assert.equal(attempt({...optimized,event:'file',eventApp:'C:\\private.txt'},'pulse_check_workflow').isError,true)
assert.equal(attempt({...optimized,revision:'old'},'pulse_check_workflow').isError,true)
assert.equal(attempt({...optimized,steps:[{...optimized.steps[0],tune:'priority',subject:'private.exe'}]},'pulse_check_workflow').isError,true)
assert.equal(attempt({...optimized,steps:[{...optimized.steps[0],tune:'awake',level:0,minutes:900}]},'pulse_check_workflow').isError,true)
const checked=JSON.parse(attempt(nested,'pulse_check_workflow').content[0].text)
assert.equal(checked.forecast.executed,false)
assert(checked.forecast.trace.some(([loc,code])=>loc==='1/1/3'&&code==='no'))
const forecast=sample=>JSON.parse(attempt({...manual,sample},'pulse_check_workflow').content[0].text).forecast
assert.deepEqual(forecast({cpu:76}).trace.map(x=>x[1]),['ok','ok','yes','assumed'])
assert.deepEqual(forecast({cpu:12}).trace.map(x=>x[1]),['ok','ok','no','ok'])
assert.equal(forecast({outcome:'timeout',target:0}).ok,false)
assert.equal(forecast({outcome:'cancel',target:1}).cancelled,true)
assert.equal(checked.valid,true);assert.equal(checked.queued,false)
assert.equal(checked.steps[0].parts[0].steps[0].parts[0].steps.length,5)
assert.ok(!JSON.stringify(checked).includes('Private name'))
assert.equal(JSON.parse(attempt(nested).content[0].text).queued,true)
assert.equal(attempt({...manual,steps:wrap(wrap(wrap(nested.steps)))}).isError,true)
assert.equal(attempt({...manual,folders:['a','b','c','d','e']}).isError,true)
advanced.steps[2].arg='load'
assert.equal(attempt(advanced).isError,true)
console.log('MCP stdio, disabled proposal, typed branch and invalid input rejection passed')
