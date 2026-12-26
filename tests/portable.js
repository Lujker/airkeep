// Exercises two synthetic inventories and an absent application without launches.
const {chromium}=require('playwright-core')
const assert=require('node:assert/strict')
const {pathToFileURL}=require('node:url')
const path=require('node:path')
const {spawnSync}=require('node:child_process')
async function fixture(browser,lang,os,hasApp){
 const p=await browser.newPage({viewport:{width:1080,height:820}})
 p.setDefaultTimeout(3500)
 const errors=[]
 p.on('pageerror',err=>{errors.push(err.message);console.error(err.stack)})
 await p.addInitScript(()=>{
    window.sent=[]
    window.chrome.webview={postMessage:o=>sent.push(o),addEventListener:(k,cb)=>window.emit=data=>cb({data})}
 })
 await p.goto(pathToFileURL(path.resolve('src/dashboard.html')).href)
 await p.addScriptTag({path:'src/studio.js'})
 await p.evaluate(({lang,os,hasApp})=>{
    window.cfg={machines:[{name:os,managed:true,running:false,revision:'a',plan:[]},{name:'Held',managed:true,running:false,blocked:true,paused:true,hold:'manual',plan:[]}],
      known:true,lang,pulse:true,widget:true,login:'Off',history:[],held:[],selected:os,rules:[],flow:{steps:[]}}
    emit({init:{},page:-1,config:cfg})
    emit({modes:{active:0,previous:0,rev:4,protected:[],hotkeys:false,warn:false,autoEco:false,threshold:85,duration:60,profiles:['Original','Work','Development','Gaming','Eco','Night'].map(name=>({name,skip:[],apps:false,optional:false,budget:0,refresh:0,trigger:'',value:''}))},targets:[]})
    emit({catalog:{apps:hasApp?[{name:'Synthetic game',path:'C:\\Fixture\\demo.exe'}]:[]}})
 },{lang,os,hasApp})
 const act=a=>p.locator('[data-a="'+a+'"]').first().click()
 const root=p.locator('#pulse-studio'),find=s=>root.locator(s)
 const emit=data=>p.evaluate(x=>emit(x),data)
 const payload=()=>p.evaluate(()=>sent.findLast(j=>j.cmd==='studio'))
 const library=async()=>{if(!await find('.adaptive').count())await act('add');await find('.adaptive summary').click()}
 const validate=rule=>{
   if(!process.env.PULSE_VALIDATE)return
   const proc=spawnSync(process.env.PULSE_WIDGET||'build/widget.exe',['--validate-workflow'],{input:JSON.stringify(rule)+'\n',windowsHide:true})
   assert.equal(proc.status,0,JSON.stringify(rule))
 }
 await act('page:3');await emit({studio:{}})
 await library()
 await find('[data-bind=host]').selectOption('1')
 assert.ok(await find('[data-adapt=wsl]').isDisabled())
 assert.match(await find('[data-binds=host]').innerText(),/hold|пауз/i)
 await find('[data-bind=host]').selectOption('0')
 assert.ok(await find('[data-adapt=wsl]').isEnabled())
 assert.match(await find('[data-binds=host]').innerText(),new RegExp(os))
 if(hasApp){
    await find('[data-bind=app]').selectOption('0')
    assert.match(await find('[data-binds=app]').innerText(),/demo\.exe/)
 }else{
    assert.ok(await find('[data-adapt=game]').isDisabled())
    assert.match(await find('[data-bind=app]').innerText(),/Нет подходящих|No matching/)
 }
 if(process.env.PULSE_REPORT)await p.screenshot({path:path.join(process.env.PULSE_REPORT,'adaptive-'+lang+'.png')})
 await find('[data-adapt=wsl]').click()
 await find('[data-save-part=flow]').click()
 await act('apply')
 let saved=await payload()
 assert.equal(saved.rules[0].on,false)
 assert.equal(saved.rules[0].machine,os)
 assert.equal(saved.layout.shelf.length,1)
 assert.equal(saved.layout.shelf[0].on,false)
 validate(saved.rules[0])
 await emit({studioResult:true,studio:{...saved.layout,token:1}})
 await act('add')
 await find('.personal summary').click()
 await find('[data-reuse="0"]').click()
 await act('apply')
 assert.equal((await payload()).rules.at(-1).on,false)
 await emit({studioResult:false});await act('revert')
 await library()
 if(hasApp)await find('[data-bind=app]').selectOption('0')
 await find('[data-adapt='+(hasApp?'game':'battery')+']').click()
 await act('apply')
 const result=(await payload()).rules.at(-1)
 assert.equal(result.t,8);assert.equal(result.on,false)
 assert.equal(result.watch.kind,hasApp?'game':'batteryPower')
 assert.equal(result.graph[0].tune,'profile')
 assert.equal(result.graph[0].level,hasApp?3:4)
 validate(result)
 assert.ok(!await p.evaluate(()=>sent.some(x=>['runManual','mode','power','workspace'].includes(x.cmd))))
 assert.deepEqual(errors,[])
 await p.close()
}
;(async()=>{
 const b=await chromium.launch({channel:process.env.PULSE_BROWSER||'msedge'})
 try{await fixture(b,0,'Ubuntu',true);await fixture(b,1,'Debian',false);console.log('Portable templates: two inventories, held guest, missing app, disabled copies, no execution passed.')}
 finally{await b.close()}
})().catch(err=>{console.error(err);process.exitCode=1})
