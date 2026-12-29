// Sanitized display fixture. It records UI intents only, with no control bridge.
const {pathToFileURL}=require('node:url')
const path=require('node:path')
async function load(browser,{width=1180,height=820,lang=0,theme='system',page=0,colorScheme='light',motion='reduce',version='Preview',prefs={},root='src',deferBoard=false}={}){
 const p=await browser.newPage({viewport:{width,height},offline:true,colorScheme,reducedMotion:motion})
 const errors=[]
 p.on('pageerror',e=>{errors.push(e.message);console.error(String(e.stack).slice(0,480))})
 p.setDefaultTimeout(5400)
 await p.addInitScript(()=>{
   window.sent=[]
   window.chrome??={}
   window.chrome.webview={postMessage:o=>sent.push(o),addEventListener:(k,cb)=>window.emit=data=>cb({data})}
 })
 await p.goto(pathToFileURL(path.resolve(root,'dashboard.html')).href)
 if(deferBoard)await p.evaluate(()=>{window.airStudioPack=true})
 for(const file of deferBoard?['inbox.js','lookup.js']:['studio.js','inbox.js','lookup.js'])await p.addScriptTag({path:path.resolve(root,file)})
 await p.evaluate(showFixture,{lang,theme,page,prefs,version})
 const click=a=>p.locator('[data-a="'+a+'"]').first().click()
 const emit=data=>p.evaluate(j=>emit(j),data)
 return {p,errors,click,emit}
}
function open(){
 // Building the offline examples on the packaging runner needs no browser.
 const {chromium}=require('playwright-core')
 return chromium.launch({channel:process.env.PULSE_BROWSER||'msedge'})
}
function showFixture({lang,theme,page,prefs,version}){
   window.cfg={machines:[{name:'Ubuntu-24.04',managed:true,running:true,start:true,keep:true,state:'Running',plan:[{id:'user/web.service'}]},
     {name:'Debian',managed:true,running:false,plan:[]},{name:'docker-desktop',managed:false,running:false,plan:[]}],
      known:true,tempDrive:'C:',logical:12,lang,pulse:true,widget:true,login:'Off',history:[],rules:[],held:[],selected:'Ubuntu-24.04',flow:{steps:[],runs:[]}}
   emit({init:{home:0,theme,...prefs},page,config:cfg,version})
   const apps=['Firefox','Visual Studio Code','Telegram Desktop','Windows Explorer','Windows Terminal','Airkeep','System','Editor','Photos','Clock','Music','Task Manager','Calculator','Notes','Mail','Settings','Camera','Desktop','Paint','Word']
   window.metrics={total:16,memory:9.8,cpu:28,disk:2,gpu:24,up:0.51,down:2.08,logical:12,rows:[{id:'p5-0',vm:true,pid:5,mem:2638,exe:'vmmemWSL',cpu:5},
     ...apps.map((name,i)=>({name,exe:(['firefox','code','telegram','explorer','wt'][i]||name.split(' ')[0])+'.exe',id:'p'+(100+i)+'-0',pid:100+i,cpu:+(4.5/(i+1)).toFixed(2),mem:1962/(i+1),disk:.1}))]}
   for(let j=0;j<61;j++){
     const noise=k=>Math.abs(Math.sin(j*13.4+k)*Math.cos(j*.18+k))
     emit({metrics:{...metrics,cpu:18+noise(0)*28,memory:9.3+Math.sin(j*.21)*.45+noise(1)*.5,
       disk:1.55+4*noise(2)**4,down:2.1+noise(3)**3*1.6,gpu:14+noise(4)*22}})
   }
   emit({equipment:{cpu:[{name:'Intel Core i5-12400',cores:6,threads:12,mhz:2500}],ram:{gib:16,type:'DDR4',modules:2,speed:3200,slots:2},
     disks:[{name:'Samsung 980 Pro',gib:953,bus:'NVMe',media:'SSD',letters:'C:'}],
     gpu:[{name:'GeForce RTX 3060',gib:12}],network:[{type:'Wi-Fi',name:'Intel Wi-Fi 6',mbps:780}]}})
   emit({linux:[{machine:'Ubuntu-24.04',kernel:['6.6'],uptime:12512,units:[{id:'user/web.service',state:'active'}],procs:[{pid:44,exe:'node',token:'A',cpu:4,mem:615},{pid:83,exe:'server',token:'B',mem:20,cpu:0}]}]})

}
module.exports={open,load,showFixture}
if(require.main===module)(async()=>{
 const b=await open()
 try{
  for(const theme of (process.argv[2]||'light,dark').split(',')){
   const {p,errors,click,emit}=await load(b,{theme,lang:+process.env.AK_LANG||0,width:+process.env.AK_WIDTH||1180,height:+process.env.AK_HEIGHT||820})
   for(const key of (process.argv[3]||'0,1,4').split(',')){
     await click('page:'+key)
     if(key==='1')await p.evaluate(()=>emit({metrics}))
     if(key==='3')await emit({studio:{},windows:[]})
     await p.waitForTimeout(170)
     await p.screenshot({path:'build/airkeep/'+(process.argv[4]||'view')+'-'+theme+'-'+key+'.png'})
   }
   if(errors.length)throw Error(errors.join('; '))
   await p.close()
  }
 }finally{await b.close()}
})().catch(e=>{console.error(e);process.exitCode=1})
