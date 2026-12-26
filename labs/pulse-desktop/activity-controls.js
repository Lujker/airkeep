function isQuiet(){return cfg().quiet||privacy()||ActivityModel.quiet(S.quietPeriod,S.minute??872)}
function activeQuestion(e){return e&&e.kind==='question'&&!e.sent&&!e.answer&&!e.later}
function saveAnswer(){
 if(S.answerKey)S.answers={...S.answers,[S.answerKey]:S.answer}
}
function selectAnswer(e){
 if(S.answerKey===e?.id&&activeQuestion(e))return
 saveAnswer()
 S.answerKey=activeQuestion(e)?e.id:null
 S.answer=S.answerKey?S.answers?.[S.answerKey]||'':''
}
function removeMessage(key){
 if(S.answers)delete S.answers[key]
 if(S.needsReview)delete S.needsReview[key]
 if(S.answerKey===key){S.answer='';S.answerKey=null}
 for(const name of ['pin','pinned','floating'])if(S[name]===key)S[name]=null
 if(S.testReply?.id===key)S.testReply=null
}
function replaceActivity(raw,now=Date.now()){
 const incoming=ActivityModel.importRows(raw,now)
 const keep=new Set(incoming.map(x=>x.id)),lost=S.events.filter(e=>e.mailId&&!keep.has(e.id))
 for(const e of lost)removeMessage(e.id)
 let updated=false
 for(const n of incoming){
   const old=S.events.find(e=>e.id===n.id)
   if(!old)continue
   if(!activeQuestion(n)){
     if(S.answers)delete S.answers[n.id]
     if(S.needsReview)delete S.needsReview[n.id]
     continue
   }
   if((n.id===S.answerKey||S.answers?.[n.id])&&(old.title!==n.title||old.description!==n.description)){
     S.needsReview={...S.needsReview,[n.id]:true};updated=true
   }
 }
 const other=S.events.filter(e=>!e.mailId)
 S.events=incoming.concat(other)
 const target=selectedEvent(),input=el('reply')||el('replyFull')
 if(S.answerKey&&!S.events.some(e=>e.id===S.answerKey&&activeQuestion(e)))removeMessage(S.answerKey)
 const sensitiveChange=updated||lost.length||S.panel==='launch'||!target||!input||target.id!==S.answerKey||privacy()
 if(sensitiveChange){
  hush()
  el('toast').textContent='';el('toast').className=''
  if(S.panel==='launch'){S.query='';S.hit=0;S.hits=[]}
  keepFocus(()=>drawUI())
 }else{
  refreshActivityLabels(target)
 }
}
function activityCounts(){
 const q=S.events.filter(activeQuestion).length,w=S.events.filter(x=>x.kind==='failure'&&x.unread).length
 const state=[L('Waiting','Вопросы')+' '+q,L('Urgent','Срочно')+' '+w]
 return '<div class="h activityCounts">'+pill(state[0],q?'violet':'sky')+pill(state[1],w?'amber':'sky')+'</div>'
}
function quietHours(){
 const p=S.quietPeriod||{enabled:false,from:1320,to:480}
 const fmt=x=>String(Math.floor(x/60)).padStart(2,'0')+':'+String(x%60).padStart(2,'0')
 return '<div class="card">'+titleBar(L('Quiet hours','Тихие часы'),toggle('quietPeriod',p.enabled,L('Quiet hours','Тихие часы')))+
 '<div class="actions setPeriod">'+[['from',L('Start','Начало')],['to',L('End','Конец')]].map(([k,t])=>'<label class="h">'+t+' <input type="time" data-hour="'+k+'" value="'+fmt(p[k])+'"></label>').join('')+
 pill(isQuiet()?L('Muted','Без звука'):L('Active','Включено'),isQuiet()?'amber':'green')+'</div></div>'
}
function adjustHour(k,t){
 const [h,m]=t.split(':').map(Number)
 if(!['from','to'].includes(k)||!Number.isInteger(h)||!Number.isInteger(m)||h<0||m<0||h>=24||m>=60)return
 S.quietPeriod={enabled:false,from:1320,to:480,...S.quietPeriod,[k]:60*h+m}
 if(isQuiet()){el('toast').className='';el('toast').textContent=''}
 drawUI()
 focusSoon($('[data-hour="'+k+'"]'))
}
