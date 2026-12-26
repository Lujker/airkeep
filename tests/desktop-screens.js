// A viewport in CSS pixels is the desktop divided by its display scale.
// Keep physical sizes, zoom and primary/secondary coordinate-space tests separate.
const {run}=require('./desktop-lab')
const {chromium}=require('playwright-core')
const fs=require('node:fs'),path=require('node:path')
const folder=path.join(__dirname,'..','build/desktop-lab')
const selected=process.argv.slice(2)
const variants=[]
for(const [x,y] of [[1024,640],[1366,768],[1920,1080],[2560,1600]]){
 for(const dpi of [1,1.25,1.5,2]){
  const i=variants.length,width=Math.floor(x/dpi),height=Math.floor(y/dpi)
  variants.push({x,y,dpi,width,height,lang:i%2?'ru':'en',profile:i%3,light:!!((i+2)%4<2),topBar:i%4===2,forced:i%5===1,opaque:i%3===2,max:i%4===1})
 }
}
;(async()=>{
 const b=await chromium.launch({channel:process.env.PULSE_BROWSER||'msedge'})
 const rows=[]
 try{
  for(const [index,cfg] of variants.entries()){
   if(selected.length&&!selected.includes(String(index)))continue
   const row={...cfg,browser:b.version(),platform:'offline Edge simulation',routes:4}
   try{await run(b,{...cfg,matrix:true});row.passed=true}
   catch(e){row.passed=false;row.first=String(e.message).split('Call log:')[0].slice(0,320)
     console.error('Matrix case',index,row.first);process.exitCode=1}
   rows.push(row)
  }
 }finally{await b.close()}
 const dest=path.join(folder,selected.length?'Partial-screens.json':'Screens.json')
 fs.writeFileSync(dest,JSON.stringify(rows,null,2))
})().catch(err=>{console.error(err);process.exitCode=1})
