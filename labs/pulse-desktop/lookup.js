// Read-only ranking of existing catalog entries. Matching is data only. Searching
// does not call providers, shell commands, network, guest processes or permissions.
const PulseLookup=(()=>{
 const normalize=s=>String(s??'').toLocaleLowerCase().replace(/ё/g,'е').trim().slice(0,320)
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
 function rank(q,type,label,subtitle='',tags=''){
  if(q.groups&&!q.groups.includes(type))return -1
  const title=normalize(label),extra=normalize(tags),body=normalize(subtitle)
  const parts=[title,extra,body]
  if(!q.tokens.every(t=>parts.some(field=>field.includes(t))))return -1
  const priority={guest:30,agent:29,service:25,port:23,metric:24,actions:18,apps:15,file:13,objects:10}
  return (q.text&&title===q.text?900:q.text&&title.startsWith(q.text)?300:0)+
   q.tokens.reduce((score,t)=>score+(title.includes(t)?65:extra.includes(t)?30:10),0)+(priority[type]||0)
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
 return Object.freeze({parse,rank,pick})
})()
if(typeof module!=='undefined'&&module.exports)module.exports=PulseLookup
