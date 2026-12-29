// Optional in-depth check for tests/air-pages.js. Measure text on its rendered
// background, including gradients, tinted surfaces and shadow-DOM components.
// Only synthetic screenshots in the isolated browser ever reach this probe.
const assert=require('node:assert/strict')
async function measure(page) {
 const boxes=await page.evaluate(()=>{
   const c=document.createElement('canvas'),out=[],seen=new Map()
   c.width=c.height=1
   const ctx=c.getContext('2d',{willReadFrequently:true})
   const rgba=value=>{
     if(!seen.has(value)){
       ctx.clearRect(0,0,1,1)
       ctx.fillStyle=value
       ctx.fillRect(0,0,1,1)
       seen.set(value,[...ctx.getImageData(0,0,1,1).data])
     }
     return seen.get(value)
   }
   const roots=[document]
   for(const root of roots){
     for(const el of root.querySelectorAll('*')){
       if(el.shadowRoot)roots.push(el.shadowRoot)
       if(!el.getClientRects().length||el.closest('script,style,svg,noscript,[disabled],[aria-disabled=true],option'))continue
       const nodes=[...el.childNodes].filter(t=>t.nodeType===3&&t.textContent.trim())
       if(!nodes.length)continue
       const style=getComputedStyle(el)
       if(style.visibility!=='visible')continue
       let alpha=1
       for(let at=el;at;at=at.parentElement||at.getRootNode()?.host)alpha*=Number(getComputedStyle(at).opacity)
       if(!alpha)continue
       const [r,g,b,a]=rgba(style.webkitTextFillColor||style.color)
       if(!a)continue
       for(const text of nodes){
         const range=document.createRange()
         range.selectNodeContents(text)
         for(const rect of range.getClientRects()){
           // Test the left, centre and right of each line separately. Discard
           // positions occupied by another element or clipped by an ancestor.
           if(rect.width<2||rect.height<3)continue
           const points=[]
           for(const fraction of [.17,.5,.83]){
             const x=Math.floor(rect.left+rect.width*fraction),y=Math.floor(rect.top+rect.height*.5)
             if(x<0||y<0||x>=innerWidth||y>=innerHeight)continue
             const hit=root.elementFromPoint(x,y)
             if(hit===el||el.contains(hit))points.push([x,y])
           }
           if(!points.length)continue
           out.push({where:[el.parentElement?.className,el.localName+'.'+el.className].join(' > ').trim(),
             text:text.textContent.trim().slice(0,42),fg:[r,g,b],alpha:alpha*a/255,points})
         }
       }
     }
   }
   for(const root of roots){
     const hide=document.createElement('style')
     hide.dataset.testInk=''
     hide.textContent='*{-webkit-text-fill-color:transparent !important;text-decoration-color:transparent !important;text-shadow:none !important;caret-color:transparent !important}'
     ;(root.head||root).append(hide)
   }
   return out
 })
 let data
 try{data=(await page.screenshot({animations:'disabled',scale:'css'})).toString('base64')}
 finally{
    await page.evaluate(()=>{
      const roots=[document]
      for(const root of roots){
        for(const el of root.querySelectorAll('*'))if(el.shadowRoot)roots.push(el.shadowRoot)
        for(const el of root.querySelectorAll('style[data-test-ink]'))el.remove()
      }
    })
 }
 const results=await page.evaluate(async({data,boxes})=>{
   const image=new Image()
   image.src='data:image/png;base64,'+data
   await image.decode()
   const c=document.createElement('canvas')
   c.width=image.naturalWidth;c.height=image.naturalHeight
   const ctx=c.getContext('2d',{willReadFrequently:true})
   ctx.drawImage(image,0,0)
   const light=rgb=>rgb.map(k=>k/255).map(v=>v<=.04045?v/12.92:Math.pow((v+.055)/1.055,2.4))
       .reduce((sum,f,i)=>sum+f*[.2126,.7152,.0722][i],.05)
   for(const box of boxes){
     const readings=box.points.map(([x,y])=>{
        const bg=[...ctx.getImageData(x,y,1,1).data].slice(0,3)
        const rendered=box.fg.map((f,i)=>f*box.alpha+bg[i]*(1-box.alpha))
        const v=light(bg)/light(rendered)
        return {ratio:Math.max(v,1/v),bg,x,y}
     })
     // A single border, chart stroke or cursor can cross one of the probes.
     readings.sort((a,b)=>a.ratio-b.ratio)
     Object.assign(box,readings[Math.floor((readings.length-1)/2)])
     delete box.points
   }
   return boxes.sort((a,b)=>a.ratio-b.ratio)
 },{data,boxes})
 assert.ok(results.length>=8,'No visible text was sampled')
 return {count:results.length,min:results[0].ratio,bad:results.filter(x=>x.ratio<4.5)}
}
module.exports={measure}
