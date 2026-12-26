// Compare identical input over the full and incremental WebView transports.
// No user processes, paths, network or registry are consulted by this benchmark.
const { chromium }=require('playwright-core')
const assert=require('node:assert/strict')
const { pathToFileURL }=require('node:url')
const path=require('node:path')
;(async()=>{
 const b=await chromium.launch({channel:process.env.PULSE_BROWSER||'msedge'})
 try{
  const p=await b.newPage({viewport:{width:1080,height:800}})
  p.setDefaultTimeout(5000)
  const errors=[]
  p.on('pageerror',e=>{errors.push(e.message);console.error(e.stack)})
  await p.addInitScript(()=>{
    window.sent=[];window.chrome.webview={postMessage:o=>sent.push(o),addEventListener:(k,cb)=>window.emit=data=>cb({data})}
  })
  await p.goto(pathToFileURL(path.resolve('src/dashboard.html')).href)
  await p.addScriptTag({path:'src/studio.js'})
  const result=await p.evaluate(beforeOnly=>{
   const config={machines:[{name:'Ubuntu',running:true,managed:true,start:true,keep:true,state:'Running',plan:[]}],
    known:true,lang:0,pulse:true,widget:true,login:'On',history:[],held:[],selected:'Ubuntu',rules:[],flow:{steps:[]},logical:8}
   const sel=s=>document.querySelector(s)
   const canvas=document.createElement('canvas'),ctx=canvas.getContext('2d')
   const png=index=>{
    canvas.width=canvas.height=64
    const fill=ctx.createLinearGradient(0,0,42,64)
    fill.addColorStop(0,'rgb('+(index*37%256)+',181,243)')
    fill.addColorStop(1,'rgb(90,87,'+(index*7%256)+')')
    ctx.fillStyle=fill;ctx.beginPath();ctx.roundRect(2,2,60,60,10);ctx.fill()
    ctx.fillStyle='white';ctx.textAlign='center';ctx.font='bold 20px sans-serif';ctx.fillText(String(index),32,39)
    return canvas.toDataURL('image/png').split(',')[1]
   }
   const rows=Array.from({length:400},(_,i)=>({name:'Demo '+(i%160),exe:'Demo'+(i%160)+'.exe',path:'C:\\Example\\Demo'+(i%160)+'.exe',id:'p'+(100+i)+'-9',pid:100+i,cpu:1,mem:5000-i}))
   const icons=Object.fromEntries(rows.slice(0,160).map((r,i)=>[r.path,png(i)]))
   const metrics={total:16,memory:11,cpu:34,down:0.2,up:0.5,gpu:24,disk:0,rows}
   emit({init:{},page:-1,config})
   sel('[data-a="page:1"]').click()
   emit({metrics:{...metrics,icons}})
   if(sel('[data-a="flat"]'))sel('[data-a="flat"]').click()
   const icon=()=>sel('[data-row] img')?.src
   const first=icon()
   const frames=Array.from({length:28},(_,tick)=>{
      const state={...metrics,cpu:30+tick,rows:rows.map((r,i)=>({...r,cpu:i%3+tick/100,mem:r.mem+tick}))}
      return {full:[JSON.stringify({config}),JSON.stringify({metrics:{...state,icons}})],
       delta:[JSON.stringify({metrics:{...state,iconDelta:true}})]}
   })
   const values={full:[],delta:[]},sizes={}
   const run=(k,j)=>{
    const payload=frames[j][k]
    const start=performance.now()
    for(const text of payload)emit(JSON.parse(text))
    void document.body.offsetHeight
    const dt=performance.now()-start
    if(j>=4)values[k].push(dt)
    sizes[k]=(sizes[k]||0)+payload.reduce((n,x)=>n+x.length,0)
   }
   for(let j=0;j<frames.length;j++){
    const order=beforeOnly?['full']:j%2?['full','delta']:['delta','full']
    for(const k of order)run(k,j)
   }
   emit({metrics:{...metrics,iconDelta:!beforeOnly,...(beforeOnly?{icons}:{})}})
   const unchanged=first&&icon()===first
   const newIcons=Object.fromEntries(Object.keys(icons).map(name=>[name,icons[rows[1].path]]))
   emit({metrics:{...metrics,iconDelta:true,icons:newIcons}})
   const changed=icon()===('data:image/png;base64,'+icons[rows[1].path])
   emit({metrics:{...metrics,rows:[],iconDelta:true}})
   emit({metrics:{...metrics,iconDelta:true}})
   const dropped=!icon()
   emit({metrics:{...metrics,icons}})
   const median=k=>{const s=values[k].sort((a,b)=>a-b);return s.length?+((s[11]+s[12])/2).toFixed(2):null}
   return {full:sizes.full,delta:sizes.delta,fullMs:median('full'),deltaMs:median('delta'),unchanged,changed,dropped,restored:first===icon(),n:document.querySelectorAll('[data-row]').length}
  },!!process.env.PULSE_BASELINE)
  console.log('400 rows × 28 refreshes (JSON chars, median JS + layout ms)',JSON.stringify(result))
  assert.deepEqual(errors,[])
  assert.ok(result.unchanged&&result.restored&&result.n>0&&result.n<150)
  if(!process.env.PULSE_BASELINE)assert.ok(result.changed&&result.dropped&&result.delta<result.full*0.5)
  if(!process.env.PULSE_BASELINE){
   const stats=await p.evaluate(()=>{
      window.svc=Array.from({length:850},(_,i)=>({id:'worker'+i,name:'Worker '+i,mode:2,state:4,stop:true,pid:i+200,description:'Example service '+i,image:'icon1'}))
      const png=document.querySelector('[data-row] img').src.split(',')[1]
      document.querySelector('[data-a="page:5"]').click()
      emit({windows:svc,serviceIcons:{icon1:png}})
      const n=document.querySelectorAll('[data-svcindex]').length
      const time=[]
      for(let k=0;k<15;k++){
          const stamp=performance.now()
          emit({windowsDelta:[[0,{...svc[0],pid:2300+k}]],serviceCount:svc.length})
          void document.body.offsetHeight
          time.push(performance.now()-stamp)
      }
      return {total:svc.length,rendered:n,medianMs:+time.sort((a,b)=>a-b)[7].toFixed(2)}
   })
   console.log('Services, Windows delta and layout',JSON.stringify(stats))
   assert.ok(stats.rendered>15&&stats.rendered<80)
   const item=i=>p.locator('[data-svcindex="'+i+'"]')
   const area=p.locator('.tablearea')
   const text=await item(0).innerText()
   assert.ok(text.includes('2314'))
   assert.ok(await item(0).locator('img').count())
   assert.match(await p.locator('#svcCount').innerText(),/850/)
   await item(0).locator('button').focus()
   await p.keyboard.press('End')
   assert.ok(await item(849).locator('button').evaluate(e=>e===document.activeElement))
   assert.equal(await item(0).count(),0)
   await p.keyboard.press('PageUp')
   await p.keyboard.press('ArrowDown')
   const at=await p.evaluate(()=>+document.activeElement.closest('[data-svcindex]').dataset.svcindex)
   assert.ok(at>810&&at<849)
   await p.keyboard.press('Home')
   assert.ok(await item(0).locator('button').evaluate(e=>e===document.activeElement))
   await area.evaluate(e=>e.scrollTop=517*30)
   await item(517).waitFor()
   await item(517).click({button:'right'})
   assert.equal(await p.locator('#overlay .menuTitle b').innerText(),'Worker 517')
   assert.equal(await p.locator('[data-a="svcPid:717"]').count(),1)
   await p.keyboard.press('Escape')
   await p.locator('#findService').fill('Worker 829')
   assert.equal(await p.locator('[data-svcindex]').count(),1)
   assert.match(await item(0).innerText(),/Worker 829/)
   await p.mouse.move(1,1)
   await p.evaluate(()=>emit({windowsDelta:[[829,{...svc[829],pid:0,state:1}]],serviceCount:850}))
   assert.match(await item(0).innerText(),/Stopped/)
   await p.evaluate(()=>emit({windowsDelta:[[829,svc[13]]],serviceCount:850}))
   assert.equal((await p.evaluate(()=>sent.at(-1))).cmd,'listWindows')
   assert.match(await item(0).innerText(),/Worker 829/)
   await p.locator('#findService').fill('')
   await p.selectOption('[data-field="scope"]','1')
   await p.evaluate(()=>emit({linux:[{machine:'Ubuntu',units:svc.map((x,i)=>({id:'user/worker'+i+'.service',pid:121+i,state:'active',start:'enabled'}))}]}))
   await area.evaluate(e=>e.scrollTop=e.scrollHeight)
   await item(849).waitFor()
   assert.match(await item(849).innerText(),/worker849\.service/)
   await item(849).click({button:'right'})
   assert.ok(await p.locator('[data-a="svcPid:970"]').count())
   await p.keyboard.press('Escape')
   await p.locator('[data-a="page:6"]').click()
   await p.mouse.move(1,1)
   const group=p.locator('[data-a="branch:winservices"]')
   assert.match(await group.innerText(),/850/)
   assert.equal(await group.getAttribute('aria-expanded'),'false')
   await p.evaluate(()=>{
      window.closedGroup=document.querySelector('[data-a="branch:winservices"]')
      emit({windowsDelta:[[6,{...svc[6],mode:4}]],serviceCount:850})
   })
   assert.equal(await p.evaluate(()=>closedGroup.isConnected),true)
   await p.locator('#findApp').fill('worker6')
   assert.ok(await p.locator('#appRows .treeleaf').count()>1)
   const service=p.locator('#appRows .treeleaf').filter({has:p.locator('.namecell .cut',{hasText:/^Worker 6$/})})
   assert.match(await service.innerText(),/Disabled/)
   await p.locator('#findApp').fill('worker849.service')
   assert.equal(await p.locator('#appRows .treeleaf').count(),1)
   assert.match(await p.locator('#appRows .treeleaf').innerText(),/worker849\.service/)
   assert.deepEqual(errors,[])
  }
 }finally{await b.close()}
})().catch(e=>{console.error(e);process.exitCode=1})
