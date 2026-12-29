// Coordinates are signed physical pixels. Input work areas are snapshots from
// outside Airkeep. Our own simulated overlay is never a system reservation.
const DisplayPlan=(()=>{
 const ok=r=>r&&[r.x,r.y,r.w,r.h].every(Number.isSafeInteger)&&r.w>0&&r.h>0
 const clamp=(n,lo,hi)=>Math.min(hi,Math.max(lo,n))
 const area=r=>r?r.w*r.h:0
 function overlap(a,b){
  if(!ok(a)||!ok(b))return null
  const x=Math.max(a.x,b.x),y=Math.max(a.y,b.y)
  const w=Math.min(a.x+a.w,b.x+b.w)-x,h=Math.min(a.y+a.h,b.y+b.h)-y
  return w>0&&h>0?{x,y,w,h}:null
 }
 function fit(r,bounds,pad=0){
  if(!ok(bounds)||!ok(r))return null
  const p=clamp(Math.round(pad),0,Math.floor((Math.min(bounds.w,bounds.h)-1)/2))
  const w=Math.min(bounds.w-2*p,r.w),h=Math.min(bounds.h-2*p,r.h)
  return {x:clamp(r.x,bounds.x+p,bounds.x+bounds.w-p-w),
    y:clamp(r.y,bounds.y+p,bounds.y+bounds.h-p-h),w,h}
 }
 function choose(screens,anchor,id){
  const found=screens.find(t=>t.id===id)
  if(found)return found
  let best=screens.find(t=>t.primary)||screens[0],most=area(overlap(best?.bounds,anchor))
  for(const s of screens){
   const value=area(overlap(s.bounds,anchor))
   if(value>most){most=value;best=s}
  }
  return best
 }
 function screens(list){
  const ids=new Set(),dupes=new Set(),out=[]
  for(const s of list){
   if(!s||!s.id||!ok(s.bounds)||ids.has(s.id))continue
   const b=s.bounds
   const id=[b.x,b.y,b.w,b.h].join('/')
   if(dupes.has(id))continue
   const work=s.work?overlap(b,s.work):b
   if(!work)continue
   ids.add(s.id);dupes.add(id)
   out.push({id:s.id,primary:!!s.primary,dpi:clamp(Math.round(s.dpi||96),72,480),bounds:{...b},work:{...work}})
  }
  return out
 }
 function arrange(devices,options={}){
  const out=[],list=screens(devices)
  const primary=choose(list,null,options.primary)
  const off=options.disabled||options.locked||options.asleep||options.explorer===false
  for(const s of list){
   const {x,y,w,h}=s.work
   const unit=n=>Math.ceil(n*s.dpi/96)
   const top=options.edges?.[s.id]==='top',height=unit(options.large?58:52)
   const show=!off&&(options.all||primary===s)&&s.id!==options.fullscreen
   const range={x,y:top?y:y+h-height,w,h:height}
   const occluded=options.exclusions?.some(r=>!!overlap(r,range))
   const reason=!show?'hidden':w<unit(480)||h<unit(320)?'small':occluded?'busy':''
   const bar=reason?null:range
   // Only Airkeep's simulated window is inset from its own overlay.
   const space=bar?{x,y:top?y+height:y,w,h:h-height}:{...s.work}
   out.push({...s,bar,space,reason,reserved:0,compact:w<unit(780)})
  }
  return out
 }
 // A removed display or DPI transition must not erase a partially typed field.
 function move(screens,box,previousDpi=96,preferred=''){
  const dest=choose(screens,box,preferred)
  if(!dest||!ok(box))return null
  const scale=dest.dpi/clamp(previousDpi,72,480)
  const target={...box,w:Math.max(1,Math.round(box.w*scale)),h:Math.max(1,Math.round(box.h*scale))}
  return {screen:dest.id,dpi:dest.dpi,box:fit(target,dest.space||dest.work)}
 }
 return Object.freeze({fit,overlap,screens,choose,arrange,move})
})()
if(typeof module!=='undefined'&&module.exports)module.exports=DisplayPlan
