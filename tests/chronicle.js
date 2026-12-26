// Input times are UTC. No real guest, service or notification data.
const {chromium}=require('playwright-core')
const assert=require('node:assert/strict')
const path=require('node:path')
const {pathToFileURL}=require('node:url')
;(async()=>{
 const b=await chromium.launch({channel:process.env.PULSE_BROWSER||'msedge'})
 try{
  for(const lang of [0,1]){
    const p=await b.newPage({viewport:{width:lang?720:1100,height:840}}),errors=[]
    p.setDefaultTimeout(4800)
    p.on('pageerror',err=>{errors.push(err.message);console.error(err.stack)})
    await p.addInitScript(()=>{
      window.sent=[];window.chrome.webview={postMessage:o=>sent.push(o),addEventListener:(k,cb)=>window.emit=data=>cb({data})}
    })
    await p.goto(pathToFileURL(path.resolve('src/dashboard.html')).href)
    await p.addScriptTag({path:'src/studio.js'})
    await p.evaluate(lang=>{
      const at=Date.UTC(2026,1,1,15);Date.now=()=>at
      emit({init:{},page:9,config:{lang,known:true,logical:4,history:[],held:[],pulse:true,widget:true,login:'On',rules:[],flow:{steps:[]},machines:[]}})
      window.data={enabled:true,retention:1,now:at/60000,samples:[[at/60000-210,6,40,130,220,'Mode','A',300,'B',10]],
        events:[[at-5000,3,2,'worker','',1],[at-45000,1,0,'Fixture','Fixture',1],[at-9000000,4,4,'run','',1]]}
      window.cache={enabled:true,range:86400,rows:Array.from({length:720},(_,i)=>[at-(719-i)*5000,i===719?28:20+Math.round(20*Math.sin(i/15)),8,3,1,2,i===719?49:12,4,4,16,5]).filter(x=>x[0]<at-120000||x[0]>at-60000)}
    },lang)
    const click=k=>p.locator('[data-a="'+k+'"]').first().click()
    await click('insight:1')
    await p.evaluate(()=>{emit({timeline:data});emit({graphCache:cache})})
    assert.equal(await p.locator('.chLine svg').count(),5)
    assert.equal(await p.locator('#chValue0').innerText(),'28%')
    assert.equal(await p.locator('#chValue1').innerText(),'50%')
    assert.equal(await p.locator('#chValue2').innerText(),'49%')
    assert.match(await p.locator('#chLog').innerText(),/worker/)
    await p.selectOption('#chRadius','300000')
    assert.match(await p.locator('#chSummary').innerText(),/(gaps|разрывов) 1/)
    if(process.env.PULSE_REPORT)await p.screenshot({path:process.env.PULSE_REPORT+'/timeline-'+lang+'.png'})
    assert.ok(await p.evaluate(()=>document.querySelector('#chBoard').scrollWidth<=document.querySelector('#chBoard').clientWidth+1))
    await p.locator('#chSeek').press('Home')
    assert.equal(await p.locator('#chValue0').innerText(),'20%')
    const box=await p.locator('#chTrack').boundingBox()
    await p.mouse.move(box.x+10,box.y+55)
    await p.mouse.down();await p.mouse.move(box.x+box.width*.975,box.y+55,{steps:5});await p.mouse.up()
    await p.waitForFunction(()=>document.querySelector('#chValue0').textContent==='—')
    await click('insightRange:1')
    await p.selectOption('#chRadius','43200000')
    assert.match(await p.locator('#chSummary').innerText(),/30 (min|мин)/)
    await p.selectOption('#chRetention','0')
    assert.equal(await p.evaluate(()=>sent.findLast(j=>j.cmd==='timeline').op),'retention')
    await click('ch:jump:0')
    assert.ok(await p.locator('#serviceRows').count()||await p.locator('[data-a="page:5"].current').count())
    assert.deepEqual(errors,[])
    await p.close()
  }
  console.log('Shared history cursor, gaps, older peaks, services and retention UI passed')
 }finally{await b.close()}
})().catch(err=>{console.error(err);process.exitCode=1})
