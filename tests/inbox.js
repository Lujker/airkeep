// Dashboard and desktop use the same inert, escaped notification view.
const {chromium}=require('playwright-core')
const assert=require('node:assert/strict')
const path=require('node:path')
const {pathToFileURL}=require('node:url')
;(async()=>{
 const b=await chromium.launch({channel:process.env.PULSE_BROWSER||'msedge'})
 try{
  for(const lang of [0,1]){
    const p=await b.newPage({viewport:{width:lang?720:1100,height:lang?610:800},deviceScaleFactor:lang?2:1}),errors=[]
    p.setDefaultTimeout(4800)
    p.on('pageerror',err=>{errors.push(err.message);console.error(err.stack)})
    await p.addInitScript(()=>{
      window.sent=[];window.chrome.webview={postMessage:o=>{
        sent.push(o)
        if(o.cmd==='mail'&&o.op==='open')emit({mail:{...window.prefs,open:true}})
        if(o.cmd==='mail'&&o.op==='settings'){window.prefs.prefs=o.prefs;emit({mail:window.prefs})}
      },addEventListener:(k,cb)=>window.emit=data=>cb({data})}
    })
    await p.goto(pathToFileURL(path.resolve('src/dashboard.html')).href)
    for(const name of ['studio','inbox'])await p.addScriptTag({path:'src/'+name+'.js'})
    await p.evaluate(lang=>{
      emit({init:{},page:0,config:{lang,known:true,logical:4,history:[],held:[],pulse:true,widget:true,login:'On',rules:[],flow:{steps:[]},machines:[]}})
      const at=Date.now()-4000,rows=[]
      for(let i=0;i<148;i++)rows.push({id:i+1,e:[at-i*1e5,3,2,i?'worker'+i:'printer',i?'Alpine':'',i+1],read:i>3,first:at-i*14e4,back:i===2?at-40400:0,later:i===4?at+1e6:0,pin:false})
      rows[1]={...rows[1],e:[at-60000,8,7,'','',1],text:'Build successful. <svg onload=alert(1)>',by:'Test IDE',title:'Review build',question:true}
      rows[3]={...rows[3],e:[at-4e5,5,6,'','',1]}
      window.prefs={revision:1,unread:4,waiting:1,muted:false,failed:false,rows,prefs:{quiet:false,scheduled:false,private:false,keep:7,start:1320,end:420,routes:[1,1,1,1,2,2,2,1,1]}}
      emit({mail:{revision:1,unread:4,waiting:1}})
    },lang)
    const mail=p.locator('#wpMail'),op=(k,parent=mail)=>parent.locator('[data-do="'+k+'"]').first().click()
    await p.locator('.mailBell').click()
    await mail.locator('#term').waitFor()
    assert.equal(await mail.locator('[data-id]').count(),147)
    assert.equal(await mail.locator('svg[onload]').count(),0)
    assert.equal(await mail.locator('#body').evaluate(e=>e.scrollWidth<=e.clientWidth),true)
    if(process.env.PULSE_REPORT)await p.screenshot({path:process.env.PULSE_REPORT+'/inbox-'+lang+'.png',scale:'css'})
    await op('filter:1');assert.equal(await mail.locator('[data-id]').count(),4)
    await op('filter:3');assert.equal(await mail.locator('[data-id]').count(),1)
    await op('filter:2')
    await op('reply')
    await mail.locator('#piReply').fill('My reply')
    await p.evaluate(()=>{prefs.rows[1].progress=49;emit({mail:prefs})})
    assert.equal(await mail.locator('#piReply').inputValue(),'My reply')
    assert.ok(await mail.locator('#piReply').evaluate(e=>e===e.getRootNode().activeElement))
    await op('send')
    const last=()=>p.evaluate(()=>sent.filter(x=>x.cmd==='mail').at(-1))
    assert.deepEqual(await last(),{cmd:'mail',op:'reply',id:2,text:'My reply'})
    await op('filter:0')
    const first=async()=>mail.locator('#body').evaluate(el=>{
        const top=el.getBoundingClientRect().top
        const n=[...el.children].find(n=>n.getBoundingClientRect().top>=top-1)
        return {id:n.dataset.id,y:n.getBoundingClientRect().top-top}
    })
    await mail.locator('#body').evaluate(el=>el.scrollTop=1850)
    const before=await first()
    await p.evaluate(()=>{const row=structuredClone(prefs.rows[0]);row.id=701;row.e[0]+=50;row.e[3]='new-service';prefs.rows.push(row);emit({mail:prefs})})
    const after=await first();assert.equal(after.id,before.id);assert.ok(Math.abs(after.y-before.y)<=1)
    await mail.locator('#term').fill('printer')
    assert.equal(await mail.locator('[data-id]').count(),1)
    await op('later');await op('later:60')
    assert.deepEqual(await last(),{cmd:'mail',op:'later',id:1,mins:60})
    await op('pin');assert.equal((await last()).on,true)
    await op('settings')
    await mail.locator('[data-pref=scheduled]').click()
    assert.equal((await last()).prefs.scheduled,true)
    await mail.locator('[data-route="3"]').selectOption('2')
    assert.equal((await last()).prefs.routes[3],2)
    if(process.env.PULSE_REPORT)await p.screenshot({path:process.env.PULSE_REPORT+'/mail-settings-'+lang+'.png',scale:'css'})
    await op('clear');await op('cancel')
    await op('back');await op('jump')
    await p.locator('[data-a="page:5"].current').waitFor()
    assert.equal((await p.evaluate(()=>sent.filter(x=>x.cmd==='mail'&&x.op==='read'))).length,1)
    await p.keyboard.press('Alt+n')
    await mail.locator('#term').waitFor()
    await op('history')
    assert.ok(await p.evaluate(()=>sent.some(x=>x.cmd==='timeline'&&x.op==='read')))
    await p.evaluate(()=>emit({timeline:{enabled:false,now:Math.floor(Date.now()/60000),retention:1,samples:[],events:[]}}))
    await p.locator('#chBoard').waitFor()
    await p.keyboard.press('Alt+n');await mail.locator('#term').waitFor()
    await p.keyboard.press('Escape');await mail.waitFor({state:'detached'})
    await p.evaluate(()=>{prefs.rows=[];prefs.unread=0;prefs.waiting=0;emit({mail:{...prefs,open:true}})})
    assert.equal(await mail.locator('.empty').count(),1)
    await p.mouse.click(15,100);await mail.waitFor({state:'detached'})
    assert.deepEqual(errors,[])
    await p.close()
  }
  console.log('Inbox RU/EN, compact viewport, grouping, filters, settings, drafts, anchor, escaping and source navigation passed.')
 }finally{await b.close()}
})()
