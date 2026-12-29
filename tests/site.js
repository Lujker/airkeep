// The gallery contains only synthetic data. All interactive checks run offline.
const {chromium}=require('playwright-core')
const assert=require('node:assert/strict')
const path=require('node:path')
const {pathToFileURL}=require('node:url')
const fs=require('node:fs')
const {execFileSync}=require('node:child_process')
const root=path.join(__dirname,'..'),docs=path.join(root,'docs'),out=path.join(root,'build/site-assets')
const url=pathToFileURL(path.join(docs,'index.html')).href
const save=(p,name,more={})=>p.screenshot({path:path.join(out,name+'.png'),animations:'disabled',...more})
const names=['overview','resources','wsl','board','actions','diagnostics','cleanup','inbox']
async function inspect(b,w,lang,portable=false){
 const p=await b.newPage({viewport:{width:w,height:850},offline:true,colorScheme:'light',reducedMotion:'reduce',locale:lang==='ru'?'ru-RU':'en-US'})
 const problems=[]
 p.on('pageerror',err=>problems.push(err.message))
 p.on('request',req=>{if(!/^(?:file|data):/.test(req.url()))problems.push(req.url())})
 p.on('requestfailed',req=>{if(req.failure()?.errorText!=='net::ERR_ABORTED')problems.push(req.url().slice(0,90))})
 p.setDefaultTimeout(5500)
 try{
  const address=portable?pathToFileURL(path.join(out,'Airkeep-Tour.html')).href:url
  await p.goto(address+'?lang='+lang)
  const click=s=>p.locator(s).first().click()
  const selector=name=>'[data-demo="'+name+'"]'
  const tone=name=>click('[data-tone="'+name+'"]')
  const image=async(name,language,skin)=>{
    const info=await p.locator('#screen').evaluate(async n=>{
      await n.decode()
      return [n.naturalWidth,n.naturalHeight,n.getAttribute('src').slice(0,90),n.alt,n.offsetWidth]
    })
    assert.deepEqual(info.slice(0,2),[1260,842])
    assert.ok(info[4]>=w*.7||info[4]>=1000)
    if(portable)assert.ok(info[2].startsWith('data:image/png;base64,'))
    else assert.equal(info[2],'airkeep-'+name+'-'+skin+(language==='ru'?'-ru':'')+'.png')
    assert.ok(info[3].includes('Airkeep'))
  }
  const audit=async language=>{
    assert.equal(await p.locator('html').getAttribute('lang'),language)
    const result=await p.evaluate(async()=>{
     await Promise.all([...document.images].filter(x=>x.hasAttribute('src')).map(x=>x.decode()))
     const broken=[]
     for(const el of document.querySelectorAll('body,section,header,footer,figcaption,.peek,.islands,.desk,.manuals a,#views button,h1,h2,.toolbar,.downloads,.brand')){
        const r=el.getBoundingClientRect()
        if(!r.width)continue
        if(r.left< -2||r.right>innerWidth+2||el.scrollWidth>el.clientWidth+3)broken.push([el.id||el.className||el.tagName,el.scrollWidth,el.clientWidth])
     }
     const guides=Array.from(document.querySelectorAll('[data-guide]'),n=>n.getAttribute('href'))
     const links=Array.from(document.querySelectorAll('a[href^="#"]'),n=>!!document.querySelector(n.hash))
     const unnamed=Array.from(document.querySelectorAll('button,a')).filter(n=>!n.textContent.trim()&&!n.getAttribute('aria-label')).length
     return {broken,guides,links,unnamed,release:document.querySelector('.primary').href,
       active:document.querySelectorAll('[data-demo][aria-pressed=true]').length,
       icons:[...document.querySelectorAll('svg path')].every(x=>x.getAttribute('d')?.startsWith('M'))}
    })
    assert.deepEqual(result.broken,[],w+' '+language+' '+JSON.stringify(result.broken))
    assert.ok(result.links.every(Boolean)&&result.icons)
    assert.equal(result.unnamed,0)
    assert.equal(result.active,1)
    assert.ok(result.release.includes('/releases/latest/download/Airkeep-Setup-x64.exe'))
    assert.equal(await p.locator('#tryDemo').getAttribute('href'),
      (portable?'https://lujker.github.io/wsl-pulse/':'')+'demo.html#'+language+'/home')
    assert.equal(await p.locator('.manuals [data-guide]').count(),9)
    assert.equal(await p.locator('.downloads a').count(),5)
    assert.ok(result.guides.length>=9)
    for(const name of result.guides){
      assert.equal(name.endsWith('.ru.md'),language==='ru')
      if(portable)assert.ok(name.includes('/docs/guides/'))
      else assert.ok(fs.existsSync(path.join(docs,name)),name)
    }
  }
  await image('overview',lang,'light')
  await audit(lang)
  if(!portable)await save(p,'site-'+w+'-'+lang,{fullPage:w===412||w===1440})
  for(const skin of ['light','dark']){
    await tone(skin)
    for(const name of names){
      await click(selector(name))
      await image(name,lang,skin)
    }
  }
  await p.emulateMedia({colorScheme:'light'})
  assert.equal(await p.locator('html').getAttribute('data-skin'),'dark')
  await tone('system')
  await image('inbox',lang,'light')
  await p.emulateMedia({colorScheme:'dark'})
  await p.waitForFunction(()=>document.documentElement.dataset.skin==='dark')
  await image('inbox',lang,'dark')
  await p.locator(selector('inbox')).press('ArrowRight')
  await image('overview',lang,'dark')
  await click('#open')
  await p.locator('dialog[open]').waitFor()
  await p.keyboard.press('ArrowRight')
  await image('resources',lang,'dark')
  await click('#zoom')
  assert.equal(await p.locator('#full').evaluate(e=>e.offsetWidth),1260)
  await p.keyboard.press('Escape')
  assert.ok(await p.locator('dialog').isHidden())
  assert.equal(await p.evaluate(()=>document.activeElement.id),'open')
  for(const part of ['apps','load','task']){
    await click('[data-island="'+part+'"]')
    assert.ok(await p.locator('[data-panel="'+part+'"]').isVisible())
  }
  await click('[data-answer="week"]')
  assert.ok(await p.locator('#answered').isVisible())
  await click('#lang')
  const other=lang==='ru'?'en':'ru'
  await audit(other)
  await image('resources',other,'dark')
  await click('#again')
  assert.ok(await p.locator('#question').isVisible())
  await click('#lang')
  await click(selector('overview'))
  await image('overview',lang,'dark')
  await p.evaluate(()=>window.scrollTo(0,0))
  if(!portable&&[320,412,1440].includes(w))await save(p,'night-'+w+'-'+lang)
  assert.deepEqual(problems,[])
 }finally{await p.close()}
}
async function tryDemo(b,w,lang){
 const p=await b.newPage({viewport:{width:w,height:820},hasTouch:w<=412,offline:true,reducedMotion:'reduce'})
 const issues=[]
 const demo=pathToFileURL(path.join(docs,'demo.html')).href
 p.on('pageerror',e=>issues.push(e.message))
 p.on('request',req=>{
  if(!req.url().startsWith(demo)&&!req.url().startsWith('data:')&&!req.url().startsWith('about:'))issues.push(req.url().slice(0,40))
 })
 const tap=target=>w<=412?target.tap():target.click()
 p.setDefaultTimeout(7500)
 const open=async part=>{
   await p.goto('about:blank')
   await p.goto(demo+'#'+lang+'/'+part)
   assert.equal(await p.locator('#screen').getAttribute('sandbox'),'allow-scripts')
   assert.equal(await p.locator('html').getAttribute('lang'),lang)
   assert.equal(await p.evaluate(()=>document.documentElement.scrollWidth>document.documentElement.clientWidth),false)
   return p.frameLocator('#screen')
 }
 try{
   await (await open('home')).locator('[data-widget=delta]').waitFor()
   for(const [part,count] of [['actions/tour',4],['actions/tabs',2]]){
      const editor=(await open(part)).locator('#actionGuide')
      await editor.locator('[data-g=studyJourney][aria-pressed=true]').waitFor()
      for(const op of ['Share','Visit','Response','Add'])await tap(editor.locator('[data-g=study'+op+']'))
      assert.equal(await editor.locator('.flow li[data-index]').count(),count)
   }
   await (await open('settings/skill')).locator('#skillGuide').waitFor()
   await open('agent')
   await p.locator('#agentbox[open]').waitFor()
   assert.equal(await p.locator('#agentlesson [data-case]').count(),6)
   await tap(p.locator('#agent-close'))
   assert.deepEqual(issues,[])
   console.log('Demo passed',lang,w,'home, site, tabs, guide and exercises without remote requests')
 }finally{await p.close()}
}
function guideLinks(){
 const guides=path.join(docs,'guides')
 const pages=[...fs.readdirSync(guides).filter(f=>f.endsWith('.md')).map(f=>path.join(guides,f)),path.join(root,'README.md'),path.join(root,'README.ru.md')]
 for(const file of pages){
  for(const [,url] of fs.readFileSync(file,'utf8').matchAll(/\]\(([^)#?]+)/g)){
   if(/^([a-z]+:|\/)/i.test(url))continue
   const dest=path.resolve(path.dirname(file),decodeURIComponent(url))
   assert.ok(dest.startsWith(root+path.sep)&&fs.existsSync(dest),'Missing local link in '+path.basename(file)+' → '+url)
   assert.ok(fs.readdirSync(path.dirname(dest)).includes(path.basename(dest)),'Wrong case for '+url)
  }
 }
}
;(async()=>{
 guideLinks()
 fs.mkdirSync(out,{recursive:true})
 if(process.argv.includes('--assets')){
    execFileSync(process.execPath,[path.join(root,'tests/air-pages.js')],{stdio:'inherit'})
    return
 }
 const b=await chromium.launch({channel:process.env.PULSE_BROWSER||'msedge'})
 try{
   const portable=process.argv.includes('--portable')
   if(!portable)for(const [w,lang] of [[360,'ru'],[1100,'en']])await tryDemo(b,w,lang)
   for(const w of portable?[390,1280]:[320,360,412,760,1024,1440])for(const lang of ['en','ru'])await inspect(b,w,lang,portable)
   console.log(portable?'Offline single-file gallery':'Local site at six widths','passed · guides, two languages, 32 screenshots, theme, gallery, keyboard, sample replies, stable download')
 }finally{await b.close()}
})().catch(err=>{console.error(err);process.exitCode=1})
