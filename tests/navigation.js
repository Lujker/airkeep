// Read-only Ctrl+K ranking on captured Windows and Linux data. All adapters are inert.
const {chromium}=require('playwright-core')
const assert=require('node:assert/strict')
const path=require('node:path')
const {pathToFileURL}=require('node:url')
async function test(browser,lang){
 const p=await browser.newPage({offline:true,viewport:{width:lang?910:1180,height:730}})
 const errors=[]
 const emit=j=>p.evaluate(j=>emit(j),j)
 const act=x=>p.locator('[data-a="'+x+'"]').first().click()
 const key=k=>p.keyboard.press(k)
 const snap=async label=>{if(process.env.PULSE_REPORT)await p.screenshot({path:path.join(process.env.PULSE_REPORT,'jump-'+label+'-'+lang+'.png')})}
 p.setDefaultTimeout(4000)
 p.on('pageerror',err=>{errors.push(err.message);console.error(err.stack)})
 try{
   await p.addInitScript(()=>{
     window.sent=[]
     window.chrome.webview={postMessage:o=>sent.push(o),addEventListener:(k,cb)=>window.emit=data=>cb({data})}
   })
   await p.goto(pathToFileURL(path.resolve('src/dashboard.html')).href)
   for(const file of ['studio','lookup'])await p.addScriptTag({path:'src/'+file+'.js'})
   const machines=['Offline','Work','Lab'].map((name,i)=>({name,managed:true,paused:!i,running:i!==0,start:false,hold:i?'':'manual',plan:[]}))
   const rule={name:'Local build',on:false,t:7,c:0,a:2,next:-1,app:'hidden-marker'}
   const config={lang,machines,known:true,logical:4,history:[],held:[],pulse:true,widget:true,login:'On',rules:[rule],flow:{steps:[]}}
   const windows=Array.from({length:850},(_,i)=>({name:i===849?'Example':'Example service '+i,id:'svc'+i,state:4,mode:2,description:'hidden-marker'}))
   const linux=[{machine:'Work',units:[{id:'system/nginx.service',state:'active',start:'enabled'}],procs:[{pid:42,token:'9000',exe:'api',user:'hidden-marker',mem:90,cpu:1}]},
      {machine:'Lab',units:[],procs:[{pid:42,token:'9001',exe:'helper',mem:30,cpu:1}]}]
   const workspace={op:'net',machine:'Work',data:{devices:[],sockets:[['tcp','LISTEN','0.0.0.0:8080','*:*','api',42],['tcp','ESTAB','0.0.0.0:7777','*:*','app',90],['tcp','LISTEN','[::]:8080','*:*','api',42]]}}
   const metrics={view:1,cpu:10,total:8,memory:5,disk:0,up:0,down:0,rows:Array.from({length:6000},(_,i)=>({
     pid:i+42,id:'p'+(i+42)+'-101',name:'Worker '+i,exe:i===5999?'Global & Work.exe':'Worker'+i+'.exe',path:'C:\\hidden-marker\\t'+i+'.exe',cpu:5,mem:10}))}
   await emit({init:{},page:1,config})
   await emit({windows});await emit({linux});await emit({metrics});await emit({workspace})
   const input=p.locator('#jumpInput')
   const find=async text=>{
    if(!await input.isVisible())await act('shell:palette')
    await input.fill(text)
    return p.locator('#jumpList button b').allTextContents()
   }
   const marks=await p.evaluate(()=>{window.sent=[];return sent.length})
   assert.equal((await find('Example'))[0],'Example')
   assert.equal((await find('Example')).length,40)
   assert.deepEqual(await find('>local build'),['Local build'])
   assert.deepEqual(await find('/global & work'),['Global & Work.exe'])
   assert.deepEqual(await find('hidden-marker'),[])
   assert.deepEqual(await find('#порт 7777'),[])
   assert.equal((await find('порт 8080')).length,1)
   assert.deepEqual(await find('служба nginx'),['system/nginx.service'])
   assert.ok((await find('@агент')).length)
   await find('offline')
   await act('shell:prefix:@')
   assert.equal(await input.inputValue(),'@offline')
   assert.deepEqual(await find('@offline'),['Offline'])
   await act('shell:prefix:@')
   assert.equal(await input.inputValue(),'offline')
   assert.deepEqual(await find('/work api'),['api'])
   await snap('process')
   // User input may signal engagement or preserve a location but cannot request fresh data.
   assert.deepEqual(await p.evaluate(()=>sent.filter(x=>!['engaged','uiTiming','prefs','view'].includes(x.cmd))),[])
   assert.equal(marks,0)
   await key('Enter')
   assert.equal(await p.locator('.pr.sel').getAttribute('data-row'),'l1-42-9000')
   await find('/global & work')
   metrics.rows[5999].id='p6041-110'
   await emit({metrics})
   await key('Enter')
   assert.match(await p.locator('#notice').innerText(),/изменились|changed/)
   assert.equal(await p.locator('.pr.sel').getAttribute('data-row'),'l1-42-9000')
   await find('>Local build')
   await emit({config:{...config,rules:[]}})
   await key('Enter')
   assert.equal(await p.locator('[aria-current=page]').getAttribute('data-nav'),'1')
   await find('#память');await key('Enter')
   assert.equal(await p.locator('#perf').getAttribute('data-index'),'1')
   await key('Escape')
   await find('служба nginx');await key('Enter')
   assert.equal(await p.locator('#findService').inputValue(),'system/nginx.service')
   await find('port 8080')
   await snap('port')
   await key('Enter')
   assert.equal(await p.locator('#labQuery').inputValue(),':8080')
   await find('@offline')
   await key('Enter')
   assert.equal(await p.evaluate(()=>sent.findLast(j=>j.cmd==='view').machine),'Offline')
   assert.ok(!await p.evaluate(()=>sent.some(e=>['power','console','start','stop','resume','keep','admin','service','emergency','process','rule','run','flow'].includes(e.cmd))))
   assert.deepEqual(errors,[])
   console.log('Keyboard ranking with 6000 processes and 850 services, held guest, cached listeners and changed identities · '+(lang?'RU':'EN'))
 }finally{await p.close()}
}
;(async()=>{
 const b=await chromium.launch({channel:process.env.PULSE_BROWSER||'msedge'})
 try{for(const lang of [0,1])await test(b,lang)}finally{await b.close()}
})().catch(err=>{console.error(err);process.exitCode=1})
