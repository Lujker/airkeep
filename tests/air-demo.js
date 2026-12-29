// Exports an offline sample of exactly the shipping cleanup flow. No host capabilities.
const fs=require('node:fs')
const {showFixture,open}=require('./air-fixture')
const {sample}=require('./air-clean')
const assert=require('node:assert/strict')
const {pathToFileURL}=require('node:url')
function bridge(){
 window.airDemo={webview:{addEventListener:(k,cb)=>window.emit=data=>cb({data}),postMessage:msg=>window.demoSend?.(msg)}}
}
function start(data){
 const lang=location.hash.includes('en')?0:1
 const theme=location.hash.includes('dark')?'dark':'light'
 const prefs={widgets:{order:['graphs','dist','load','delta','events','storage']}}
 showFixture({lang,page:0,theme,prefs})
 let active=null,rows=data.rows
 const finish=o=>emit({housekeeping:o})
 window.demoSend=msg=>{
   if(msg.cmd!=='housekeeping')return
   if(msg.op==='cancel'&&active){clearInterval(active);active=null;finish({op:'scan',cancelled:true,count:39});return}
   if(msg.op==='scan'){
     const choice=document.querySelector('#demoKind').value
     let count=0
     active=setInterval(()=>{
       count+=34
       finish({op:'scan',progress:true,count})
       if(count===data.count){
         clearInterval(active);active=null
         if(choice==='error')finish({op:'scan',error:'denied'})
         else finish({...data,rows:choice==='empty'?[]:rows})
       }
     },180)
   }
   if(msg.op==='prepare'){
     const selected=rows.filter(r=>msg.ids.includes(r.id))
     finish({op:'prepare',proof:'sample',total:selected.reduce((n,x)=>n+x.bytes,0),count:selected.length})
   }
   if(msg.op==='remove'){
     const selected=rows.filter(r=>msg.ids.includes(r.id))
     const skipped=selected.filter(r=>r.id===3)
     const sum=a=>a.reduce((n,x)=>n+x.bytes,0)
     rows=rows.filter(r=>!selected.includes(r)||skipped.includes(r))
     setTimeout(()=>finish({op:'remove',report:{availableBefore:5100*1048576,availableAfter:5100*1048576+Math.floor((sum(selected)-sum(skipped))/4096)*4096,planned:sum(selected),bytes:sum(selected)-sum(skipped),removed:selected.length-skipped.length,skipped:skipped.length,issues:skipped.map(r=>({name:r.name,reason:'changed'}))}}),460)
   }
   if(msg.op==='folder'||msg.op==='apps')finish({op:msg.op,rows:[],cancelled:true})
 }
 emit({metrics:{...metrics,volumes:[{drive:'C:',free:5100,total:121024}]}})
 const [demo,normal,error,empty,reset,tone]=lang?['Демо · очистка','Пример','Отказ доступа','Пусто','Сброс','Тема']:['Cleanup demo','Files','Access denied','Empty','Reset','Theme']
 const bar=document.createElement('aside')
 bar.innerHTML='<b>'+demo+'</b><select id="demoKind" aria-label="'+demo+'"><option value="files">'+normal+'</option><option value="error">'+error+'</option><option value="empty">'+empty+'</option></select><button id="demoTone">'+tone+'</button><button id="demoReset">'+reset+'</button>'
 document.body.append(bar)
 bar.querySelector('#demoTone').onclick=()=>{
    const el=document.createElement('button')
    el.dataset.a='akTheme:'+(document.documentElement.dataset.tone==='dark'?'light':'dark')
    document.querySelector('#wpulse').append(el);el.click();el.remove()
 }
 bar.querySelector('#demoReset').onclick=()=>location.reload()
 document.addEventListener('click',e=>{
   const b=e.target.closest('button')
   if(b&&!bar.contains(b)&&!/^(disk:|akTheme:|page:0$|insight:3$)/.test(b.dataset.a||'')){e.stopPropagation();e.preventDefault()}
 },true)
}
const html=fs.readFileSync('src/dashboard.html','utf8').replaceAll('window.chrome.webview','window.airDemo.webview')
 .replace('<title>','<meta name="viewport" content="width=device-width,initial-scale=1"><title>')
 .replace('<script>','<script>('+bridge+')()</script><script>')
 .replace('</body>',()=>'<style>#wpulse{height:calc(100dvh - 44px)!important}body{display:flex;flex-direction:column-reverse}body>aside{display:flex;align-items:center;justify-content:center;gap:8px;min-height:44px;background:var(--panel);color:var(--fg);font:13px system-ui}body>aside :is(select,button){border:1px solid var(--edge);background:var(--raised);border-radius:8px;color:var(--accent);padding:5px 8px}#wpulse :is(.frame,.jumpOpen,.nav .rail,.optimizerNav,.akDisk .akCards:not(.three),.nav .ib,.wEdit){display:none!important}#wpulse{padding-left:12px!important}#wpulse .akAlert{outline:2px solid var(--accent)}#wpulse .nav{height:44px!important;margin:0;padding:0!important}#wpulse .widgetGrid{pointer-events:none;opacity:.85}#wpulse .top{display:none!important}@media(max-width:600px){body>aside{gap:4px;font-size:11px}body>aside :is(select,button){max-width:102px;padding:4px}} </style><script>'+showFixture+'\n;('+start+')('+JSON.stringify(sample)+')</script></body>')
const file='build/airkeep/Airkeep-demo.html'
fs.writeFileSync(file,html)
;(async()=>{
 const b=await open()
 try{
  for(const w of [390,1120]){
    const p=await b.newPage({viewport:{width:w,height:820},offline:true})
    p.setDefaultTimeout(2500)
    const errors=[]
    p.on('pageerror',e=>errors.push(String(e)))
    await p.goto(pathToFileURL(file).href)
    await p.click('#demoTone')
    assert.equal(await p.locator('html').getAttribute('data-tone'),'dark')
    for(const action of ['low','scan','select','pick:2','review','apply'])await p.click('[data-a="disk:'+action+'"]')
    await p.waitForSelector('.akCards.three')
    assert.deepEqual(errors,[])
    console.log(w,'offline renderer OK')
    await p.close()
  }
 }finally{await b.close()}
})().catch(e=>{console.error(e);process.exitCode=1})
