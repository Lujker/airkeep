// Capability checks are repeated on commit. Preserve the observed value when
// the system refuses a request. No hover handler calls this action.
const deviceStates=()=>[L('Available','Доступно'),L('No device','Нет устройства'),L('Denied','Нет прав'),L('Error','Ошибка')]
const deviceMessage=i=>[
 '',
 L('No compatible device is connected.','Подходящее устройство не подключено.'),
 L('Access denied. Previous value kept.','Недостаточно прав. Сохранено прежнее значение.'),
 L('Change failed. Restored last reported value.','Не удалось применить. Возвращено последнее значение.')
][i]
const deviceKeys=['sound','wifi','bluetooth','bright','volume','eco']
function setDeviceValue(k,v){
 if(!deviceKeys.includes(k))return false
 const mode=S.deviceMode||0
 S.deviceMessage=deviceMessage(mode)
 if(mode)return false
 if(typeof v==='number'&&!Number.isFinite(v))return false
 // Device actions are session-only. Applying or reverting a layout draft must
 // never revert a change the user made to an unrelated control.
 S.cfg[k]=v
 if(S.workDraft)S.workDraft[k]=v
 return true
}
function devicePanel(){
 const k=S.device
 const names={wifi:['Studio 5G','Guest Wi-Fi'],bluetooth:['Gamepad','Headphones'],sound:[L('Speakers','Динамики'),'USB Audio']}
 const profile=names[k]||[],current=S.deviceState?.[k]||0
 return popHeading(switchNames()[k])+(S.deviceMode===1?note(deviceMessage(1),'alert'):
 profile.map((name,i)=>row('device:'+i,I(k==='sound'?'volume':k),name,L('Demo device','Тестовое устройство'),i===current?I('ok'):'')).join(''))+
 (S.deviceMessage&&S.deviceMode!==1?note(S.deviceMessage,'alert'):'')+row('pop:settings',I('left'),quickLabel())
}
function deviceIssue(){
 return '<p id="deviceMessage" class="notice problem" role="status"'+(S.deviceMessage?'':' hidden')+'>'+esc(S.deviceMessage)+'</p>'
}
function selectDevice(i){
 if(!Number.isInteger(i)||i<0||i>1)return
 if(S.deviceMode){S.deviceMessage=deviceMessage(S.deviceMode);fillPopup();return}
 S.deviceState={...S.deviceState,[S.device]:i}
 S.deviceMessage=''
 popup('settings')
}
function volumeSlider(k,i,t){
 const v=cfg()[k],blocked=S.deviceMode===1
 const more=k==='volume'?ib('devices:sound','right',L('Output device','Устройство вывода'),'smallIb',15):''
 return '<div class="slide">'+(k==='volume'?ib('quick:sound',i,switchNames().sound):I(i))+
 '<input type="range" min="0" max="100" step="1" data-slide="'+k+'" value="'+v+'" aria-label="'+esc(t)+'" '+(blocked?'disabled':'')+'><output>'+v+'%</output>'+more+'</div>'
}
function changeSlide(t){
 const k=t.dataset.slide
 if(['radius','gap','blur','opacity'].includes(k)){
  const prefs=draftPanel()
  prefs[k]=PanelPlan.shape({...prefs,[k]:Number(t.value)})[k]
  t.nextElementSibling.textContent=prefs[k]+(k==='opacity'?'%':' px')
  applyTheme();drawDock()
  const area=$('.pageHead .h')
  if(area)area.innerHTML=editorActions()
  return
 }
 if(k!=='volume'&&k!=='bright')return
 if(!setDeviceValue(k,clamp(Number(t.value),0,100)))t.value=String(cfg()[k])
 t.nextElementSibling.textContent=cfg()[k]+'%'
 const reason=el('deviceMessage')
 if(reason){reason.textContent=S.deviceMessage;reason.hidden=!S.deviceMessage;positionPopup()}
}
function quickTile(k,i,d){
 const t=switchNames()[k],c=cfg(),checked=c[k],blocked=deviceKeys.includes(k)&&S.deviceMode===1
 return '<div class="quick '+(!blocked&&checked?'on':'')+'">'+
 cmd('quick:'+k,glyph(i,'sky',29)+label(t,blocked?deviceStates()[1]:d||(checked?L('On','Вкл.'):L('Off','Выкл.'))),'grow',t,
   'role="switch" aria-checked="'+!!checked+'"'+(blocked?' disabled':''))+
 (k==='wifi'||k==='bluetooth'?ib('devices:'+k,'right',L('Select device','Выбор устройства'),'smallIb',15):'')+'</div>'
}
function quickPanel(){
 const c=cfg()
 const controls=[['wifi','wifi',c.wifi?(S.deviceState?.wifi?'Guest Wi-Fi':'Studio 5G'):''],['bluetooth','bluetooth',c.bluetooth?(S.deviceState?.bluetooth?'Headphones':'Gamepad'):''],['quiet','moon',''],['eco','battery',''],['rate','clock',''],['privacy','shield','']]
 return popHeading(quickLabel(),ib('page:settings','settings',settingsLabel()))+
 '<div class="toggles">'+controls.map(([k,i,d])=>quickTile(k,i,d)).join('')+'</div>'+
 volumeSlider('volume',c.sound?'volume':'mute',L('Volume','Громкость'))+
 volumeSlider('bright','sun',L('Brightness','Яркость'))+deviceIssue()+
 '<div class="actionGrid">'+[['page:settings','sliders',L('Panel','Панель')],['pop:profiles','point',L('Layout','Раскладка')],['theme','sun',L('Theme','Тема')],['pop:tray','up',L('Tray','Трей')]].map(([a,k,t])=>cmd(a,I(k,19)+t)).join('')+'</div>'+
 titleBar(L('Demo devices','Устройства в макете'))+split('deviceMode',deviceStates(),S.deviceMode||0)
}
