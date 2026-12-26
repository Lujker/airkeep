// Same document the native notification flyout embeds. No live desktop input.
const {chromium}=require('playwright-core')
const assert=require('node:assert/strict')
const path=require('node:path')
const {pathToFileURL}=require('node:url')
;(async()=>{
 const b=await chromium.launch({channel:process.env.PULSE_BROWSER||'msedge'})
 try{
  for(const [w,h,scale,ru] of [[396,585,1,false],[396,585,1.25,true],[338,510,1.5,false],[311,468,1.75,true],[300,412,2,true]]){
    const p=await b.newPage({viewport:{width:w,height:h},deviceScaleFactor:scale,offline:true})
    const errors=[]
    p.setDefaultTimeout(5600)
    p.on('pageerror',err=>{errors.push(err.message);console.error(err.stack)})
    await p.addInitScript(()=>{window.sent=[];window.chrome.webview={postMessage:o=>sent.push(o),addEventListener:(k,cb)=>window.emit=data=>cb({data})}})
    await p.goto(pathToFileURL(path.resolve('src/peek.html')).href)
    await p.addScriptTag({path:'src/inbox.js'})
    await p.evaluate(ru=>{
        const at=Date.now()-4000
        const rows=Array.from({length:50},(_,i)=>({id:i+1,e:[at-60000*i,3,2,'worker.unit','Lab',1],
            read:false,later:0,pin:false,first:at,back:0}))
        rows[0]={...rows[0],by:'IDE',title:'Review candidate',text:'Some test',question:true,e:[at,8,7,'','',1]}
        window.frame={ru,peek:true,mail:{revision:1,rows,unread:50,waiting:1,prefs:{routes:[1,1,1,1,2,2,2,1,1],keep:7,start:1260,end:450,private:false}}}
        emit(frame)
    },ru)
    assert.equal(await p.locator('article').count(),4)
    assert.ok(await p.evaluate(()=>document.activeElement===document.body&&sent.length===1&&sent[0].cmd==='ready'))
    await p.mouse.move(150,145)
    assert.deepEqual(await p.evaluate(()=>sent.map(n=>n.cmd)),['ready'])
    await p.mouse.click(100,130)
    assert.equal(await p.evaluate(()=>sent.at(-1).cmd),'pin')
    await p.evaluate(()=>{frame.peek=false;emit(frame)})
    const act=k=>p.locator('[data-do="'+k+'"]').first().click()
    await act('filter:2')
    await act('reply')
    await p.fill('#piReply','Draft in progress')
    await p.evaluate(()=>{frame.mail.rows[0].progress=46;emit(frame)})
    assert.equal(await p.locator('#piReply').inputValue(),'Draft in progress')
    assert.ok(await p.locator('progress+small').evaluate(el=>el.offsetHeight<=20))
    assert.ok(await p.locator('#body').evaluate(el=>el.clientWidth>=el.scrollWidth-1))
    if(process.env.PULSE_REPORT)await p.screenshot({path:process.env.PULSE_REPORT+'/peek-'+scale+'.png',scale:'css'})
    await p.keyboard.press('Escape')
    await p.keyboard.press('Escape')
    assert.equal(await p.evaluate(()=>sent.at(-1).cmd),'hide')
    await p.evaluate(()=>{frame.mail.prefs.private=true;emit(frame)})
    assert.ok(!(await p.locator('#body').innerText()).includes('Review candidate'))
    assert.equal(await p.locator('#piReply').count(),0)
    await act('full')
    assert.equal((await p.evaluate(()=>sent.at(-1))).where,'full')
    await p.evaluate(()=>emit({sleep:true}))
    assert.equal(await p.locator('article').count(),0)
    assert.deepEqual(errors,[])
    await p.close()
  }
  console.log('Taskbar preview, focus, pinning, drafts, privacy and keyboard passed for five scales from 100% to 200%.')
 }finally{await b.close()}
})()
