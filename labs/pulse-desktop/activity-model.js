// Input can be a snapshot provided by an isolated test. No socket, file access,
// notification API or real client is attached to the HTML demonstration.
const ActivityModel=(()=>{
 function urgency(e){
  if(e.later)return -1
  if(e.kind==='failure'&&e.unread||e.unread&&e.urgent)return 5
  if(e.kind==='question'&&!e.answer&&!e.sent)return 4
  if(e.kind==='alarm'&&e.unread)return 3
  if(typeof e.progress==='number'&&e.progress<100)return 2
  return e.unread?1:0
 }
 function current(entries,pin=''){
  const pinned=entries.find(x=>x.id===pin&&!x.later)
  if(pinned)return pinned
  let best=-1,n=null
  for(const row of entries){
   const value=urgency(row)
   if(value>best){best=value;n=row}
  }
  return n
 }
 // One bucket per priority, keep arrival order within a bucket. This is a
 // view of the records. Browsing never changes read state or the actual pin.
 function focusQueue(entries,pin=''){
  const bins=[[],[],[],[],[],[],[]]
  for(const row of entries){
   const rank=urgency(row)
   if(rank>=0)bins[row.id===pin?0:6-rank].push(row)
  }
  return bins.flat()
 }
 function candidate(n,now=Date.now()){
  const okay=x=>Number.isSafeInteger(x)&&x>0
  if(!n||!okay(n.id)||n.id<4000000000000||!okay(n.first)||!okay(n.expires)||n.expires<=now||
     typeof n.text!=='string'||typeof n.title!=='string'||typeof n.by!=='string')return null
  const at=Array.isArray(n.e)&&okay(n.e[0])?n.e[0]:n.first
  if(at>now+30000||n.first>at||n.expires<n.first)return null
  const progress=Number.isInteger(n.progress)&&n.progress>=0&&n.progress<=100?n.progress:undefined
  const canReply=n.question===true&&n.reply===true&&!n.sent
  const id='rc'+n.id+'_'+n.first
  return {id,ownerLabel:n.by.slice(0,200),src:'agent',app:'agent',at,first:n.first,expires:n.expires,
    mailId:n.id,mailCursor:n.cursor,kind:canReply?'question':progress==null?'info':'work',unread:n.read!==true,
    sent:n.sent===true,urgent:n.urgent===true,progress,later:n.later>now,pin:n.pin===true,
    time:new Date(at).toLocaleTimeString('en-GB',{hour:'2-digit',minute:'2-digit'}),
    title:n.title.slice(0,180),description:n.text.slice(0,1500)}
 }
 function importRows(rows,now){
  const valid=new Map()
  for(const r of Array.isArray(rows)?rows.slice(-512):[]){
   const e=candidate(r,now)
   if(e&&(!valid.has(e.id)||valid.get(e.id).at<=e.at))valid.set(e.id,e)
  }
  return Array.from(valid.values()).sort((a,b)=>b.at-a.at||a.id.localeCompare(b.id))
 }
 function quiet(p,minute){
  if(!p||p.enabled!==true)return false
  let {from,to}=p
  if(![from,to,minute].every(n=>Number.isInteger(n)&&n>=0&&n<1440)||from===to)return false
  return from<to?minute>=from&&minute<to:minute>=from||minute<to
 }
 return Object.freeze({current,focusQueue,importRows,quiet})
})()
if(typeof module!=='undefined'&&module.exports)module.exports=ActivityModel
