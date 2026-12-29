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
assert.equal(res[1].result.tools.length,12)
assert.equal(res[1].result.tools.at(-5).name,'pulse_propose_workflow')
const summary=JSON.parse(res[2].result.content[0].text)
assert.ok(summary.revision&&summary.profiles.length===0)
assert.ok(!res[1].result.tools.some(t=>t.name==='pulse_propose_profile'))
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
{
 const probe=structuredClone(advanced)
 probe.steps[1]={...probe.steps[1],op:'outside',value:25,upper:80}
 const test=sample=>attempt({...probe,sample},'pulse_check_workflow')
 for(const val of [25,80,81]){
   const report=JSON.parse(test({inputs:{load:val}}).content[0].text)
   assert.equal(report.forecast.trace.at(-1)[0],val===81?'4':'5')
   assert.equal(report.forecast.executed,false)
   assert.ok(!('variables' in report.forecast)&&!('frames' in report.forecast))
 }
 assert(test({inputs:{load:true}}).isError)
 assert(test({inputs:{unrelated:18}}).isError)
 assert(test({target:2,targetPath:'3'}).isError)
 probe.steps[1].upper=1
 assert(test({}).isError)
}
const watch={revision:summary.revision,requestId:'watch-test',minimumGiB:12,time:'12:00',language:'en'}
const forecastWatch=(arg)=>attempt(arg,'pulse_storage_watch')
const check=JSON.parse(forecastWatch(watch).content[0].text)
assert.ok(!check.draft&&!check.queued&&check.systemDrive&&check.readOnly)
assert.equal(check.low.executed,false)
assert.equal(check.enough.executed,false)
assert.notDeepEqual(check.low.trace,check.enough.trace)
assert.equal(JSON.parse(forecastWatch({...watch,queue:true}).content[0].text).queued,true)
for(const invalid of [{minimumGiB:0},{minimumGiB:10.5},{time:'23:99'},{folder:'private'},{language:'code'},{queue:'yes'}])
 assert.equal(forecastWatch({...watch,...invalid}).isError,true)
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
 {kind:'tune',name:'Private action',tune:'pace',level:5,minutes:15,okTo:-1}
]}
const review=JSON.parse(attempt(optimized,'pulse_check_workflow').content[0].text)
assert.ok(review.review.disabled&&review.review.localApproval&&!review.queued)
assert.equal(review.review.after,1)
assert.ok(!JSON.stringify(review).includes('Private'))
assert.equal(review.steps[0].setting,'pace')
assert.equal(attempt({...optimized,steps:[{...optimized.steps[0],tune:'profile',level:3}]},'pulse_check_workflow').isError,true)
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

// Shared interactions expose no local destination, input, selector or observed value.
// Every invocation gets an isolated HKCU. Stable IDs let us round-trip the real
// response across processes without ever calling a website or desktop app.
function interactionCalls(calls,version='2025-11-25'){
 const modern=version==='2026-07-28'
 const extra=modern?{_meta:{'io.modelcontextprotocol/protocolVersion':version,'io.modelcontextprotocol/clientCapabilities':{}}}:{}
 const all=[...modern?[rpc('server/discover',1,extra)]:[rpc('initialize',1,{...requests[0].params,protocolVersion:version}),requests[1]],
   ...calls.map(([name,args],i)=>rpc('tools/call',i+2,{name,arguments:args,...extra}))]
 const child=spawnSync(process.env.PULSE_WIDGET||'build/widget.exe',['--test-actions'],{
   input:all.map(j=>JSON.stringify(j)+'\n').join(''),encoding:'utf8',timeout:30000,maxBuffer:2**21})
 assert.equal(child.status,0,child.stderr)
 assert.doesNotMatch(child.stdout,/private(?!_webview)|internaleditor|customer|send charge|not_shared|not_enabled|#option|#orders|#file|#submit|screenShot/i)
 const [first,...lines]=child.stdout.trim().split('\n').map(s=>JSON.parse(s).result)
 if(modern){
    assert.ok(first.supportedVersions.includes(version)&&first.capabilities.tools)
    for(const result of [first,...lines]){
       assert.equal(result.resultType,'complete')
       assert.equal(result._meta['io.modelcontextprotocol/serverInfo'].name,'airkeep')
    }
 }else assert.equal(first.protocolVersion,version)
 assert.equal(lines.length,calls.length)
 return lines.map((result,i)=>{
    const text=result.content[0].text
    const name=calls[i][0]
    if(!['pulse_interaction_catalog','pulse_check_interaction'].includes(name))
       return result.isError?{denied:true}:JSON.parse(text)
    const value=JSON.parse(text)
    if(version==='2025-03-26')assert.equal(result.structuredContent,undefined)
    else assert.deepEqual(result.structuredContent,value)
    assert.equal(value.executed,false);assert.equal(value.queued,false);assert.equal(value.localReview,true)
    assert.equal(!!result.isError,value.valid===false)
    return value
 })
}
{
 const list='pulse_interaction_catalog',check='pulse_check_interaction',summary='pulse_summary'
 const ref=i=>'c'+i.toString(16).padStart(32,'0')
 for(const t of res[1].result.tools.filter(t=>[list,check].includes(t.name))){
    assert.equal(t.annotations.readOnlyHint,true);assert.equal(t.annotations.openWorldHint,false)
    assert.equal(t.inputSchema.additionalProperties,false)
 }
 const [a,m,solo]=interactionCalls([[list,{}],[summary,{}],[list,{kind:'browser'}]])
 assert.equal(a.total,10);assert.equal(a.nextOffset,8)
 assert.equal(a.connections.length,8);assert.equal(a.revision,m.revision)
 assert.equal(solo.total,1)
 const [site]=solo.connections
 assert.equal(site.alias,'orders')
 assert.deepEqual(site.controls.map(t=>t.op),['fill','rows','select'])
 assert.deepEqual(site.controls.map(t=>t.tag),['filter','count',undefined])
 assert.equal(m.capabilities.connections.find(x=>x.alias==='orders').controls.length,3)
 for(const n of [13,14,15,16])assert.ok(!JSON.stringify([a,m]).includes(ref(n)))
 const revision=a.revision
 const snippets=['access.md','access.ru.md'].map(f=>JSON.parse(require('node:fs').readFileSync('docs/guides/'+f,'utf8').split('```json').at(-1).split('```')[0]))
 assert.deepEqual(snippets[0],snippets[1])
 const [docCheck]=interactionCalls([[check,{...snippets[0],revision}]],'2026-07-28')
 assert.ok(docCheck.valid&&docCheck.disabled)
 const siteStep={revision,connection:'orders',actions:['filter',ref(17),'count'],out:'total'}
 const windowStep={revision,connection:ref(2),actions:['active',ref(22)],out:'enabled',timeout:14}
 const [b,ready,win,warn]=interactionCalls([[list,{revision,offset:a.nextOffset}],[check,siteStep],[check,windowStep],[check,{...siteStep,actions:['filter','filter','count']}]])
 assert.equal(b.nextOffset,undefined);assert.equal(b.connections.length,2)
 assert.equal(new Set([...a.connections,...b.connections].map(c=>c.id)).size,10)
 for(const result of [ready,win,warn]){
    assert.equal(result.valid,true);assert.equal(result.disabled,true);assert.equal(result.draft.trigger,'manual')
    assert.equal(result.draft.revision,revision)
 }
 assert.equal(ready.changes,true);assert.equal(ready.repeatsWrite,false);assert.equal(warn.repeatsWrite,true)
 assert.equal(ready.lastIntegerPosition,3); assert.equal(win.lastIntegerPosition,1)
 assert.equal(win.ordered[0].result,'0_or_1');assert.equal(win.changes,false)
 assert.deepEqual(ready.draft.steps[0].actions,[ref(11),ref(17),ref(12)])
 assert.equal(win.draft.steps[0].timeout,14)
 const spoof=structuredClone(ready.draft);spoof.steps[0].actions.push(ref(16))
 const across=structuredClone(ready.draft);across.steps=[win.draft.steps[0],ready.draft.steps[0]]
 across.steps[0].okTo=1;across.requestId='across-apps'
 const [verified,hidden,denied,before,submission,twice,post]=interactionCalls([
    ['pulse_check_workflow',across],['pulse_check_workflow',spoof],['pulse_propose_workflow',spoof],
    [summary,{}],['pulse_propose_workflow',across],['pulse_propose_workflow',across],[summary,{}]])
 assert.equal(verified.valid,true);assert.equal(verified.review.disabled,true)
 assert.equal(verified.forecast.executed,false);assert.equal(verified.queued,false)
 assert.ok(hidden.denied&&denied.denied&&!before.draftPending)
 assert.equal(submission.queued,true);assert.equal(submission.applied,false);assert.ok(twice.denied)
 assert.ok(post.draftPending);assert.deepEqual(before.rules,post.rules)
 const badFields=[{revision:'old'},{connection:'absent'},{actions:['count',ref(16)]},{actions:[ref(13)]},{actions:[ref(14)]},{actions:[ref(15)]},
    {actions:[ref(21)]},{actions:['filter']},{actions:Array(21).fill('count')},{actions:[]},{actions:['click here']},{actions:[1]},
    {actions:[{op:'click'}]},{actions:['#x']},{actions:'count'},{out:'1x'},{url:'http://localhost'},{selector:'x'},{input:'x'},
    {queue:true},{timeout:1.75},{timeout:3601},{connection:ref(4)},{connection:ref(3)},{connection:ref(0)}]
 const deniedCalls=interactionCalls([...badFields.map(x=>[check,{...siteStep,...x}]),
    [list,{revision:'gone'}],[list,{offset:1}],[list,{kind:'exe'}],[list,{agent:true}],[list,{offset:12,revision}],[summary,{}]])
 assert.ok(!deniedCalls.pop().draftPending)
 for(const x of deniedCalls){assert.equal(x.valid,false);assert.ok(x.hint&&x.code&&!x.draft)}
 assert.equal(deniedCalls[0].code,'revision_changed')
 assert.equal(deniedCalls[2].code,'action_unavailable');assert.equal(deniedCalls[2].position,2)
 assert.equal(deniedCalls[7].code,'no_integer_output')
 for(const n of [22,23,24])assert.deepEqual(deniedCalls[n],deniedCalls[1])
 for(const version of ['2025-03-26','2025-06-18','2026-07-28']){
    const [legacy]=interactionCalls([[check,windowStep]],version)
    assert.equal(legacy.valid,true)
 }
 console.log('Interaction stdio: redaction, permissions, pagination, typed checks, combined draft, no execution and 4 protocol revisions passed')
}

// Modern requests are independent. Discovery is optional and cannot turn an
// unannotated call into an authorized action. A legacy handshake remains valid.
{
 const version='io.modelcontextprotocol/protocolVersion'
 const cap='io.modelcontextprotocol/clientCapabilities'
 const identity='io.modelcontextprotocol/clientInfo'
 const meta={[version]:'2026-07-28',[cap]:{},[identity]:{name:'client',version:'1'}}
 const test=[
   ['tools/list',{_meta:meta}],['server/discover',{_meta:meta}],
   ['tools/list',{}],['server/discover',{_meta:{[version]:meta[version]}}],
   ['tools/list',{_meta:{...meta,[version]:'2099-12-31'}}],['ping',{_meta:meta}],
   ['tools/list',{_meta:{...meta,[identity]:'ignored'}}],
   ['tools/call',{_meta:meta,name:'unknown',arguments:{}}],
   ['tools/call',{_meta:meta,name:'pulse_interaction_catalog',arguments:[]}],
   ['tools/call',{_meta:meta,name:'pulse_interaction_catalog',arguments:{kind:'unknown'}}],
   ['tools/list',{_meta:meta,cursor:'stale'}],['tools/list',{_meta:{...meta,[cap]:null}}]
 ]
 const all=[...test.map(([name,params],i)=>rpc(name,i+21,params)),...requests.slice(0,3)]
 const child=spawnSync(process.env.PULSE_WIDGET||'build/widget.exe',['--test-stdio'],{input:all.map(j=>JSON.stringify(j)+'\n').join(''),encoding:'utf8',timeout:20000})
 assert.equal(child.status,0,child.stderr)
 const r=child.stdout.trim().split('\n').map(s=>JSON.parse(s))
 assert.equal(r.length,test.length+2)
 assert.equal(r[0].result.tools.length,12)
 assert.equal(r[1].result.resultType,'complete')
 assert.equal(r[4].error.code,-32022)
 assert.deepEqual(r[4].error.data,{requested:'2099-12-31',supported:['2026-07-28']})
 assert.equal(r[5].result.resultType,'complete')
 assert.equal(r[9].result.isError,true)
 for(const i of [2,3,6,7,8,10,11])assert.equal(r[i].error.code,-32602,i)
 assert.equal(r.at(-2).result.protocolVersion,'2025-11-25')
 assert.deepEqual(r.at(-1).result.tools,r[0].result.tools)
 console.log('Independent requests, malformed metadata, optional discovery and legacy fallback passed')
}
