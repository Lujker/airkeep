// Process hierarchy, settings, snapshot semantics and secret-free export.
const {chromium}=require('playwright-core')
const assert=require('node:assert/strict')
const path=require('node:path')
const {pathToFileURL}=require('node:url')
;(async()=>{
 const b=await chromium.launch({channel:process.env.PULSE_BROWSER||'msedge'})
 try{
  for(const lang of [0,1]){
    const p=await b.newPage({viewport:{width:lang?940:1280,height:800}}),errors=[]
    p.setDefaultTimeout(5000)
    p.on('pageerror',err=>{errors.push(err.message);console.error(err.stack)})
    await p.addInitScript(()=>{
      window.sent=[];window.chrome.webview={postMessage:o=>sent.push(o),addEventListener:(k,cb)=>window.emit=data=>cb({data})}
      Object.defineProperty(navigator,'clipboard',{value:{writeText:async text=>{window.copied=text}}})
    })
    await p.goto(pathToFileURL(path.resolve('src/dashboard.html')).href)
    await p.addScriptTag({path:'src/studio.js'})
    await p.evaluate(lang=>{
      window.config={lang,known:true,logical:4,history:[],held:[],pulse:true,widget:true,login:'On',rules:[],flow:{steps:[]},
        machines:[{name:'GuestSecret',running:true,managed:true,start:true,keep:true,state:'Running',plan:[]},
          {name:'docker-desktop',running:true,managed:false,start:false,keep:false,state:'Running',plan:[]}]}
      emit({init:{},page:1,config})
      window.update=(seq=0,n=2)=>{
        const rows=Array.from({length:n},(_,i)=>({name:'Secret '+i,exe:'Task'+i+'.exe',path:'C:\\Secret\\Task'+i+'.exe',pid:200+i,ppid:i?199+i:0,
          id:'p'+(200+i)+'-'+(i===1&&seq?99:10+i),threads:5,mem:5000-i+seq,cpu:i%2?7:null}))
        emit({metrics:{total:16,memory:11,cpu:34,down:0.2,up:0.5,gpu:24,disk:0,rows}})
      }
      update()
      emit({linux:[{machine:'GuestSecret',procs:[{pid:42,ppid:1,token:'9000',exe:'api',user:'secret-user',unit:'worker.service',cpu:5,mem:190}]}]})
    },lang)
    const a=op=>p.locator('[data-a="'+op+'"]').first(),click=op=>a(op).click()
    const row=id=>p.locator('[data-row="'+id+'"]')
    await click('px:tools')
    if(process.env.PULSE_REPORT)await p.screenshot({path:process.env.PULSE_REPORT+'/tools-'+lang+'.png'})
    await click('px:group:1')
    assert.equal(await row('p201-11').count(),0)
    await click('expand:p200-10')
    assert.ok(await row('p201-11').isVisible())
    await row('p201-11').click({button:'right'})
    await click('px:star:p201-11')
    await click('px:tools');await click('px:favorites')
    assert.equal(await p.locator('[data-row]').count(),1)
    await click('px:favorites')
    await click('px:tools')
    await p.locator('[data-pxcol="3"]').uncheck()
    await p.locator('#pxName').fill('Memory & CPU')
    await click('px:saveView');await click('px:view:0')
    assert.equal(await p.locator('.pr.head>:nth-child(5)').isVisible(),false)
    await click('px:tools');await click('px:diff');await click('px:capture')
    await click('close')
    await p.evaluate(()=>{config.machines[0].running=false;emit({config});update(1)})
    await click('px:tools');await click('px:diff');await click('px:compare')
    const compare=await p.locator('.pxTable').innerText()
    if(process.env.PULSE_REPORT)await p.screenshot({path:process.env.PULSE_REPORT+'/diff-'+lang+'.png'})
    assert.match(compare,/PID reused|PID использован повторно/)
    assert.match(compare,/Source stopped|Источник остановлен/)
    assert.match(compare,/—/)
    await click('px:export')
    const text=await p.evaluate(()=>copied)
    assert.doesNotMatch(text,/secret|Task|pid|owner|exe/i)
    assert.ok(JSON.parse(text).some(x=>x.status==='reused'&&x.cpuPoints===null))
    await click('flat')
    await row('p200-10').click({button:'right'})
    await click('px:inspect:p200-10')
    await p.evaluate(()=>{
      const {request}=sent.findLast(j=>j.op==='read')
      emit({inspection:{id:'p200-10',request,owner:'user <script>',path:'C:/Task.exe',threads:[{id:11,base:8}],level:2,cpus:[0,1,2],tcp:[{local:'::1',remote:'',state:2}]}})
    })
    assert.match(await p.locator('#pxInspect').innerText(),/user <script>/)
    assert.equal(await p.locator('#pxInspect script').count(),0)
    if(process.env.PULSE_REPORT)await p.screenshot({path:process.env.PULSE_REPORT+'/inspect-'+lang+'.png'})
    await p.selectOption('[data-field=pxPriority]','1');await click('px:apply')
    const apply=await p.evaluate(()=>sent.findLast(j=>j.op==='apply'))
    assert.equal(apply.priority,1);assert.deepEqual(apply.cpus,[0,1,2]);assert.equal(apply.id,'p200-10')
    await p.locator('.top input').fill('Docker')
    const msg=await p.evaluate(()=>sent.findLast(j=>j.op==='containers'))
    assert.equal(msg.cmd,'inspector')
    await p.evaluate(()=>emit({inspection:{request:0,containers:[{ID:'dc',Image:'redis',Names:'cache',State:'running'}]}}))
    assert.ok(await a('px:container:0').isVisible())
    await p.locator('.top input').fill('GuestSecret')
    assert.match(await p.locator('#pxStrip').innerText(),/Stopped|Остановлено/)
    await p.locator('.top input').fill('')
    const result=await p.evaluate(()=>{
      const elapsed=[]
      for(let i=0;i<24;i++){
        const start=performance.now()
        update(i,6000);void document.body.offsetHeight
        elapsed.push(performance.now()-start)
      }
      return {p95:elapsed.slice(4).sort((a,b)=>a-b)[18],nodes:document.querySelectorAll('[data-row]').length}
    })
    assert.ok(result.nodes>0&&result.nodes<100)
    assert.deepEqual(errors,[])
    console.log('Process inspector and snapshots, 6000 rows, renderer p95 ms / DOM rows',lang,result)
    await p.close()
  }
 }finally{await b.close()}
})().catch(err=>{console.error(err);process.exitCode=1})
