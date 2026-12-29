#pragma once
// Private page adapter. The page has neither an Airkeep message port nor
// native objects. Only fixed code runs here. Arguments are serialized JSON.
// Probing never scrolls, focuses, fills, dispatches events or clicks a control.
namespace pulse::interactive {
inline constexpr wchar_t siteProgram[]=LR"site((([op,q,text,mode,point])=>{
 try {
  const block='[hidden],[inert],[aria-hidden=true],[contenteditable],iframe,object,embed'
  const sensitive='input[type=password],input[autocomplete*="password" i],[autocomplete~="one-time-code" i],[autocomplete*="cc-" i]'
  const risk=s=>/pass(?:word|code|wd)?|secret|token|(?:api|access|private|secret).?key|(?:^|[^a-z])key(?:[^a-z]|$)|otp|cc-|one.time|credit|debit|card.?num|cvc|cvv|auth.?code|(?:^|[^a-z])pin(?:[^a-z]|$)|парол|пин.?код|секрет|однораз/i.test(s)
  const safe=e=>{
    if(!e||e.closest(block)||!e.getClientRects().length)return false
    const bounds=e.getBoundingClientRect()
    if(!bounds.width||!bounds.height||getComputedStyle(e).visibility!=='visible')return false
    for(let p=e;p;p=p.parentElement)if(getComputedStyle(p).opacity==='0')return false
    return true
  }
  const secret=e=>e.matches(sensitive) || !!e.closest('[contenteditable],iframe,object,embed') ||
    !!e.querySelector(sensitive) ||
    (e.matches('input,textarea,select') && (risk([e.name,e.id,e.autocomplete,e.placeholder,e.getAttribute('aria-label')].join(' '))||
        [...(e.labels||[])].some(label=>risk(label.innerText.slice(0,160)))))
  const number=el=>{
    if(el.matches('input,textarea,select')||el.closest('[contenteditable],iframe,object,embed')||
      el.querySelector('input,textarea,select,[contenteditable],iframe,object,embed,table'))return null
    const v=el.innerText.trim()
    return /^-?\d{1,10}$/.test(v)&&Math.abs(Number(v))<=1000000000?Number(v):null
  }
  const writable=e=>e instanceof HTMLInputElement && ['text','number','search','date'].includes(e.type)&&!e.readOnly
  const push='button,a[href],input[type=button],input[type=submit],[role=button]'
  const canNavigate=e=>{
    const a=e.closest('a[href]')
    return !a || (!a.hasAttribute('download')&&new URL(a.href,location.href).origin===location.origin)
  }
  // A visit is a plain link in a navigation landmark. The native host
  // navigates directly. No click handler or page-supplied script runs on the link.
  const captionFor=el=>{
    let s=(el.getAttribute('aria-label')||'').trim()
    if(!s&&el.matches('button,a')&&!el.querySelector('input,textarea,select,iframe,[contenteditable]'))
      s=el.innerText.trim().replace(/\s+/g,' ')
    if(!s&&el.labels?.length===1&&!el.labels[0].children.length)s=el.labels[0].innerText.trim()
    return /^[\p{L}][\p{L} ._-]{0,38}$/u.test(s)&&!risk(s)?s:''
  }
  // A control may sit farther down a scrollable page. Ignore clipped,
  // off-canvas and visually hidden nodes without scrolling the owner's view.
  const accessibleRect=el=>{
    const rect=el.getBoundingClientRect()
    let l=Math.max(0,rect.left),r=Math.min(innerWidth,rect.right)
    let t=rect.top,b=rect.bottom,clipped=false
    if(rect.width<2||rect.height<2||r-l<1||getComputedStyle(el).pointerEvents==='none')return 0
    for(let p=el;p&&p!==document.documentElement;p=p.parentElement){
      const style=getComputedStyle(p)
      if(style.position==='fixed'&&(t>=innerHeight||b<=0))return 0
      if(style.clipPath!=='none'||style.clip!=='auto')return 0
      if(p===el||p===document.body)continue
      const axis=style.overflowY
      if((axis==='hidden'||axis==='clip'||style.overflowX==='hidden'||style.overflowX==='clip')){
        const box=p.getBoundingClientRect()
        if(axis==='hidden'||axis==='clip'){t=Math.max(t,box.top);b=Math.min(b,box.bottom)}
        if(style.overflowX==='hidden'||style.overflowX==='clip'){l=Math.max(l,box.left);r=Math.min(r,box.right)}
        if(r-l<1||b-t<1)return 0
      }
      if(axis==='auto'||axis==='scroll'){
        const box=p.getBoundingClientRect()
        if(t>=box.bottom||b<=box.top){
          if(t-box.top+p.scrollTop>=p.scrollHeight||b-box.top+p.scrollTop<=0)return 0
          clipped=true
        }
      }
    }
    const root=document.scrollingElement
    if(!clipped&&(t>=innerHeight||b<=0)){
      if(!root||t+scrollY>=root.scrollHeight||b+scrollY<=0||
         ['hidden','clip'].includes(getComputedStyle(root).overflowY))return 0
      clipped=true
    }
    if(clipped)return 2
    const hit=document.elementFromPoint((l+r)/2,(Math.max(t,0)+Math.min(b,innerHeight))/2)
    return hit&&el.contains(hit)?1:0
  }
  const route=el=>{
    if(!el.matches('a[href]')||!el.closest('nav,[role=navigation],header,aside')||
       el.closest('form,[onclick],[onmousedown],[role=button],[aria-disabled=true],[download],[ping],button')||
       el.matches('[target]:not([target="_self"]),[rel~="external"],[aria-current]:not([aria-current=false])')||
       !safe(el)||secret(el)||!captionFor(el)||!accessibleRect(el))return ''
    const dest=new URL(el.href,document.baseURI)
    if(dest.origin!==location.origin||dest.protocol!==location.protocol||dest.username||dest.password||
       dest.href!==dest.origin+dest.pathname||dest.pathname===location.pathname||
       !/^\/[a-z0-9_/-]{0,179}$/i.test(dest.pathname)||/\/\/|\d{4}/.test(dest.pathname)||
       /delete|remove|destroy|reset|purge|log-?out|sign-?out|token|verify|auth|password|download|upload|export|confirm|payment|purchase|checkout|approve|connect|request|subscribe|send|submit|disable|enable|revoke|cancel|install|execute|update|erase|signoff|unsubscribe|deactivate|disconnect|paynow|outbound|redirect/i.test(dest.pathname.replace(/[-_/]/g,''))||
       /(?:\b(?:delete|remove|purge|reset|log\s*out|sign\s*(?:out|off)|confirm|download|upload|export|payment|purchase|checkout|approve|subscribe|send|submit|cancel|install|execute|update|erase)\b|выход|выйти|завершить сеанс|удал|скача|загрузить|отправ|подтверд|оплат|купить|отключ|установ)/i.test(captionFor(el)))return ''
    return dest.pathname
  }
  const check=e=>e instanceof HTMLInputElement && e.type==='checkbox'
  const list=e=>e instanceof HTMLSelectElement && !e.multiple
  const selectable=o=>{
    if(o.matches(':disabled')||o.closest(block+',optgroup[disabled],[aria-disabled=true]'))return false
    for(let n=o;n&&n.localName!=='select';n=n.parentElement){
      const style=getComputedStyle(n)
      if(style.display==='none'||style.visibility!=='visible'||style.opacity==='0')return false
    }
    return true
  }
  const columnOp=['sum','minimum','maximum'].includes(op)
  // The host gives the pointer position as a fraction of the WebView's
  // physical bounds. This also handles per-monitor scaling and browser zoom.
  if(mode==='point'||mode==='wheel'||mode==='survey'||mode==='journey'||mode==='inventory'){
    const describe=el=>{
    if(!safe(el)||secret(el)||!canNavigate(el)||risk([el.id,el.getAttribute('name')].join(' '))||el.matches('html,body,textarea,option')||
       el.closest('[aria-disabled=true]')||el.matches(':disabled'))return [-1]
    const kind=check(el)?'check':list(el)?'select':writable(el)?'input':
      el.matches('input[type=file]')?'file':el.matches(push)?'button':
      el.matches('table')?'table':el.matches('tbody>tr>td')?'cell':number(el)!==null?'number':'element'
    if(el.matches('input,select')&&kind==='element')return [-1]
    const locator=node=>{
      const match=s=>{const found=document.querySelectorAll(s);return found.length===1&&found[0]===node}
      const path=[]
      let fallback
      for(let p=node;p&&p!==document.body&&path.length<=5;p=p.parentElement){
        const tag=p.localName
        if(!/^[a-z][a-z0-9-]{0,40}$/.test(tag))return
        for(const key of ['data-testid','data-test','data-qa','id','name','aria-label']){
          const v=p.getAttribute(key)
          // No text nodes, field values, URLs, classes or generated code.
          if(!v||v.length>54||!/^[\p{L}_][\p{L}0-9 _.-]*$/u.test(v)||risk(v)||/\d{6}|[a-f0-9]{12}/i.test(v))continue
          const anchor=tag+'['+key+'="'+v+'"]'
          const candidate=[anchor,...path].join(' > ')
          if(candidate.length<=155&&match(candidate))return [candidate,path.length?'path':'stable',path.length?'':v]
        }
        const same=[...p.parentElement.children].filter(v=>v.localName===tag)
        path.unshift(same.length===1?tag:tag+':nth-of-type('+(same.indexOf(p)+1)+')')
        const s=path.join(' > ')
        if(!fallback&&s.length<=155&&match(s))fallback=[s,s.includes(':nth-')?'path':'tag','']
      }
      return fallback
    }
    const loc=locator(el)
    if(!loc)return [-2]
    let column='',table=''
    if(kind==='cell'&&el.colSpan===1&&el.rowSpan===1){
      const t=el.closest('table')
      const tableLoc=t&&locator(t)
      if(tableLoc){
        table=tableLoc[0]
        column=table+' > tbody > tr > td:nth-child('+(el.cellIndex+1)+')'
      }
    }
    const r=el.getBoundingClientRect()
    return [1,kind,...loc,column,table,[r.left/innerWidth,r.top/innerHeight,r.right/innerWidth,r.bottom/innerHeight],captionFor(el)]
    }
    if(mode==='survey'||mode==='journey'||mode==='inventory'){
      const items=[],extra=[]
      // Visible top-level controls only. Never copy values, option labels,
      // table rows, URLs, file inputs or document text. Locators stay local.
      let examined=0
      for(const el of document.querySelectorAll(push+',input,select,table,output,[role=status],[role=meter]')){
        if(items.length===40||++examined>500)break
        if(el.matches('input[type=file]')||el.closest('form')?.querySelector(sensitive)||!safe(el))continue
        const rect=accessibleRect(el)
        if(!rect||rect===2&&(mode==='survey'||extra.length>=40))continue
        const target=rect===2?extra:items
        const item=describe(el)
        if(item[0]!==1||!['check','select','input','button','table','number'].includes(item[1]))continue
        // Only a short public accessibility caption, with no free-form page data.
        const caption=captionFor(el)
        if(el.localName==='a'){
          const path=route(el)
          if(path)target.push(['link',item[2],item[3],caption,path])
        }else target.push([item[1],item[2],item[3],caption])
      }
      const result=[1,items.concat(extra).slice(0,40),items.length+extra.length>=40||examined>500]
      if(mode==='inventory')result.push(items.length)
      return result
    }
    const [x,y,amount]=point
    const hit=document.elementFromPoint(x*innerWidth,y*innerHeight)
    if(!hit)return [0]
    if(mode==='wheel'){
      for(let node=hit;node;node=node.parentElement){
        if(/auto|scroll/.test(getComputedStyle(node).overflowY)&&node.scrollHeight>node.clientHeight){
          node.scrollTop+=amount
          return [1]
        }
      }
      window.scrollBy({top:amount,behavior:'instant'})
      return [1]
    }
    const label=hit.closest('label')
    return describe(label?.control||hit.closest(push+',input,select,textarea,td,output')||hit)
  }
  const probe=mode==='probe'
  if(op==='open')return [1]
  if(op==='assist')return [2]
  if(op==='snapshot')return document.querySelector('input,textarea,iframe,[contenteditable],object,embed')?[-1]:[probe?2:1]
  const found=document.querySelectorAll(q)
  if(mode==='absent')return found.length?[0]:[1]
  if(found.length>5000)return [-1]
  const matches=[...found].filter(safe)
  if(!matches.length)return [0]
  // These two modes are available only from the picker. They cannot be
  // requested by a saved action. A normal hover or probe returns no options.
  if(mode==='locate'||mode==='options'){
    if(matches.length!==1)return [-2]
    const el=matches[0]
    if(secret(el)||!canNavigate(el)||risk([el.id,el.getAttribute('name')].join(' '))||
       el.matches('html,body,textarea,option')||el.matches(':disabled')||el.closest('[aria-disabled=true]'))return [-1]
    if(mode==='options'){
      if(!list(el)||el.options.length>2000)return [-1]
      const counts=new Map()
      for(const o of el.options){
        const label=o.label.trim()
        if(!label||label.length>64||risk(label)||/[@<>:\u0000-\u001f\u007f\u202a-\u202e\u2066-\u2069]|\d{6}|[a-f0-9]{12}/i.test(label)||!selectable(o))continue
        counts.set(label,1+(counts.get(label)||0))
      }
      // Never send values, indices, default selection or current selection.
      return [1,[...counts].filter(([,n])=>n===1).slice(0,24).map(([label])=>label)]
    }
    let r=el.getBoundingClientRect()
    if(r.left<0||r.top<0||r.right>innerWidth||r.bottom>innerHeight){
      el.scrollIntoView({block:'center',inline:'nearest',behavior:'instant'})
      r=el.getBoundingClientRect()
    }
    const l=Math.max(0,r.left),t=Math.max(0,r.top),b=Math.min(innerHeight,r.bottom),right=Math.min(innerWidth,r.right)
    if(right<=l||b<=t||!safe(el))return [0]
    const top=document.elementFromPoint((l+right)/2,(t+b)/2)
    if(!top||!el.contains(top))return [-3]
    return [1,[l/innerWidth,t/innerHeight,right/innerWidth,b/innerHeight]]
  }
  if(columnOp){
    // Keep cells in the renderer. Only the aggregate leaves it during a run.
    const first=matches[0],table=first.closest('table')
    if(!table)return [-1]
    let result
    for(const cell of matches){
      if(!cell.matches('tbody > tr > td')||cell.closest('table')!==table||
          cell.cellIndex!==first.cellIndex||cell.colSpan!==1||cell.rowSpan!==1)return [-2]
      const v=number(cell)
      // Only a conditional read may wait for a busy cell or a numeric
      // placeholder. Invalid structure and private content stay blocked.
      if(point?.[2]&&cell.closest('[aria-busy=true]'))return [0]
      if(v===null)return point?.[2]&&!secret(cell)&&!cell.querySelector('input,textarea,select,iframe,object,embed,[contenteditable],table')?[0]:[-1]
      result=result===undefined?v:op==='sum'?result+v:op==='minimum'?Math.min(v,result):Math.max(v,result)
    }
    return Math.abs(result)<=1000000000?probe?[1]:[1,result]:[-1]
  }
  if(matches.length!==1)return [-2]
  const el=matches[0]
  if(el.matches(sensitive)||el.closest('[contenteditable],iframe,object,embed')||risk([el.id,el.getAttribute('name')].join(' ')))return [-1]
  if(op!=='navigate'&&point?.[0]&&captionFor(el)!==point[0])return [-1]
  if(op==='navigate'){
    if(!Array.isArray(point)||!point[0]||!point[1]||route(el)!==point[0]||captionFor(el)!==point[1])return [-1]
    return [1]
  }
  if(point?.[2]&&(el.matches(':disabled')||el.closest('[aria-disabled=true],[aria-busy=true]')))return [0]
  if(op==='wait')return el.matches('input,textarea,select')&&secret(el)?[-1]:[1]
  if(op==='file'){
    if(!el.matches('input[type=file]'))return [-1]
    if(probe)return [2]
    el.scrollIntoView({block:'center'});el.focus()
    return [1,el.files.length?1:0]
  }
  if(el.matches('input[type=file]'))return [-1]
  if(op==='rows'){
    if(!el.matches('table'))return [-1]
    const rows=el.querySelectorAll(':scope > tbody > tr')
    return rows.length<=5000?probe?[1]:[1,[...rows].filter(safe).length]:[-1]
  }
  if(op==='read'){
    const v=number(el)
    if(v===null&&point?.[2]&&!el.matches('input,textarea,select')&&!secret(el))return [0]
    return v===null?[-1]:probe?[1]:[1,v]
  }
  if(secret(el))return [-1]
  if(op==='checked'){
    if(!check(el))return [-1]
    if(el.indeterminate)return point?.[2]?[0]:[-1]
    return probe?[1]:[1,el.checked?1:0]
  }
  if(el.matches(':disabled')||el.closest('[aria-disabled=true]'))return [0]
  if(!canNavigate(el))return [-1]
  // An obscured button is never clicked. Re-resolve on the next iteration.
  if(['check','uncheck','fill','click','select'].includes(op)){
    const r=el.getBoundingClientRect(),x=r.left+r.width/2,y=r.top+r.height/2
    if(x<0||y<0||x>=innerWidth||y>=innerHeight){
      if(!probe){el.scrollIntoView({block:'center',inline:'center',behavior:'instant'});return [0]}
    }else{
      const cover=document.elementFromPoint(x,y)
      if(!cover||!el.contains(cover))return [probe?-3:0]
    }
  }
  if(op==='check'||op==='uncheck'){
    if(!check(el)||el.indeterminate)return [-1]
    const desired=op==='check'
    if(probe||el.checked===desired)return [1]
    el.click()
    return el.checked===desired?[1]:[-1]
  }
  if(op==='fill'){
    if(!writable(el))return [-1]
    if(probe)return [1]
    const set=Object.getOwnPropertyDescriptor(HTMLInputElement.prototype,'value').set
    set.call(el,text)
    el.dispatchEvent(new Event('input',{bubbles:true}))
    el.dispatchEvent(new Event('change',{bubbles:true}))
    return [el.value===text?1:-1]
  }
  if(op==='select'){
    if(!list(el)||el.options.length>2000)return [-1]
    if(probe&&point?.[1]==='target')return [1]
    if(!text)return [-1]
    const options=[...el.options].filter(o=>o.label.trim()===text&&selectable(o))
    if(options.length!==1)return [options.length?-2:0]
    const option=options[0]
    if(probe||option.selected)return [1]
    Object.getOwnPropertyDescriptor(HTMLSelectElement.prototype,'selectedIndex').set.call(el,option.index)
    el.dispatchEvent(new Event('input',{bubbles:true}))
    el.dispatchEvent(new Event('change',{bubbles:true}))
    return option.selected?[1]:[-1]
  }
  if(op==='click'&&el.matches(push)){
    if(!probe)el.click()
    return [1]
  }
  return [-1]
 }catch(e){return [-1]}
})()site";
} // namespace pulse::interactive
