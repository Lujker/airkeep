// Bundle a self-contained, local simulator. No dependencies or network calls.
const fs=require('node:fs'),path=require('node:path')
const root=path.resolve(__dirname,'..'),from=path.join(root,'labs/pulse-desktop'),out=path.join(root,'build/desktop-lab')
fs.mkdirSync(out,{recursive:true})
const read=file=>fs.readFileSync(path.join(from,file),'utf8')
let source=read('page.html')
for(const module of ['theme.css','panel-plan.js','activity-model.js','model.js','objects.js','window-model.js','lookup.js','display-plan.js','session.js','view.js','devices.js','surfaces.js','guest-model.js','sources.js','drafts.js','graph.js','workspace.js','activity-controls.js','activities.js','context.js','builder.js','customize.js','recovery.js','choices.js','events.js']){
 const content=module==='lookup.js'?fs.readFileSync(path.join(root,'src',module),'utf8'):read(module)
 if(/<\/(script|style)>/i.test(content))throw new Error('Unexpected raw closing tag')
 source=source.replace(module.endsWith('.css')?'/* INCLUDE '+module+' */':'// INCLUDE '+module,()=>content)
}
for(const lang of ['en','ru']){
 const name='Airkeep-Desktop'+(lang==='en'?'':'-RU')+'.html'
 const html=source.replace('lang="en" data-lang="en"','lang="'+lang+'" data-lang="'+lang+'"')
 if(html.includes('INCLUDE ')||/https?:\/\//i.test(html))throw new Error('Bundle should be local')
 fs.writeFileSync(path.join(out,name),html)
 console.log(name,Buffer.byteLength(html),'bytes')
}
