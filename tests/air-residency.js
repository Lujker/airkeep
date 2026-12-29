// Optional, sequential Windows laboratory. Use --pairs with a second build
// of the same fixtures, or --sessions for a 100-session lifetime exercise.
'use strict'
const {spawn}=require('node:child_process')
const fs=require('node:fs'),path=require('node:path')
const http=require('node:http')
const assert=require('node:assert/strict')
const {setTimeout:delay}=require('node:timers/promises')
const here=process.cwd(),index=process.argv.indexOf('--pairs')
const previous=index>0?fs.realpathSync(process.argv[index+1]):''
const modes=process.argv.includes('--sessions')?['--sessions']:process.argv.includes('--active')?['--active-cost']:['--air-residency-test','--active-cost']
const dirs=cwd=>{
 const dir=path.join(cwd,'build/fixtures/WebActions/EBWebView')
 return fs.existsSync(dir)?fs.readdirSync(dir).filter(x=>/^WV2Profile_[\da-f-]{36}$/i.test(x)):[]
}
let requests=0
const server=http.createServer((req,res)=>{
 if(req.url==='/favicon.ico'){res.writeHead(204);res.end();return}
 assert.equal(req.method,'GET');assert.equal(req.url,'/retire')
 ++requests
 res.writeHead(200,{'Content-Type':'text/html','Cache-Control':'no-store'})
 res.end('<!doctype html><meta charset="utf-8"><output id="ready">43</output><span id="duplicate">1</span><span id="duplicate">2</span>')
})
const launch=(cwd,flag)=>new Promise((resolve,reject)=>{
 const target=flag==='--air-residency-test'?'widget':flag==='--desktop-cost'?'ui-test':'view-test'
 const child=spawn(path.join(cwd,'build',target+'.exe'),[flag],{cwd,windowsHide:true,timeout:flag==='--sessions'?600000:70000,
   env:{...process.env,PULSE_VIEW_PORT:String(server.address().port)}})
 let log=''
 child.stdout.on('data',data=>{log+=data})
 child.stderr.on('data',data=>{process.stderr.write(data);log+=data})
 child.on('error',reject);child.on('close',code=>{
  if(code===0&&flag==='--desktop-cost'){
   const data={}
   for(const hit of log.matchAll(/^AIR_APP (\d+) (\S+) (\S+) (\S+) (\S+) (\S+)/gm)){
    const [,runs,firstMs,elapsed,cpu,privateMiB,workingMiB]=hit.map(Number)
    data[runs]={firstMs,elapsed,cpu,privateMiB,workingMiB}
   }
   if(data[1]&&data[10]&&data[100])return resolve(data)
  }
  const line=log.split(/\r?\n/).find(x=>x.startsWith('AIR_MEASURE '))
  if(code||code===null||(!line&&!['--restart-fixture','--retire-grace'].includes(flag)))return reject(new Error(flag+' exit '+code+' '+log.slice(-1500)))
  resolve(line&&JSON.parse(line.slice(12)))
 })
})
async function run(cwd,pair){
 const row={pair,build:cwd===here?'candidate':'baseline'},start=requests
 for(const flag of modes){
  const before=new Set(dirs(cwd))
  const result=await launch(cwd,flag)
  if(flag==='--air-residency-test'){
   assert.equal(requests,start)
   row.ui=result
   await delay(1100)
  }else{
   assert.equal(requests-start,result.sessions)
   row.active=result
   if(process.argv.includes('--sessions'))console.log('AIR_SESSIONS',JSON.stringify(result))
   const retired=new Set(dirs(cwd).filter(x=>!before.has(x)))
   for(const pass of ['--restart-fixture','--retire-grace','--retire-grace']){
    if(!dirs(cwd).some(x=>retired.has(x)))break
    await launch(cwd,pass)
    for(let i=0;i<25&&dirs(cwd).some(x=>retired.has(x));i++)await delay(100)
   }
   assert.equal(dirs(cwd).filter(x=>retired.has(x)).length,0,'temporary profiles survived cold restart')
   row.deferred=retired.size
  }
 }
 if(modes.length===2)row.desktop=await launch(cwd,'--desktop-cost')
 console.log(JSON.stringify(row))
}
server.listen(0,'127.0.0.1',async()=>{
 try{
  if(process.argv.includes('--settle')){
   const pending=new Set(dirs(here))
   for(let pass=0;pass<4&&dirs(here).some(x=>pending.has(x));pass++){
    await launch(here,'--retire-grace')
    console.log('After background cleanup',pass+1,dirs(here).filter(x=>pending.has(x)).length)
   }
   assert.equal(dirs(here).filter(x=>pending.has(x)).length,0)
  }else if(previous){
   assert.notEqual(previous,fs.realpathSync(here))
   for(let i=1;i<=5;i++)for(const target of i%2?[previous,here]:[here,previous])await run(target,i)
  }else await run(here,1)
 }catch(error){console.error(error);process.exitCode=1}
 finally{server.close()}
})
