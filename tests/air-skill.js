// Run the actual examples shipped to agents. The test broker uses an isolated
// volatile hive, never an installed key, a real notification or a live website.
'use strict'
const assert=require('node:assert/strict')
const fs=require('node:fs')
const {start,sessions}=require('./mail-fixture')
const root='skills/airkeep-mcp/'
const read=file=>fs.readFileSync(root+file,'utf8').replace(/\r\n/g,'\n')
const skill=read('SKILL.md'),meta=read('agents/openai.yaml')
const calls=[...read('references/examples.md').matchAll(/```json\n([^`]*)```/g)].map(m=>JSON.parse(m[1]))
assert.equal(calls.length,11)
assert.match(skill,/^---\nname: airkeep-mcp\ndescription: "[^"]+"\n---/)
assert.match(meta,/default_prompt: .*?\$airkeep-mcp/)
assert(!/\bTODO\b|(?:aka|wpm)_[A-Za-z0-9]{12}/.test(skill+meta+JSON.stringify(calls)))
const done=new Set()
function invoke(client,index,params={}){
 const call=JSON.parse(JSON.stringify(calls[index]),(_,v)=>{
   if(typeof v!=='string'||!v.startsWith('$'))return v
   assert(Object.hasOwn(params,v.slice(1)),v)
   return params[v.slice(1)]
 })
 done.add(index)
 return client.invoke(call.name.replace(/^pulse_mail_/,''),call.arguments)
}
async function actions(){
 const hub=start(true,'',true),ask=hub.ask
 assert.equal(await ask({op:'skillSeed'}),true)
 const id=n=>'c'+n.toString(16).padStart(32,'0')
 const permits=await ask({op:'add',name:'Review',explore:true,navigate:true,propose:true,grants:{[id(1)]:[id(12)]}})
 const viewer=await ask({op:'add',name:'Viewer',explore:false,navigate:false,propose:false,grants:{[id(1)]:[id(12)]}})
 assert(permits.issued&&viewer.issued)
 const team=start(false,permits.issued,true),check=start(false,viewer.issued,true)
 const tools=await team.init(),reads=await check.init()
 assert.match(team.instructions,/airkeep_inspect_interface/)
 assert.match(team.instructions,/airkeep_propose_actions/)
 assert.match(team.instructions,/airkeep-mcp/)
 assert(!team.instructions.includes(permits.issued))
 assert(!/inspect_interface|propose_workflow|visit_section|propose_actions/.test(check.instructions))
 assert(!tools.includes('pulse_summary')&&!reads.includes('airkeep_inspect_interface'))
 for(const call of calls.slice(0,9))assert(tools.includes(call.name))
 assert.equal(await invoke(team,0),false)
 for(const desktop of [false,true]){
    const {batch}=await ask({op:'scan',desktop,write:false,journey:true})
    const offered=await ask({op:'share',batch,client:permits.client,minutes:1,journey:true})
    assert.equal(offered.code,'ok')
    const page=await invoke(team,0),{session,screen}=page
    assert(page.journey&&page.canPropose&&page.remainingVisits===8&&page.remainingSeconds>0)
    const result=await invoke(team,1)
    assert.equal(result.elements.length,1)
    const [item]=result.elements
    assert.equal(item.label,'Orders')
    assert.deepEqual(item.actions,['visit'])
    assert.equal(item.role,desktop?'tab':'link')
    assert((await invoke(team,2,{session,screen,section:item.id})).queued)
    assert.equal((await invoke(team,0)).pending,true)
    assert.equal((await ask({op:'poll'})).op,'visit')
    assert.equal((await ask({op:'arrive'})).code,'screen')
    const next=await invoke(team,0)
    assert.equal(session,next.session);assert.notEqual(screen,next.screen)
    assert.equal(next.trail.at(-1).label,'Orders')
    const amount=next.elements.find(e=>e.label==='Amount'&&e.actions.includes('read')).id
    const reply=await invoke(team,3,{session,amount})
    assert(reply.submitted&&!reply.executed&&!reply.saved&&reply.localReview)
    assert.equal((await ask({op:'poll'})).steps.length,2)
    assert.equal((await ask({op:'take',batch})).steps[1].waitSeconds,12)
 }
 const {batch,items}=await ask({op:'scan',desktop:false,write:true})
 const elements=items.filter(e=>['button','number'].includes(e.role)).map(e=>({id:e.id,label:e.role==='button'?'Refresh':'Total'}))
 assert.equal((await ask({op:'share',batch,client:permits.client,minutes:1,elements})).code,'ok')
 const local=await invoke(team,0)
 const pick=label=>local.elements.find(e=>e.label===label).id
 assert((await invoke(team,4,{session:local.session,refresh:pick('Refresh'),total:pick('Total')})).submitted)
 assert.equal((await ask({op:'poll'})).steps[1].condition,'changed')
 await ask({op:'cancel'})
 for(const client of [check,team]){
    const catalog=await invoke(client,5)
    assert.equal(catalog.total,1)
    assert.equal(catalog.connections[0].alias,'orders')
    assert.deepEqual(catalog.connections[0].controls.map(c=>c.tag),['count'])
    const validation=await invoke(client,6,catalog)
    assert(validation.valid&&!validation.changes&&validation.disabled&&!validation.executed)
    assert.equal(validation.canPropose,client===team)
    const report=await invoke(client,7,validation)
    assert(report.valid&&report.review.disabled&&!report.queued)
    const proposal=await invoke(client,8,validation)
    if(client===check)assert.equal(proposal,false)
    else assert(proposal.queued&&!proposal.applied)
 }
 await team.close();await check.close();await hub.close()
}
async function notifications(){
 const hub=start(true)
 const key=await hub.ask({op:'add',name:'Build',mask:27})
 const agent=start(false,key.issued)
 await agent.init()
 assert(!agent.instructions?.includes('airkeep_inspect_interface'))
 const sent=await invoke(agent,9)
 assert(sent.queued)
 assert((await invoke(agent,10,{message:sent.id})).updated)
 const list=await agent.invoke('list')
 assert.equal(list.items.length,1)
 assert.equal(list.items[0].progress,100)
}
;(async()=>{
 try{
    await actions();await notifications()
    assert.equal(done.size,calls.length)
    console.log(calls.length+' bundled MCP examples passed against temporary stdio clients, including navigation, selected controls, grants and a private update')
 }finally{for(const proc of [...sessions].reverse())await proc.close()}
})().catch(err=>{console.error(err);process.exitCode=1})
