// Catalog UI uses local examples only. No HTTP, real catalog or WSL state.
const {chromium}=require('playwright-core')
const assert=require('node:assert/strict')
const path=require('node:path')
const {pathToFileURL}=require('node:url')
async function run(b,lang,width){
 const p=await b.newPage({offline:true,viewport:{width,height:740}})
 const errors=[]
 const emit=j=>p.evaluate(j=>emit(j),j)
 const click=x=>p.locator('[data-a="'+x+'"]').first().click()
 const shot=async label=>{if(process.env.PULSE_REPORT)await p.screenshot({path:path.join(process.env.PULSE_REPORT,'catalog-'+label+'-'+lang+'-'+width+'.png')})}
 p.setDefaultTimeout(2800)
 p.on('pageerror',err=>{errors.push(err.message);console.error(err.stack)})
 try{
   await p.addInitScript(()=>{window.sent=[];window.chrome.webview={postMessage:o=>sent.push(o),addEventListener:(k,cb)=>window.emit=data=>cb({data})}})
   await p.goto(pathToFileURL(path.resolve('src/dashboard.html')).href)
   const cfg={lang,machines:[],selected:'',known:true,pulse:true,logical:4,widget:true,login:'On',history:[],held:[],rules:[],flow:{steps:[]}}
   const feeds=[{url:'https://mirror.invalid/linux.json?token=hidden-marker',on:true},{url:'https://api.github.com/repos/example/demo/releases/latest',on:true}]
   const center={feeds,items:[{id:'Ubuntu',source:'WSL',title:'Ubuntu'},{id:'Fresh',source:feeds[0].url,title:'Fresh <img src=x>',url:'https://mirror.invalid/linux.wsl',sha:'1'.repeat(64)}],
       cache:[{id:'Prior',source:'example/demo',title:'Prior',seen:1764055567000}],
       sources:[{slot:-1,state:'ok',matches:1,available:1},{slot:0,state:'ok',matches:2,available:1,skipped:1},{slot:1,state:'offline',matches:0,available:0}],
       result:{op:'list',ok:true}}
   await emit({init:{},page:2,config:cfg,center:{...center,items:[],active:'list',progress:{stage:'list',checkedFeeds:0,totalFeeds:3,percent:0}}})
   await p.locator('#catalogQuery').waitFor()
   await emit({centerProgress:{stage:'list',checkedFeeds:2,totalFeeds:3,percent:66}})
   const indicator=p.locator('.hubMeter').first()
   assert.match(await indicator.innerText(),/2\/3/)
   assert.ok(await p.locator('[data-a=feeds]').isDisabled())
   await shot('working')
   await emit({center})
   await p.locator('.catalogHealth summary').click()
   const shelf=p.locator('#shelf')
   assert.equal(await shelf.locator('img').count(),0)
   assert.match(await shelf.innerText(),/Prior/)
   assert.match(await shelf.innerText(),/Fresh <img src=x>/)
   assert.equal(await shelf.locator('[data-a^="hub:install:"]').count(),1)
   assert.equal(await shelf.locator('[data-a^="hub:download:"]').count(),1)
   assert.equal(await shelf.locator('.catalogSaved').count(),1)
   assert.doesNotMatch(await p.locator('#main').innerHTML(),/hidden-marker/)
   assert.ok(await p.evaluate(()=>Array.from(document.querySelectorAll('#main,.catalogHealth,.catalogSaved')).every(n=>n.scrollWidth<=n.clientWidth+2)),'catalog overflow')
   await shot('mixed')
   Object.assign(center.items[1],{id:'Alpine',title:'Alpine Linux · x64'})
   Object.assign(center.cache[0],{id:'Debian',title:'Debian · x64'})
   await emit({center})
   if(!await p.locator('.catalogHealth').evaluate(el=>el.open))await p.locator('.catalogHealth summary').click()
   await shelf.getByText('Alpine Linux · x64',{exact:true}).first().waitFor()
   await shot('sources')
   await click('channel:2')
   assert.equal(await shelf.locator('[data-a^="hub:"]').count(),0)
   assert.equal(await shelf.locator('.catalogSaved').count(),1)
   await click('channel:3')
   assert.equal(await shelf.locator('.catalogSaved').count(),0)
   assert.equal(await shelf.locator('[data-a="hub:download:1"]').count(),1)
   await click('feeds')
   assert.doesNotMatch(await p.locator('.dialog').innerHTML(),/hidden-marker/)
   await p.locator('#hfurl').fill('https://github.com/EXAMPLE/Demo')
   await click('feedAdd')
   assert.ok(await p.locator('#hfurl').isVisible())
   await click('feedToggle:0')
   const recorded=await p.evaluate(()=>sent.filter(x=>x.cmd==='center'&&x.op==='feeds'))
   assert.equal(recorded.length,1)
   assert.equal(recorded[0].feeds[0].on,false)
   assert.equal(recorded[0].feeds[0].url,feeds[0].url)
   assert.ok(!await p.evaluate(()=>sent.some(e=>['install','download','start','stop','power','admin'].includes(e.op))))
   assert.deepEqual(errors,[])
   console.log('Mixed live/saved sources, secret-free labels, progress, feed duplicate and toggle',lang,width)
 }finally{await p.close()}
}
;(async()=>{
 const b=await chromium.launch({channel:process.env.PULSE_BROWSER||'msedge'})
 try{for(const lang of [0,1])for(const w of [860,1280])await run(b,lang,w)}finally{await b.close()}
})().catch(err=>{console.error(err);process.exitCode=1})
