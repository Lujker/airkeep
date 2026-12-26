// The site uses only synthetic data hosted on file: URLs. Do not copy real profiles.
const {chromium}=require('playwright-core')
const assert=require('node:assert/strict')
const path=require('node:path')
const {pathToFileURL}=require('node:url')
const fs=require('node:fs')
const {execFileSync}=require('node:child_process')
const {setup,verifyLayout}=require('./diagnostics')
const root=path.join(__dirname,'..'),docs=path.join(root,'docs'),out=path.join(root,'build/site-assets')
const local=file=>pathToFileURL(file).href
const save=(p,name)=>p.screenshot({path:path.join(out,name+'.png'),animations:'disabled'})
async function assets(b,lang){
 const suffix=lang?'-ru':''
 const {page,errors}=await setup(b,lang,1,1360,850)
 try{
  await verifyLayout(page)
  await page.mouse.move(1,1)
  await save(page,'diagnostics-preview'+suffix)
  await page.addScriptTag({path:'src/inbox.js'})
  await page.evaluate(lang=>{
   const at=new Date(2026,11,26,14,32,0).getTime()
   const rows=[
    {id:1,e:[at-60000,3,2,'nginx','Ubuntu-24.04',3],back:at,read:false},
    {id:2,e:[at-180000,8,7,'','',1],by:'IDE',title:lang?'Проверить сборку?':'Review the build?',text:lang?'Готовы отчёты о загрузке CPU и ОЗУ. Какую раскладку сравнить?':'CPU and memory reports are ready. Which layout should we compare?',question:true,read:false},
    {id:3,e:[at-240000,5,6,'','',1],read:true},
    {id:4,e:[at-420000,8,7,'','',1],by:'Build',title:lang?'Сборка интерфейса':'Building the dashboard',text:lang?'Проверка двух языков':'Testing both languages',read:false,progress:73},
   ].map(x=>({first:x.e[0],later:0,pin:false,...x}))
   window.sampleFeed={revision:1,open:true,unread:3,waiting:1,rows,prefs:{quiet:false,scheduled:false,private:false,keep:7,start:1320,end:420,routes:[1,1,1,1,2,2,2,1,1]}}
   emit({mail:sampleFeed})
  },lang)
  await page.locator('#wpMail #term').waitFor({timeout:2000})
  await save(page,'inbox'+suffix)
  assert.deepEqual(errors,[])
 }finally{await page.close()}
 const p=await b.newPage({offline:true,viewport:{width:1280,height:800}})
 try{
  p.on('pageerror',err=>errors.push(err.message))
  await p.goto(local(path.join(root,'build/desktop-lab/Pulse-Desktop'+(lang?'-RU':'')+'.html')))
  await p.locator('#middle button').click()
  await p.mouse.move(2,2)
  await p.locator('#reply').waitFor()
  await save(p,'desktop-lab'+suffix)
  assert.deepEqual(errors,[])
 }finally{await p.close()}
}
async function inspect(b,w,lang){
 const p=await b.newPage({viewport:{width:w,height:850},offline:true})
 const problems=[]
 p.on('pageerror',err=>problems.push(err.message))
 p.on('request',req=>{if(!req.url().startsWith('file://'))problems.push(req.url())})
 p.on('requestfailed',req=>problems.push(req.url()))
 p.setDefaultTimeout(3500)
 try{
  await p.goto(local(path.join(docs,'index.html'))+'?lang='+lang)
  const audit=async language=>{
   await p.evaluate(async()=>{
    // Lazy images in an inactive tab have no intersection until selected.
    const all=Array.from(document.images)
    for(const img of all)img.loading='eager'
    await Promise.race([Promise.all(all.map(img=>img.decode())),new Promise((_,no)=>setTimeout(()=>no(new Error('Image did not decode')),6500))])
   })
   assert.equal(await p.locator('html').getAttribute('lang'),language)
   const result=await p.evaluate(()=>{
    const broken=[]
    for(const n of document.querySelectorAll('section,header,footer,.study-text,.studies-grid,.guide-link')){
     const r=n.getBoundingClientRect()
     // The hero's decorative halo deliberately extends into the page gutters.
     if(r.left< -2||r.right>innerWidth+2||r.left+n.scrollWidth>innerWidth+2||(!n.matches('.hero')&&n.scrollWidth>n.clientWidth+3))broken.push(n.id||n.className||n.tagName)
    }
    const names=Array.from(document.querySelectorAll('[data-guide]'),n=>n.getAttribute('href'))
    const main=Array.from(document.querySelectorAll('.studies img'),n=>[n.naturalWidth,n.naturalHeight,n.getAttribute('src')])
    const links=Array.from(document.querySelectorAll('a[href^="#"]'),n=>document.querySelector(n.hash)!=null)
    return {broken,names,main,links,release:document.querySelector('.primary').href}
   })
   assert.deepEqual(result.broken,[],w+' '+language+' '+result.broken.join(','))
   assert.ok(result.links.every(Boolean))
   assert.ok(result.release.includes('/releases/latest/download/WSL-Pulse-Setup-x64.exe'))
   for(const name of result.names){
     assert.ok(name.endsWith(language==='ru'?'.ru.md':'.md'))
     assert.ok(fs.existsSync(path.join(docs,name)),name)
   }
   for(const [x,y,src] of result.main){
    assert.deepEqual([x,y],src.includes('diagnostics-preview')?[1360,850]:[1280,800])
    assert.equal(src.endsWith('-ru.png'),language==='ru')
   }
  }
  await audit(lang)
  for(const name of ['workflow','events','explorer','profiles','performance']){
   await p.locator('[data-demo="'+name+'"]').click()
   assert.ok(await p.locator('#'+name).isVisible())
  }
  await p.locator('#lang').click()
  await audit(lang==='ru'?'en':'ru')
  await p.locator('#lang').click()
  await p.evaluate(()=>{document.documentElement.style.scrollBehavior='auto';document.querySelector('#testing').scrollIntoView()})
  await save(p,'site-'+w+'-'+lang)
  assert.deepEqual(problems,[])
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
 const b=await chromium.launch({channel:process.env.PULSE_BROWSER||'msedge'})
 try{
  if(process.argv.includes('--assets')){
   execFileSync(process.execPath,[path.join(root,'tools/desktop-lab.js')])
   for(const lang of [1,0])await assets(b,lang)
   console.log('Prepared synthetic images under build/site-assets')
  }else{
   for(const w of [320,360,412,760,1024,1440])for(const lang of ['en','ru'])await inspect(b,w,lang)
   console.log('Site local assets and guides, language toggles, tabs and stable download links passed at six widths')
  }
 }finally{await b.close()}
})().catch(err=>{console.error(err);process.exitCode=1})
