// F1 opens a separate recovery walkthrough. Failure events affect this file only.
function panelState(){
 if(!S.panelSession){
  const init=PanelSession.fresh()
  S.panelSession=S.original?init:PanelSession.transition(PanelSession.transition(init,'show'),'ack')
 }
 return S.panelSession
}
const fallbackTitle=()=>L('Test recovery','Проверить возврат')
function describeFault(reason){
 return ({
  enabled:L('Enabled','Включено'),session:L('Opening','Запуск'),started:L('Panel shown','Панель открыта'),
  crash:L('Companion closed','Аварийный выход'),hang:L('No response','Зависание'),lost:L('Display disconnected','Экран отключён'),
  manual:L('Closed by user','Ручное закрытие'),disabled:L('Disabled','Выключено'),
  update:L('Start update','Начало обновления'),interrupted:L('Update interrupted','Обновление прервано'),
  shellLost:L('Explorer unavailable','Explorer недоступен'),recovered:L('Explorer is back','Explorer снова доступен'),
  loginFailed:L('Failed at sign-in','Ошибка при входе')
 })[reason]||L('Windows','Windows')
}
function recoveryPanel(){
 const s=panelState(),open=s.phase==='ready'
 const exit=!s.explorer?btn('simFault:shellBack',L('Explorer is back','Вернуть Explorer'),'desk','primary'):
  btn('simFault:'+(open?'manual':'show'),open?L('Close the panel','Закрыть панель'):L('Reopen explicitly','Включить вручную'),open?'close':'pulse','primary')
 return popHeading(fallbackTitle())+note(L('Simulation only. Your actual taskbar and Airkeep are unchanged.','Только имитация. Панель Windows и установленный Airkeep останутся без изменений.'))+
  '<div class="card v">'+titleBar('Airkeep Desktop',pill(describeFault(s.last),open?'green':'amber'))+
   '<p>'+(!s.explorer?L('The monitor remains available. Do not retry until Explorer returns.','Монитор доступен. Ждём возвращения Explorer.'):
   s.hold?L('Automatic restarts paused. A return to Windows never closes the monitor.','Повторный запуск приостановлен. Монитор продолжает работу.'):
   L('Choose a failure to test. No shortcuts or screen space are reserved.','Выберите сбой. Макет не резервирует область экрана и сочетания клавиш.'))+'</p>'+
   '<div class="actions">'+exit+btn('page:home',pageName('home'),'home')+'</div></div>'+
   (open?titleBar(L('Try a failure','Примеры сбоев'))+'<div class="actions">'+PanelSession.faults.filter(x=>x!=='update').map(k=>btn('simFault:'+k,describeFault(k))).join('')+'</div>':'')+
   titleBar(L('Local log','Журнал в памяти'))+'<div class="v">'+s.history.slice(-4).reverse().map(k=>'<div class="h">'+dot(k==='started'?'green':'sky')+esc(describeFault(k))+'</div>').join('')+'</div>'
}
function simulateFallback(action){
 const state=panelState()
 let next=PanelSession.transition(state,action)
 if(next.phase==='opening')next=PanelSession.transition(next,'ack')
 S.panelSession=next
 S.original=next.phase!=='ready'
 if(!S.original)S.active='pulse'
 if(S.original&&!S.min)S.active='pulse'
 if(!next.explorer&&action==='show'){
  popup('recovery',el('lab').querySelector('.badge'));return
 }
}
