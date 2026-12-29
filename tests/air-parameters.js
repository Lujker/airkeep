// Runtime form with a synthetic, in-memory bridge. The only submitted payload
// is a local manual start. The user-provided strings never enter a saved rule.
const {load,open}=require('./air-fixture')
const assert=require('node:assert/strict')
const fields=lang=>[
 {label:lang?'Начало периода':'Period start',spec:{key:'from',type:'date',required:true}},
 {label:lang?'Конец периода':'Period end',spec:{key:'to',type:'date',after:'from',required:true}},
 {label:lang?'Источник':'Source',spec:{key:'src',type:'choice',choices:2,required:true},options:lang?['Продажи','Поставки']:['Sales','Deliveries']},
 {label:lang?'Строк в отчёте':'Row limit',spec:{key:'rows',type:'integer',min:5,max:200,required:false}},
 {label:lang?'Регион':'Region',spec:{key:'region',type:'text',required:true}}
].map((e,i)=>({...e,target:lang?'Отчёты':'Reporting',ref:'item'+i}))
async function test(browser,theme,lang,width){
 const {p,emit,errors}=await load(browser,{theme,lang,width,height:858,page:3})
 await emit({studio:{},windows:[]})
 const request={inputStamp:'local-review',index:0,rule:{name:lang?'Отчёт за период':'Report by period',t:7,on:true,graph:[{kind:'browser',parameters:fields(lang).map(t=>t.spec)}]}}
 const start=()=>emit({runInputs:{fields:fields(lang),request}})
 const runs=()=>p.evaluate(()=>sent.filter(x=>x.cmd==='runManual'))
 const form=p.locator('#runInputs'),field=i=>form.locator('#runField'+i),go=()=>form.locator('button[type=submit]').click()
 const shot=async label=>{
   await p.waitForTimeout(100)
   const clips=await p.evaluate(()=>Array.from(document.querySelectorAll('.dialog,.runGrid,.runField,.runFooter')).filter(e=>e.scrollWidth-e.clientWidth>3).map(e=>[e.className,e.scrollWidth,e.clientWidth]))
   assert.deepEqual(clips,[],label+' @ '+width)
   await p.screenshot({path:'build/airkeep/inputs-'+label+'-'+(lang?'ru':'en')+'-'+theme+'-'+width+'.png'})
 }
 await start()
 assert.equal(await form.locator('[data-run-field]').count(),5)
 assert.equal(await field(4).getAttribute('autocomplete'),'off')
 await go()
 assert.equal(await form.locator('[aria-invalid=true]').count(),4)
 assert.deepEqual(await runs(),[])
 await field(0).fill('2026-03-27')
 await field(1).fill('2026-02-01')
 await field(2).selectOption('0')
 await field(3).fill('201')
 await field(4).fill('  ')
 await go()
 assert.equal(await form.locator('[aria-invalid=true]').count(),3)
 await shot('errors')
 assert.deepEqual(await runs(),[])
 await field(4).fill('INPUT_ONLY_8f969')
 await form.locator('[data-a=close]').click()
 assert.equal(await form.count(),0)
 assert.deepEqual(await runs(),[])
 assert.ok(!JSON.stringify(await p.evaluate(()=>sent)).includes('INPUT_ONLY_8f969'))
 await start()
 assert.equal(await field(4).inputValue(),'')
 await form.locator('[data-period="4"]').click()
 const startDate=await field(0).inputValue(),endDate=await field(1).inputValue()
 assert.ok(startDate.endsWith('-01')&&endDate.slice(0,7)===startDate.slice(0,7)&&+endDate.slice(-2)>=28)
 await form.locator('[data-period="1"]').click()
 assert.equal(Date.parse(await field(1).inputValue())-Date.parse(await field(0).inputValue()),6*86400000)
 await field(2).selectOption('1');await field(3).fill('7');await field(4).fill(lang?'Север':'North')
 await field(4).blur()
 await shot('form')
 await field(4).fill('INPUT_ONLY_8f969')
 await go()
 assert.equal(await form.count(),0)
 const first=(await runs())[0]
 assert.deepEqual(first.rule,request.rule);assert.equal(first.inputStamp,request.inputStamp)
 assert.equal(first.inputValues.src,1);assert.equal(first.inputValues.rows,7)
 assert.equal(first.inputValues.region,'INPUT_ONLY_8f969')
 await start()
 assert.equal(await field(0).inputValue(),'')
 await field(0).fill('2024-02-29');await field(1).fill('2024-02-29')
 await field(2).selectOption('0')
 await field(4).fill('New region')
 await go()
 const second=(await runs())[1]
 assert.deepEqual(second.rule,request.rule)
 assert.deepEqual(second.inputValues,{from:'2024-02-29',to:'2024-02-29',src:0,rows:null,region:'New region'})
 await start();await field(4).fill('INPUT_ONLY_8f969');await p.keyboard.press('Escape')
 assert.equal(await form.count(),0)
 assert.equal((await runs()).length,2)
 const other=await p.evaluate(()=>JSON.stringify([sent.filter(x=>x.cmd!=='runManual'),document.body.innerText,JSON.stringify(window.cfg)]))
 assert.ok(!other.includes('INPUT_ONLY_8f969'))
 await p.evaluate(()=>{
    const old=window.setTimeout
    window.setTimeout=(fn,ms,...a)=>{
       if(ms===300000){window.expireExample=fn;window.setTimeout=old;return}
       return old(fn,ms,...a)
    }
 })
 await start()
 await p.evaluate(()=>window.expireExample())
 assert.equal(await form.count(),0)
 assert.equal((await runs()).length,2)
 assert.deepEqual(errors,[])
 await p.close()
 console.log('PASS local-only parameter form, two answers, validation, cancellation and reset',theme,lang,width)
}
;(async()=>{
 const b=await open()
 try{for(const cfg of [['light',1,1180],['dark',0,1080],['dark',1,395],['light',0,330]])await test(b,...cfg)}
 finally{await b.close()}
})().catch(e=>{console.error(e);process.exitCode=1})
