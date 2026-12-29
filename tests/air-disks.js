// The bridge only records UI intents. No WSL command or file operation.
const {load,open}=require('./air-fixture')
const assert=require('node:assert/strict')
async function run(b,lang,width){
 const {p,click,emit,errors}=await load(b,{width,height:775,lang,theme:lang?'dark':'light',page:2})
 const machine='Debian',backup='D:\\Backup Samples\\Linux instance & example.tar'
 const guest={name:machine,managed:true,revision:'sample',running:false,start:false,keep:false,
   disk:{identity:'fixture',location:'D:\\WSL\\test',vhdMB:8132},plan:[],state:'Stopped'}
 const select=async cfg=>{await p.evaluate(v=>emit({config:{...window.cfg,known:true,machines:[v.guest],selected:v.guest.name,...v.cfg}}),{guest,cfg})
   await click('distro:0')
   await click('sub:8')
 }
 const button=p.locator('[data-a="hub:delete:"]')
 await select({rules:[{machine:'',graph:[{parts:[{graph:[{machine:'debian'}]}]}]}]})
 assert.ok(await button.isDisabled())
 await select({flow:{steps:[{machine:'DEBIAN'}]}})
 assert.ok(await button.isDisabled())
 await select({flow:{steps:[{machine:'Debian-12'}]}})
 assert.ok(await button.isEnabled())
 const row=p.locator('.labCompare.picked')
 assert.equal(await row.count(),1)
 assert.ok((await row.innerText()).includes(lang?'Остановлен':'Stopped'))
 assert.ok(await row.evaluate(el=>[el,...el.children].every(item=>item.scrollWidth<=item.clientWidth+1)))
 if(width<500){
   assert.ok(await p.locator('.labCompare.head').isHidden())
   assert.equal(await row.locator('small:visible').count(),3)
   await row.scrollIntoViewIfNeeded()
   await p.screenshot({path:'build/airkeep/disk-table-'+width+'.png'})
 }
 const last=cmd=>p.evaluate(c=>sent.findLast(x=>x.cmd===c),cmd)
 let serial=0
 for(const op of ['delete','compact','move','export']){
    const data={machine,backup:op==='delete'?'':backup,path:op==='move'?'D:\\New folder':'',op}
    await emit({prompt:'Approval',serial:++serial,diskReview:data})
    const review=p.locator('[data-disk-review]')
    const text=await review.innerText()
    assert.ok(text.includes(machine))
    if(op==='delete')assert.match(text,/навсегда|безвозвратно|permanent/)
    else assert.ok(text.includes(backup))
    if(op==='move')assert.ok(text.includes(data.path))
    assert.equal(await review.evaluate(el=>el.scrollWidth-el.clientWidth<=1),true)
    assert.equal(await p.evaluate(()=>document.activeElement.dataset.a),'close')
    if(op==='move')await p.screenshot({path:'build/airkeep/disk-move-'+width+'.png'})
    await p.keyboard.press('Escape')
    assert.deepEqual(await last('answer'),{cmd:'answer',serial,yes:false})
 }
 await click('sub:4')
 const active={target:machine,active:'compact',index:-1,items:[],feeds:[]}
 const progress={transfer:11,cancelable:true,cancelling:false,stage:'export',elapsed:70,percent:-1}
 await emit({center:{...active,progress}})
 const cancel=p.locator('.transferCancel:visible')
 assert.equal(await cancel.count(),1)
 assert.match(await p.locator('.transferMeta').innerText(),/следующий шаг|next step/)
 const verify={...progress,stage:'verify',bytes:2048,total:8192,rate:1024,percent:25}
 await emit({centerProgress:verify})
 const bar=p.locator('.transferBox .hubMeter:visible')
 assert.equal(await bar.getAttribute('aria-valuenow'),'25')
 assert.match(await p.locator('.transferMeta').innerText(),/2.0 KiB . 8.0 KiB/)
 assert.ok((await p.locator('.transferMeta').innerText()).includes('1.0 KiB'))
 await emit({centerProgress:{...verify,percent:18}})
 assert.equal(await bar.getAttribute('aria-valuenow'),'25')
 await bar.evaluate(el=>window.checkedElement=el)
 await emit({centerProgress:{...verify,bytes:4096,percent:50}})
 assert.equal(await bar.evaluate(el=>el===window.checkedElement),true)
 await emit({centerProgress:{...verify,stage:'recheck',bytes:1024,percent:12}})
 assert.equal(await bar.evaluate(el=>el===window.checkedElement),false)
 assert.equal(await bar.getAttribute('aria-valuenow'),'12')
 assert.match(await bar.innerText(),/Сверка|Final/)
 await bar.scrollIntoViewIfNeeded()
 await p.screenshot({path:'build/airkeep/disk-check-'+width+'.png'})
 await cancel.click()
 assert.deepEqual(await last('cancelDownload'),{cmd:'cancelDownload',transfer:11})
 await emit({centerProgress:{...progress,cancelling:true,cancelable:false,stage:'tar'}})
 assert.equal(await cancel.count(),0)
 assert.match(await p.locator('.transferMeta').innerText(),/Завершаем копию|Finishing backup/)
 const show=async result=>{
   await emit({center:{active:'',items:[],feeds:[],result:{machine,op:'compact',backup,backupBytes:8388608,...result}}})
   const receipt=p.locator('.diskReceipt')
   assert.equal(await receipt.count(),1)
   assert.ok(await receipt.evaluate(el=>el.scrollWidth-el.clientWidth<=1))
   return receipt.innerText()
 }
 const cancelled=await show({ok:false,issue:'cancelled'})
 assert.ok(cancelled.includes(backup))
 assert.match(cancelled,/до начала операции|before it started/)
 assert.doesNotMatch(cancelled,/Download|Загрузк/)
 const shrunk=await show({ok:true,vhdBeforeMB:1200,vhdAfterMB:1120})
 assert.match(shrunk,/80\.0 MiB/)
 assert.ok(shrunk.includes(backup))
 await p.screenshot({path:'build/airkeep/disk-shrink-'+width+'.png'})
 assert.match(await show({ok:true,vhdBeforeMB:1120,vhdAfterMB:1120}),/Unchanged|Без изменений/)
 assert.match(await show({ok:true,vhdBeforeMB:1120,vhdAfterMB:1130}),/Увеличение на|Larger by/)
 assert.match(await show({ok:true}),/Не удалось измерить|could not be measured/)
 assert.match(await show({ok:false,issue:'unverified'}),/Нет подтверждения|Unverified/)
 assert.deepEqual(errors,[])
 await p.close()
 console.log('Dependency reasons, review, cancellation, saved backup and VHDX size deltas passed',lang,width)
}
;(async()=>{const b=await open()
 try {for(const [lang,width] of [[0,1180],[1,970],[1,390],[0,330]])await run(b,lang,width)}
 finally{await b.close()}
})().catch(e=>{console.error(e);process.exitCode=1})
