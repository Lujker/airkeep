// Read-only ranking of existing catalog entries. Matching is data only. Searching
// does not call providers, shell commands, network, guest processes or permissions.
const PulseLookup=(()=>{
 const normalize=s=>String(s??'').toLowerCase().replace(/ё/g,'е').trim().slice(0,320)
 const groups={'>':['actions'],'@':['agent','guest'],'#':['objects','metric','service','port','file'],'/':['apps']}
 const names={'служба':'service','службы':'service','services':'service','порт':'port','порты':'port','память':'memory',
  'агент':'agent','агенты':'agent','сценарий':'scenario','сценарии':'scenario','сеть':'network','папка':'folder'}
 function parse(query){
  const value=normalize(query)
  const prefix=groups[value[0]]?value[0]:''
  const text=value.substring(prefix.length).trim()
  const tokens=text.split(/\s+/).filter(Boolean).slice(0,24).map(t=>Object.hasOwn(names,t)?names[t]:t)
  return {prefix,groups:groups[prefix],text,tokens}
 }
 const priority={guest:30,agent:29,service:25,port:23,metric:24,actions:18,apps:15,file:13,objects:10}
 function prepare(type,label,subtitle='',tags=''){
  return {type,title:normalize(label),extra:normalize(tags),body:normalize(subtitle)}
 }
 function score(q,{type,title,extra,body}){
  if(q.groups&&!q.groups.includes(type))return -1
  let value=priority[type]||0
  for(const t of q.tokens){
   if(title.includes(t))value+=65
   else if(extra.includes(t))value+=30
   else if(body.includes(t))value+=10
   else return -1
  }
  return value+(q.text&&title===q.text?900:q.text&&title.startsWith(q.text)?300:0)
 }
 function rank(q,type,label,subtitle='',tags=''){
  return score(q,prepare(type,label,subtitle,tags))
 }
 function pick(q,entries,limit=40){
  const seen=new Set(),matches=[]
  for(const entry of entries){
   if(!entry||typeof entry[0]!=='string'||seen.has(entry[0]))continue
   const score=rank(q,entry[5],entry[1],entry[2],entry[4])
   if(score<0)continue
   seen.add(entry[0])
   matches.push({score,entry})
  }
  return matches.sort((a,b)=>b.score-a.score).slice(0,limit).map(x=>x.entry)
 }
 return Object.freeze({parse,prepare,score,rank,pick})
})()
if(typeof module!=='undefined'&&module.exports)module.exports=PulseLookup
