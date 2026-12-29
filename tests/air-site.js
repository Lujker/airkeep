// Feed exactly the expression bundled in the native site adapter with a
// controlled, offline page. These checks complement the hidden WebView2 host.
'use strict'
const { chromium }=require('playwright-core')
const fs=require('node:fs'),assert=require('node:assert/strict')
const program=fs.readFileSync('src/web_actions.hpp','utf8').split('LR"site(')[1].split(')site"')[0].trim()
assert(program.endsWith('('))
async function test(browser,width,scale){
 const page=await browser.newPage({offline:true,viewport:{width,height:740},deviceScaleFactor:scale})
 const issues=[]
 page.on('pageerror',err=>issues.push(err.message))
 page.on('request',req=>issues.push(req.url()))
 await page.setContent('<!doctype html><meta charset="utf-8">'+
   '<style>input,button,select{margin:4px;display:block} body{margin:8px} label, output{display:block;width:180px}</style>'+
   '<button data-test="apply"><span id="icon">Apply</span></button><button>Other</button>'+
   '<input name="keyword" value="sensitive-example"><input type=password>'+
   '<label>Одноразовый код <input id="code"></label><input id="accessKey">'+
   '<input aria-label="Security PIN" autocomplete="off"><input type="checkbox" id="remember">'+
   '<select name="mode"><option selected value="private">All</option><option>Cases</option><option disabled>Off</option>'+
   '<optgroup disabled><option>Group</option></optgroup><option hidden>Hidden</option><option style="display:none">Old</option>'+
   '<option>Repeat</option><option>Repeat</option><option>contact@example.org</option><option>Passcode</option>'+
   '<option label="Февраль" value="not-for-the-editor">Unrelated</option></select>'+
   '<output id="ready">159</output><div aria-hidden="true"><button id="hidden">Other</button></div>'+
   '<table id="amounts"><tbody><tr><td>cat</td><td>23</td></tr><tr><td>owl</td><td>-7</td></tr></tbody></table>'+
   '<a href="https://elsewhere.invalid" id="leave">Not allowed</a>'+
   '<div style="height:1000px"></div><button id="below">Bottom</button>')
 const run=(...data)=>page.evaluate(program+JSON.stringify(data)+')')
 const point=async selector=>{
   const xy=await page.locator(selector).evaluate(el=>{
      const r=el.getBoundingClientRect()
      return [(r.x+r.width/2)/innerWidth,(r.y+r.height/2)/innerHeight,0]
   })
   const response=await run('','','','point',xy)
   assert.doesNotMatch(JSON.stringify(response),/sensitive-example|Not allowed|159"|>23</)
   return response
 }
 await page.evaluate(()=>{
   window.effects={clicks:0,changes:0,input:0}
   const watch=t=>()=>(effects[t]++)
   window.addEventListener('click',watch('clicks'),true)
   window.addEventListener('change',watch('changes'),true)
   window.addEventListener('input',watch('input'),true)
 })
 const scan=await run('','','','survey')
 assert.equal(scan[0],1)
 assert.equal(scan[2],false)
 const options=scan[1].map(x=>x[0])
 for(const role of ['button','check','input','number','select','table'])assert(options.includes(role),role)
 assert.equal(options.filter(t=>t==='input').length,1)
 assert(!/accessKey|Security PIN|#code|password|159|cat|owl|Cases|contact|private|below|sensitive-example|hidden|leave/i.test(JSON.stringify(scan)))
 assert.equal(await page.evaluate(()=>window.scrollY),0)
 await page.evaluate(()=>{
   document.body.insertAdjacentHTML('beforeend',
     '<div style="overflow:hidden;height:1px"><button style="margin-top:42px" id=clipped>Clipped</button></div>'+
     '<button style="position:absolute;top:-1500px" id=away>Away</button><button style="position:fixed;top:200vh" id=fixed>Out</button>')
 })
 const inventory=await run('','','','inventory')
 assert.deepEqual(inventory[1].slice(0,inventory[3]),scan[1])
 assert.equal(inventory[1].length,scan[1].length+1)
 assert.equal(inventory[1].at(-1)[3],'Bottom')
 assert.equal(await page.evaluate(()=>window.scrollY),0)
 const id=await point('#icon')
 assert.deepEqual(id.slice(0,5),[1,'button','button[data-test="apply"]','stable','apply'])
 const name=await point('[name=keyword]')
 assert.equal(name[1],'input')
 assert.equal((await point('#remember'))[1],'check')
 assert.equal((await point('#ready'))[1],'number')
 const col=await point('#amounts tr:first-child td:last-child')
 assert.equal(col[1],'cell')
 assert.deepEqual(await run('sum',col[5],'','probe'),[1])
 assert.deepEqual(await run('sum',col[5]),[1,16])
 assert.deepEqual(await run('rows',col[6]),[1,2])
 const waiting=(op,selector)=>run(op,selector,'','run',['','',true])
 await page.evaluate(()=>{
    document.querySelector('#remember').indeterminate=true
    document.querySelector('#ready').setAttribute('aria-busy','true')
    document.querySelector('#amounts td:last-child').textContent='Loading'
    document.querySelector('button').disabled=true
 })
 assert.deepEqual(await waiting('checked','#remember'),[0])
 assert.deepEqual(await run('checked','#remember'),[-1])
 assert.deepEqual(await waiting('read','#ready'),[0])
 assert.deepEqual(await waiting('sum',col[5]),[0])
 assert.deepEqual(await waiting('wait',id[2]),[0])
 assert.deepEqual(await waiting('wait','input[type=password]'),[-1])
 await page.evaluate(()=>{
    document.querySelector('#remember').indeterminate=false
    document.querySelector('#ready').removeAttribute('aria-busy')
    document.querySelector('#amounts td:last-child').textContent='23'
    document.querySelector('button').disabled=false
 })
 assert.deepEqual(await waiting('checked','#remember'),[1,0])
 assert.deepEqual(await waiting('read','#ready'),[1,159])
 assert.deepEqual(await waiting('sum',col[5]),[1,16])
 assert.deepEqual(await waiting('wait',id[2]),[1])
 assert.deepEqual(await page.evaluate(()=>effects),{clicks:0,changes:0,input:0})
 for(const q of ['#code','#accessKey','input[type=password]','[aria-label="Security PIN"]','#leave','#hidden']){
   assert.deepEqual(await point(q),[-1],q)
   assert.notEqual((await run('fill',q,'other','probe'))[0],1)
   assert.notEqual((await run('',q,'','locate'))[0],1)
   assert.notEqual((await run('',q,'','options'))[0],1)
 }
 assert.deepEqual(await run('read','#ready','','probe'),[1])
 assert.deepEqual(await run('click',id[2],'','probe'),[1])
 assert.deepEqual(await run('select','select','Cases','probe'),[1])
 assert.deepEqual(await run('select','select','Off','probe'),[0])
 const choices=()=>run('','select','','options')
 assert.deepEqual(await choices(),[1,['All','Cases','Февраль']])
 for(const text of ['Off','Old','Hidden','Group'])assert.deepEqual(await run('select','select',text,'probe'),[0])
 assert.deepEqual(await run('select','select','Repeat','probe'),[-2])
 assert.deepEqual(await run('','button','','locate'),[-2])
 assert.deepEqual(await run('','input[name=keyword]','','options'),[-1])
 assert.equal((await run('',id[2],'','locate'))[1].length,4)
 assert.deepEqual(await run('check','#remember','','probe'),[1])
 assert.deepEqual(await run('fill','input[name=keyword]','','probe'),[1])
 assert.deepEqual(await run('click','#below','','probe'),[1])
 assert.deepEqual(await page.evaluate(()=>[window.scrollY,document.activeElement.tagName,document.querySelector('input').value,effects]),
   [0,'BODY','sensitive-example',{clicks:0,changes:0,input:0}])
 await page.evaluate(()=>document.querySelector('button').replaceWith(document.querySelector('button').cloneNode(true)))
 assert.deepEqual(await run('click',id[2]),[1])
 await page.evaluate(()=>document.body.prepend(document.querySelector('button').cloneNode(true)))
 assert.deepEqual(await run('click',id[2]),[-2])
 assert.deepEqual(await run('click','#oops > > b'),[-1])
 await page.evaluate(()=>document.getElementById('remember').indeterminate=true)
 assert.deepEqual(await run('check','#remember'),[-1])
 await page.evaluate(()=>document.getElementById('remember').indeterminate=false)
 for(let n=0;n<3;n++)assert.deepEqual(await run('check','#remember'),[1])
 assert.deepEqual(await run('checked','#remember'),[1,1])
 for(let n=0;n<3;n++)assert.deepEqual(await run('select','select','Cases'),[1])
 assert.deepEqual(await page.evaluate(()=>effects),{clicks:2,changes:2,input:2})
 assert.deepEqual(await choices(),[1,['All','Cases','Февраль']])
 await page.evaluate(()=>{for(let i=0;i<60;i++)document.querySelector('select').append(new Option('Test '+i))})
 assert.equal((await choices())[1].length,24)
 const [found,bounds]=await run('','#below','','locate')
 assert.equal(found,1)
 assert(bounds.every(x=>x>=0&&x<=1)&&bounds[1]<bounds[3])
 assert.ok(await page.evaluate(()=>scrollY>0&&document.activeElement.tagName==='BODY'))
 assert.deepEqual(await page.evaluate(()=>effects),{clicks:2,changes:2,input:2})
 await page.evaluate(()=>window.scrollTo(0,0))
 assert.deepEqual(await run('','','','wheel',[.3,.3,180]),[1])
 assert.ok(await page.evaluate(()=>scrollY>0))
 assert.deepEqual(issues,[])
 console.log('Private site',width,scale,'selectors, no-effect probes, dynamic DOM, idempotent writes and sensitive targets passed')
 await page.close()
}
;(async()=>{
 const b=await chromium.launch({channel:'msedge',headless:true})
 try{for(const [w,s] of [[420,1],[748,1.5],[1120,2]])await test(b,w,s)}finally{await b.close()}
})().catch(err=>{console.error(err);process.exitCode=1})
