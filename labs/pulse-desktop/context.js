// UI-only scenarios. No triggers are registered in the operating system.
const contexts=()=>[L('No condition','Без условия'),L('Editor focused','Редактор активен'),L('Fullscreen game','Игра на весь экран'),L('Presenting','Презентация'),L('On battery','От батареи'),L('Office in focus','Офисное приложение')]
const ruleData=()=>S.profileRules??={enabled:false,observed:0,manual:null,base:null,bindings:{},layouts:[],generation:0,reason:'base'}
function modeName(){
 const r=ruleData()
 return r.reason==='manual'?L('Manual selection','Ручной выбор'):r.reason==='automatic'?contexts()[cfg().profile]:L('Current layout','Текущая раскладка')
}
function visualSnapshot(c){
 return {...PanelPlan.shape(c),quiet:c.quiet,privacy:c.privacy,profile:c.profile}
}
function selectVisualProfile(i,source='manual'){
 const r=ruleData(),c=cfg()
 if(S.workDraft){
  announce(L('Apply or discard your layout first.','Сначала примените или отмените раскладку.'))
  return false
 }
 if(source==='manual')r.manual=i
 if(source==='automatic'&&r.manual!=null)return false
 if(r.base)Object.assign(c,structuredClone(r.base))
 if(i==null||i===0){
  r.reason='base';r.base=null;r.manual=null;c.profile=0
  return true
 }
 r.base??=visualSnapshot(c)
 Object.assign(c,structuredClone(r.base))
 const id=r.bindings[i],binding=r.layouts.find(x=>x.id===id)
 if(binding)Object.assign(c,structuredClone(binding.value))
 else if(layouts.includes(id))c.layout=id
 else if(i===2||i===4)c.layout='Minimal'
 c.profile=i
 if(i===1)c.crowd=true
 if(i===2||i===5)c.quiet=true
 if(i===3){c.quiet=true;c.privacy=true}
 r.reason=source
 return true
}
let contextTimer
function showContext(i){
 const r=ruleData()
 r.observed=i
 const serial=++r.generation,owner=S
 clearTimeout(contextTimer)
 if(r.enabled){
  if(i===3){
   // Hide text synchronously, before settling any other visual change.
   prepareRedraw();drawUI()
  }
  if(r.manual!=null)return
  contextTimer=setTimeout(()=>{
   if(owner!==S||r.generation!==serial||!r.enabled||r.manual!=null||S.workDraft)return
   if(selectVisualProfile(r.observed,'automatic')){prepareRedraw();keepFocus(()=>drawUI())}
  },320)
 }
}
function contextPanel(){
 const r=ruleData()
 const choice=S.profileEdit||1
 const customNames=r.layouts.map(x=>[x.id,x.name])
 const attached=[['',L('Use preset','По умолчанию')],...layouts.map(k=>[k,k]),...customNames]
 const options=attached.map(([v,t])=>'<option value="'+esc(v)+'"'+((r.bindings[choice]||'')===v?' selected':'')+'>'+esc(t)+'</option>').join('')
 const selected=r.layouts.find(x=>x.id===r.bindings[choice])
 return '<div class="card v">'+titleBar(L('Visual profiles','Профили оформления'),btn('pop:profiles',profiles()[cfg().profile],'point','link'))+
 '<p>'+esc(modeName())+(r.manual!=null?' · '+L('overrides automatic choices','имеет приоритет')+(r.enabled&&r.observed?' · '+contexts()[r.observed]:''):'')+'</p>'+
 '<div class="setting">'+glyph('clock')+label(L('Switch automatically','Переключать автоматически'),L('Only simulated conditions below','Только условия макета ниже'))+toggle('autoContext',r.enabled,L('Automatic mode','Автоматический режим'))+'</div>'+
 '<div class="actions">'+contexts().map((t,i)=>btn('context:'+i,t,'',chosen(r.observed,i),'',r.enabled?'':'disabled')).join('')+'</div>'+
 (r.reason!=='base'?btn('restoreProfile',L('Restore previous layout','Вернуть прежнюю раскладку'),'back','link'):'')+
 '<hr>'+titleBar(L('Profile layout','Раскладка профиля'))+
 '<div class="actions">'+profiles().map((t,i)=>i?btn('editProfile:'+i,t,'',chosen(choice,i)):'').join('')+'</div>'+
 '<label class="v profileLink">'+L('Choose a layout','Выбрать раскладку')+'<select id="profileLayout">'+options+'</select></label>'+
 '<div class="actions">'+btn('saveCustom',L('Save current layout','Сохранить текущую'),'plus')+
 (selected?btn('dropCustom',L('Remove layout…','Удалить раскладку…'),'close','danger'):'')+'</div>'+
 (S.dropping?note(L('Choose a replacement. All linked profiles will use it.','Выберите замену для всех связанных профилей.'))+
  '<div class="actions">'+layouts.map((t,i)=>btn('replaceCustom:'+i,t)).join('')+btn('dropCancel',cancelLabel())+'</div>':'')+'</div>'
}
function changeProfileLayout(value){
 const r=ruleData()
 if(value===''||layouts.includes(value)||r.layouts.some(x=>x.id===value)){
  r.bindings[S.profileEdit||1]=value;S.dropping=null
  drawUI();focusSoon(el('profileLayout'))
 }
}
function contextChoice(k,v,a){
 const r=ruleData()
 if(k==='autoContext'){
  r.enabled=!r.enabled
  if(!r.enabled){clearTimeout(contextTimer);++r.generation;r.observed=0;if(!r.manual)selectVisualProfile(0,'automatic')}
  else showContext(r.observed)
 }else if(k==='context'&&r.enabled)showContext(a)
 else if(k==='editProfile'){S.profileEdit=a;S.dropping=null}
 else if(k==='restoreProfile'){selectVisualProfile(0);dismiss()}
 else if(k==='saveCustom'){
  if(r.layouts.length>=10){announce(L('Up to 10 sample layouts','До 10 раскладок в макете'));return true}
  const id='layout'+(++S.clock)
  r.layouts.push({id,name:layoutLabel()+' '+S.clock,value:PanelPlan.shape(cfg())})
  r.bindings[S.profileEdit||1]=id
  S.dropping=null
 }else if(k==='dropCustom')S.dropping=r.bindings[S.profileEdit||1]
 else if(k==='dropCancel')S.dropping=null
 else if(k==='replaceCustom'&&S.dropping&&layouts[a]){
  const id=S.dropping
  const linked=r.bindings[cfg().profile]===id
  for(const [key,value] of Object.entries(r.bindings))if(value===id)r.bindings[key]=layouts[a]
  r.layouts=r.layouts.filter(x=>x.id!==id)
  if(linked)selectVisualProfile(cfg().profile,r.reason)
  S.dropping=null
 }else return false
 return true
}
