// Rehearse a real source-to-source upgrade against a synthetic profile.
// No installer, live Pulse instance, service or distribution is invoked.
const {spawnSync,execFileSync}=require('node:child_process')
const fs=require('node:fs'),path=require('node:path')
const {pathToFileURL}=require('node:url')
const assert=require('node:assert/strict')
const folder=path.resolve('build/upgrade')
const refs={
 stable:'46a5ea1bc66354a9f6f1a34bd0cbd095182ef06d',
 first:'596f8c93b96bf7b2b93226de93b2e38c246f3914',
 preview:'6fd1c0c56c181dba61e1b245d45f470abef59dba',
 air14:'82f7904743aeca131c3daee7be195d22d5c9db13'
}
const versions={stable:'1.12.4',first:'1.13.1-preview.1',preview:'1.13.9-preview.2',air14:'1.14.0',next:fs.readFileSync('src/version.h','utf8').match(/PULSE_VERSION "([^"]+)"/)[1]}
// Optionally exercise the locally retained control build, including its UI.
for(const n of [1,7,8,9,10,11]){
 const key='air'+n
 if(!process.argv.includes('--'+key))continue
 const selected=versions.next
 delete versions.next
 versions[key]='1.14.0-preview.'+n
 versions.next=selected
}
const git=(...args)=>execFileSync('git',args,{maxBuffer:4e6})
if(process.argv.includes('--prepare')){
 for(const [key,commit] of Object.entries(refs)){
  const files=git('ls-tree','--name-only',commit+':src').toString().trim().split('\n')
  const dir=path.join(folder,key)
  fs.mkdirSync(dir,{recursive:true})
  for(const name of files){
   if(!/^([\w-]+\.hpp|(?:pulse|interactive|desktop_actions|transport)\.cpp|dashboard\.html|studio\.js|inbox\.js|lookup\.js|version\.h)$/.test(name))continue
   const data=git('show',commit+':src/'+name)
   const dest=path.join(dir,name)
   if(fs.existsSync(dest))assert.ok(data.equals(fs.readFileSync(dest)),name+' differs from baseline')
   else fs.writeFileSync(dest,data,{flag:'wx'})
  }
  assert.ok(fs.readFileSync(path.join(dir,'version.h'),'utf8').includes('"'+versions[key]+'"'))
 }
 process.exit(0)
}
function run(key,request){
 const p=spawnSync(path.join(folder,key+'.exe'),[],{input:JSON.stringify(request)+'\n',encoding:'utf8',
    timeout:15000,windowsHide:true,env:{...process.env,PULSE_VALIDATE:'1'}})
 if(p.error)throw p.error
 assert.equal(p.status,0,key+' failed '+p.stderr)
 const out=JSON.parse(p.stdout)
 assert.equal(out.version,versions[key])
 return out.profile
}
const demoPrefs={interval:10,panel:false,tree:false,rev:true,heat:false,home:0,density:2,chart:1,motion:0,
 pins:['fixture.exe'],sort:'cpu',overview:{order:['load','dist','graphs','equipment','traffic','units'],wide:['traffic'],expanded:['units']}}
const demo={lang:1,known:true,pulse:true,widget:true,login:'On',history:[],held:['FictionalLab'],selected:'FictionalLab',logical:8,
 machines:[{name:'FictionalLab',managed:true,running:false,paused:true,start:true,keep:true,recover:true,delay:23,revision:'a',plan:
   Array.from({length:11},(_,n)=>({id:(n%3?'system/demo':'user/demo')+n+(n%3?'.service':'.timer'),optional:n>7}))},
  {name:'OtherLab',managed:true,running:false,paused:false,start:false,keep:false,delay:0,revision:'b',plan:[]}]}
async function roundtrip(browser,key,profile,create){
 const dir=key==='next'?path.resolve('src'):path.join(folder,key)
 const p=await browser.newPage({viewport:{width:1440,height:920},offline:true})
 const errors=[]
 p.on('pageerror',e=>{errors.push(e.message);console.error(e.stack)})
 await p.addInitScript(()=>{
   window.sent=[]
   window.chrome.webview={postMessage:o=>sent.push(o),addEventListener:(k,cb)=>window.emit=data=>cb({data})}
 })
 p.setDefaultTimeout(4500)
 await p.goto(pathToFileURL(path.join(dir,'dashboard.html')).href)
 await p.addScriptTag({path:path.join(dir,'studio.js')})
 if(key==='next'||key==='preview'||key.startsWith('air'))for(const file of ['inbox.js','lookup.js'])await p.addScriptTag({path:path.join(dir,file)})
 const config={...demo,lang:profile.Russian,rules:JSON.parse(profile['Rules.v1']),
    flow:{steps:JSON.parse(profile['Sequence.v1']),runs:[],parked:JSON.parse(profile['NativeStartup.v1'])},loginOrder:[]}
 const init=JSON.parse(profile['Desktop.v1'])
 const emit=data=>p.evaluate(d=>emit(d),data)
 await emit({init,config,page:-1,version:versions[key]})
 const widgets=await p.locator('[data-widget]').evaluateAll(list=>list.map(x=>x.dataset.widget))
 assert.deepEqual(widgets,init.overview.order)
 const click=a=>p.locator('[data-a="'+a+'"]').first().click()
 await click('page:3')
 await emit({windows:[],studio:JSON.parse(profile['CanvasStudio.v1'])})
 const root=p.locator('#pulse-studio')
 const heading=root.locator('[data-node="1"] .heading').first()
 await heading.waitFor()
 assert.equal(await p.evaluate(()=>sent.filter(m=>m.cmd==='studio').length),0)
 if(key!=='stable'){
   await root.locator('[data-a=routes]').first().click()
   const titles=await root.locator('.routes').innerText()
   for(const name of ['FictionalLab','OtherLab','Fixture'])assert.ok(titles.includes(name),key+' routes missing '+name)
   await root.locator('[data-a=routes]').first().click()
 }
 await root.locator('[data-a=fit]').first().click()
 let board
 if(create){
   const r=await heading.boundingBox()
   const x=r.x+r.width*.4,y=r.y+r.height/2
   await p.mouse.move(x,y);await p.mouse.down()
   await p.mouse.move(x+40,y+25,{steps:10});await p.mouse.up()
   await root.locator('[data-a=apply]').click()
   const write=await p.evaluate(()=>sent.findLast(x=>x.cmd==='studio'))
   assert.ok(write?.layout?.nodes.length>3)
   assert.deepEqual(write.rules,config.rules)
   assert.deepEqual(write.steps,config.flow.steps)
   assert.deepEqual(write.plans,[])
   board={...write.layout,token:1}
   await emit({studio:board,studioResult:true})
 }else{
   const want=JSON.parse(profile['CanvasStudio.v1'])
   assert.ok(want.nodes.length>3)
   assert.equal(await root.locator('[data-a=apply]').isDisabled(),true)
 }
 await click('page:4')
 if(key==='next'||key==='preview'||key.startsWith('air'))await p.locator('[data-switch=compactUI]').first().click()
 else{
   await click('speed')
   await click('interval:5')
 }
 const prefs=await p.evaluate(()=>sent.findLast(j=>j.cmd==='view'&&j.prefs)?.prefs)
 assert.ok(prefs)
 for(const prop of Object.keys(demoPrefs)){
    if(prop==='overview'){
      for(const [k,list] of Object.entries(init.overview))assert.deepEqual(prefs.overview[k],list)
    }else if(key==='next'||prop!=='interval')assert.deepEqual(prefs[prop],init[prop],prop)
 }
 if(key==='next'){
   assert.equal(prefs.idleView,false)
   assert.equal(prefs.pace,0)
   assert.equal(prefs.rememberPlace,false)
   assert.equal(prefs.compactUI,!init.compactUI)
 }
 const commands=await p.evaluate(()=>sent.map(j=>j.cmd))
 assert.equal(commands.filter(c=>c==='studio').length,Number(create))
 assert.deepEqual(commands.filter(c=>['start','stop','resume','keep','control','flow','admin','permissions','console','run'].includes(c)),[])
 assert.deepEqual(errors,[])
 await p.close()
 return {board,prefs}
}
;(async()=>{
 const {chromium}=require('playwright-core')
 const browser=await chromium.launch({channel:process.env.PULSE_BROWSER||'msedge'})
 try{
   const reports=[]
   const keys=Object.keys(versions)
   for(const k of keys)run(k,{})
   for(const base of keys.filter(k=>k==='preview'||k.startsWith('air'))){
   const sidecar=require('node:crypto').randomBytes(16).toString('hex')
   const dir=path.join(folder,'roundtrip-'+sidecar)
   fs.mkdirSync(dir)
   run(base,{sidecar,create:true})
   const seal=()=>fs.readdirSync(dir).sort().map(file=>[file,require('node:crypto').createHash('sha256').update(fs.readFileSync(path.join(dir,file))).digest('hex')])
   const saved=seal()
   assert.equal(saved.length,5)
   for(const key of ['next','next',base]){
     run(key,{sidecar});assert.deepEqual(seal(),saved)
   }
   console.log('180 historical readings, event, both protected feeds and two MCP scopes preserved on upgrade, repeat and rollback')
   }
   for(const key of keys.slice(0,-1)){
     for(const lang of [1,0]){
      const initial=run(key,{lang,prefs:demoPrefs,board:{}})
      const old=await roundtrip(browser,key,initial,true)
      const profile=run(key,{lang,...old})
      for(const step of [key,'next']){
         assert.deepEqual(run(step,{profile}),profile)
      }
      const copyId=require('node:crypto').randomBytes(16).toString('hex')
      const location=path.join(folder,'roundtrip-'+copyId)
      fs.mkdirSync(location)
      assert.deepEqual(run('next',{profile,copyId,writeCopy:true}),profile)
      assert.deepEqual(fs.readdirSync(location),['Setup.pulse'])
      const before=fs.readFileSync(path.join(location,'Setup.pulse'))
      for(const text of ['FictionalLab','example.timer','Studio Lab'])assert.equal(before.includes(text),false)
      assert.deepEqual(run('next',{profile,copyId}),profile)
      assert.deepEqual(fs.readFileSync(path.join(location,'Setup.pulse')),before)
      const {prefs}=await roundtrip(browser,'next',profile,false)
      const updated=run('next',{profile,prefs})
      const changed=Object.keys(profile).filter(k=>profile[k]!==updated[k])
      assert.deepEqual(changed,['Desktop.v1'])
      assert.deepEqual(JSON.parse(updated['Desktop.v1']),prefs)
      assert.deepEqual(run('next',{profile:updated}),updated)
      assert.deepEqual(run(key,{profile:updated}),updated)
      await roundtrip(browser,'next',updated,false)
      const report={from:versions[key],to:versions.next,lang:lang?'ru':'en',values:Object.keys(profile).length,
        plan:demo.machines[0].plan.length,tiles:7,board:old.board.nodes.length,
        profiles:JSON.parse(updated['Environment.v1']).profiles.length,verifiedCopy:true,held:true,scope:updated['AdminScope.v1'],changed}
      reports.push(report)
      console.log('Upgrade and prior-version readback passed',JSON.stringify(report))
     }
   }
   fs.writeFileSync(path.join(folder,'result.json'),JSON.stringify(reports,null,2)+'\n')
 }finally{await browser.close()}
})().catch(error=>{console.error(error);process.exitCode=1})
