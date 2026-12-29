// Inspect what Edge exposes to assistive technology, including shadow controls.
// This tool runs on the isolated test pages. It never dumps field values.
const {load,open}=require('./air-fixture')
const assert=require('node:assert/strict')
const roles=new Set('button checkbox combobox link listbox menuitem menuitemcheckbox menuitemradio radio searchbox slider spinbutton switch tab textbox treeitem dialog'.split(' '))
async function access(page){
 const client=await page.context().newCDPSession(page)
 const missing=[],language=await page.evaluate(()=>document.documentElement.lang)
 let count=0
 try{
  const {nodes}=await client.send('Accessibility.getFullAXTree')
  for(const node of nodes){
    if(node.ignored||!roles.has(node.role.value))continue
    ++count
    if(node.name?.value?.trim())continue
    let hint=''
    if(node.backendDOMNodeId){
       const {node:dom}=await client.send('DOM.describeNode',{backendNodeId:node.backendDOMNodeId})
       const attrs=dom.attributes||[]
       for(let i=0;i<attrs.length;i+=2){
         if(['id','class','data-a','data-field','data-do','data-link'].includes(attrs[i]))hint+=' '+attrs[i]+'='+attrs[i+1]
       }
    }
    missing.push(node.role.value+hint)
  }
 }finally{await client.detach()}
 return {count,language,missing}
}
module.exports={access}
if(require.main===module)(async()=>{
 const b=await open()
 let count=0,bad=[]
 try{
   for(const lang of [0,1]){
     const {p,click,emit,errors}=await load(b,{lang,page:0,theme:lang?'light':'dark'})
     async function check(stage){
       const a=await access(p)
       count+=a.count
       assert.equal(a.language,lang?'ru':'en')
       if(a.missing.length)bad.push([lang,stage,a.missing.slice(0,6)])
     }
     await check('overview')
     const named=await p.evaluate(()=>({...window.cfg,machines:[
       {...cfg.machines[0],name:'Settings'},
       {...cfg.machines[1],name:'Startup'}
     ],selected:'Settings'}))
     await emit({config:named})
     const name=p.locator('.drow [data-a="distro:0"]')
     assert.ok((await name.textContent()).includes('Settings'))
     await name.click()
     assert.equal(await p.locator('.labTop h3').innerText(),'Settings')
     const old='D:\\Lab\\Data · Settings · Startup.tar'
     await emit({prompt:'Review',serial:1,diskReview:{op:'export',machine:'Settings',backup:old}})
     assert.equal(await p.locator('[data-disk-review] .installSource b').innerText(),'Settings')
     assert.ok((await p.locator('[data-disk-review]').innerText()).includes(old))
     await p.keyboard.press('Escape')
     await p.evaluate(()=>emit({config:cfg}))
     await check('overview by name')
     await click('page:4')
     for(let i=0;i<9;i++){
       await click('category:'+i)
       await check('settings '+i)
     }
     await click('cx:new:telegram')
     await check('connection')
     await click('cx:cancel')
     await click('page:2')
     for(const i of [0,1,2,3,4,5,6,8,7,10]){
       await click('sub:'+i)
       await check('wsl '+i)
     }
     await click('page:9')
     for(const i of [0,3,4,5,1]){
        await click('insight:'+i)
        await check('diagnostic '+i)
     }
     await click('page:5')
     await emit({windows:[{id:'Sample',name:'Search',state:4,pid:42,mode:2,stop:true}]})
     const service=p.locator('[data-svcindex="0"] .namecell')
     assert.equal(await service.innerText(),'Search')
     await check('services')
     await service.click({button:'right'})
     assert.equal(await p.locator('.menuTitle b').first().innerText(),'Search')
     await p.keyboard.press('Escape')
     await click('page:6')
     await emit({sources:{apps:[],external:[{name:'Settings',source:'HKCU · Run',on:true,editable:true,canToggle:true,target:'D:\\Sample.exe'}],tasks:[]}})
     assert.ok((await p.locator('.treeleaf .labelStack>.cut').allTextContents()).includes('Settings'))
     await check('startup')
     await click('page:7')
     await check('about')
     await emit({prompt:'Review',serial:9,diskReview:{op:'export',machine:'Debian',backup:'example.tar'}})
     await check('dialog')
     await p.keyboard.press('Escape')
     assert.deepEqual(errors,[])
     await p.close()
   }
 }finally{await b.close()}
 console.log('Accessible control checks',count,'unnamed by page',JSON.stringify(bad))
 assert.deepEqual(bad,[])
})().catch(e=>{console.error(e);process.exitCode=1})
