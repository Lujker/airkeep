const {open,load}=require('./air-fixture')
const {spawnSync}=require('node:child_process')
const assert=require('node:assert/strict')
const pristine={active:0,previous:0,rev:4,protected:[],hotkeys:false,warn:false,autoEco:false,threshold:85,duration:60,profiles:['Original','Work','Development','Gaming','Eco','Night'].map(name=>({name,skip:[],apps:false,optional:false,budget:0,refresh:0,trigger:'',value:''}))}
async function run(b,lang,trigger){
 const {p,click,emit,errors}=await load(b,{lang,width:1120,theme:lang?'dark':'light',page:4})
 await emit({modes:pristine,importedLimits:[],targets:[]})
 assert.equal(await p.locator('[data-a="category:9"]').count(),0)
 const profiles=structuredClone(pristine.profiles)
 const value=trigger==='app'?'editor.exe':'16:42'
 const target={...profiles[3],name:'Imported',budget:3000,apps:true,optional:true,refresh:5,trigger,value,skip:['svc']}
 profiles[3]=target
 const data={...pristine,profiles}
 const targets=[{id:'svc',name:'test.timer',kind:'unit',optional:true},{id:'protected',name:'essential.service',kind:'unit',lock:true}]
 await emit({modes:data,targets,importedLimits:[3]})
 await click('category:9')
 assert.equal(await p.locator('[data-a="previous:draft:3"]').isDisabled(),true)
 await click('previous:trigger:3')
 const req=await p.evaluate(()=>sent.findLast(j=>j.cmd==='mode'))
 assert.deepEqual(req,{cmd:'mode',op:'binding',rev:4,active:0,index:3,resume:false,field:'trigger'})
 profiles[3]={...target,trigger:'',value:'',airkeepPaused:{trigger,value,name:target.name}}
 await emit({modes:{...data,rev:5},targets,importedLimits:[3]})
 await p.locator('.akAffected summary').click()
 const info=await p.locator('.option-body').innerText()
 assert.ok(info.includes(value)&&info.includes('test.timer')&&!info.includes('essential.service'))
 await p.screenshot({path:'build/airkeep/previous-'+lang+'-'+trigger+'.png'})
 await click('previous:draft:3')
 await emit({studio:{token:5},canRestore:true})
 const root=p.locator('#pulse-studio')
 await root.locator('.testRoute summary').click()
 await root.locator('[data-preview-route]').click()
 const proposal=await p.evaluate(()=>sent.findLast(j=>j.cmd==='forecast').rule)
 assert.equal(proposal.on,false)
 assert.equal(proposal.t,trigger==='app'?4:1)
 assert.equal(trigger==='app'?proposal.triggerApp:proposal.time,value)
 const x=proposal.graph[0]
 assert.equal(x.kind,'tune')
 assert.equal(x.tune,'profile')
 assert.equal(x.profileName,'Imported')
 assert.equal(x.minutes,15)
 assert.ok(!await p.evaluate(()=>sent.some(j=>['runManual','studio','power'].includes(j.cmd))))
 if(process.env.PULSE_VALIDATE){
   const test=spawnSync(process.env.PULSE_WIDGET||'build/widget.exe',['--validate-workflow'],{input:JSON.stringify(proposal)+'\n',windowsHide:true})
   assert.equal(test.status,0,JSON.stringify(proposal))
 }
 await click('page:4')
 await click('category:9')
 await click('previous:trigger:3')
 const resume=await p.evaluate(()=>sent.findLast(j=>j.cmd==='mode'))
 assert.equal(resume.resume,true)
 assert.equal(resume.rev,5)
 assert.deepEqual(errors,[])
 console.log('Legacy',lang,trigger,'disabled draft, dependencies and restore checked')
 await p.close()
}
;(async()=>{const b=await open()
 try {await run(b,1,'app');await run(b,0,'clock')}finally{await b.close()}
})().catch(e=>{console.error(e);process.exitCode=1})
