// Check the self-contained file with no live MCP or host, including mobile
// input, focus return and the two-block sample's actual validation results.
const {out}=require('./air-practice')
const {open}=require('./air-fixture')
const {pathToFileURL}=require('node:url')
const fs=require('node:fs'),path=require('node:path')
const assert=require('node:assert/strict')
const uri=pathToFileURL(out).href
async function exercise(b,width,lang,dark){
 const touch=width<500
 const p=await b.newPage({offline:true,colorScheme:dark?'dark':'light',hasTouch:touch,reducedMotion:'reduce',
    viewport:{width,height:width<360?680:846}})
 const errors=[]
 p.on('pageerror',e=>errors.push(e.message))
 p.on('request',req=>{
   const s=req.url().split('#')[0]
   if(![uri,'about:srcdoc','about:blank'].includes(s)&&!s.startsWith('data:'))errors.push('Outbound')
 })
 p.setDefaultTimeout(11000)
 const l=sel=>p.locator(sel).first()
 const run=async sel=>touch?l(sel).tap():l(sel).click()
 const editor=p.frameLocator('#screen').locator('#actionGuide')
 const shot=tag=>p.screenshot({path:path.join(path.dirname(out),'practice-'+width+'-'+tag+'.png'),animations:'disabled'})
 const check=async()=>{
    assert.deepEqual(errors,[])
    const bad=await p.evaluate(()=>{
      const view=document.getElementById('agentlesson').shadowRoot
      if(document.documentElement.scrollWidth>innerWidth+2)return ['width']
      if(!view||!document.querySelector('#agentbox').open)return []
      return [document.querySelector('#agentbox'),...view.querySelectorAll('button,.step,pre,h3,h4,.outcome,textarea')].filter(el=>
        el.clientWidth>0&&(el.scrollWidth>el.clientWidth+2||el.tagName==='BUTTON'&&el.scrollHeight>el.clientHeight+1)
      ).map(el=>el.tagName+':'+el.clientWidth+'/'+el.scrollWidth)
    })
    assert.deepEqual(bad,[])
 }
 try{
    await p.goto(uri+(lang==='ru'?'#ru/actions':''))
    await check()
    await editor.locator('[data-g="check"]').first().waitFor()
    await run('#agent')
    await l('#agentbox[open]').waitFor()
    assert.equal(await l('html').getAttribute('lang'),lang)
    assert.equal(await l('#agentlesson').getAttribute('data-dark'),dark?'':null)
    assert.equal(await l('[data-case="0"]').textContent(),lang==='ru'?'Чтение':'Read')
    assert.equal(await l('[aria-pressed=true]').getAttribute('data-case'),'0')
    await shot('read')
    await run('#agentlesson summary')
    for(const i of [1,2,3,4,5,0]){
       await run('[data-case="'+i+'"]')
       const source=await p.locator('#agentlesson pre').allTextContents()
       assert.equal(source.length,i===4?4:2)
       const [req,res,other,both]=source.map(v=>JSON.parse(v))
       assert.equal(req.connection,i===4?'office':'orders')
       assert.equal(res.valid,![3,5].includes(i))
       assert(!res.executed&&!res.queued)
       if(res.valid){
         assert(res.disabled)
         assert.equal(res.repeatsWrite,i===2)
         assert.equal(res.changes,i===1||i===2)
       }
       if(i===4){
         assert.equal(other.connection,'orders')
         assert.deepEqual(other.actions,['count'])
         assert.equal(both.disabled,true)
         assert.match(await l('#agentlesson #link').innerText(),/okTo = 1/)
       }
       if(i===3){assert.equal(res.code,'action_unavailable');assert.equal(res.position,2)}
       if(i===5)assert.equal(res.code,'revision_changed')
       await check()
       if([2,3,5].includes(i)){
         await run('#agentlesson .alt')
         assert.equal(await l('[data-case][aria-pressed=true]').getAttribute('data-case'),i===2?'1':'0')
       }
    }
    await run('#agentlesson summary')
    await run('[data-case="4"]')
    await l('#agentbox').evaluate(e=>e.scrollTop=0)
    await shot('pair')
    await run('#agentlesson details:last-of-type summary')
    await run('#agentlesson .prompt')
    assert(await l('#agentlesson textarea').evaluate(x=>x.readOnly&&x.selectionStart===0&&x.selectionEnd===x.value.length&&x.value.includes('pulse_check_workflow')))
    await check()
    if(touch)await run('#agent-close')
    else await p.keyboard.press('Escape')
    await p.locator('#agentbox[open]').waitFor({state:'detached'})
    if(!touch&&lang==='ru')assert.equal(await p.evaluate(()=>document.activeElement?.id),'agent')
    if(lang==='ru'){
       await editor.locator('[data-g="check"]').first().click()
       await editor.locator('.proof .good').first().waitFor()
    }
    await run('#tone')
    await p.locator(dark?'html[data-tone="light"]':'html[data-tone="dark"]').waitFor()
    await run('#agent')
    assert.equal(await l('#agentlesson').getAttribute('data-dark'),dark?null:'')
    assert.equal(await l('[data-case][aria-pressed=true]').getAttribute('data-case'),'4')
    await run('#agent-close')
    await run('#lang')
    await run('#agent')
    assert.equal(await l('[data-case="0"]').textContent(),lang==='ru'?'Read':'Чтение')
    await check()
    console.log('Offline MCP lesson ·',width,lang,dark?'dark':'light','· 6 outcomes, corrections, handoff, theme and language')
 }finally{await p.close()}
}
;(async()=>{
 const source=fs.readFileSync(out,'utf8')
 assert(!source.includes('chrome.webview'))
 assert.doesNotMatch(source,/\b[A-Z]:[\\/]+Users[\\/]+(?!Demo\b|Public\b)[A-Za-z0-9._-]+/i)
 assert(source.includes("default-src 'none'")&&source.includes('sandbox="allow-scripts"'))
 const b=await open()
 try{for(const t of [[390,'ru',false],[320,'en',true],[760,'en',false],[1180,'ru',true]])await exercise(b,...t)}
 finally{await b.close()}
})().catch(e=>{console.error(e.stack?.slice(0,800));process.exitCode=1})
