// Self-contained, shareable screenshots. All assets are from the public
// allowlist. Never include a WebView profile, filesystem paths or a live feed.
const fs=require('node:fs')
const path=require('node:path')
const dir=path.resolve(__dirname,'../docs')
const out=path.resolve(dir,'../build/site-assets')
const read=name=>fs.readFileSync(path.join(dir,name))
const text=name=>read(name).toString('utf8').replaceAll('\r\n','\n')
fs.mkdirSync(out,{recursive:true})
const icon='data:image/svg+xml;base64,'+read('airkeep.svg').toString('base64')
const asset={}
for(const name of ['overview','resources','wsl','board','actions','diagnostics','cleanup','inbox']){
  for(const tone of ['light','dark'])for(const suffix of ['','-ru']){
    const file='airkeep-'+name+'-'+tone+suffix+'.png'
    const pixels=read(file)
    if(pixels.readUInt32BE(16)!==1260||pixels.readUInt32BE(20)!==842)throw Error('Expected native-size gallery image '+file)
    asset[file]='data:image/png;base64,'+pixels.toString('base64')
  }
}
const html=text('index.html').replace('<html lang="en">','<html lang="en" data-portable="ru">')
  .replace('<link rel="stylesheet" href="site.css">',()=>'<style>\n'+text('site.css')+'</style>')
  .replace('<script src="site.js"></script>',()=>'<script type="application/json" id="air-screens">'+JSON.stringify(asset)+'</script>\n<script>\n'+text('site.js')+'</script>')
  .replaceAll('"airkeep.svg"','"'+icon+'"')
  .replace('src="airkeep-overview-light.png"','')
if(/<(?:script|img)[^>]* src="(?!data:)/.test(html)||html.includes('file:///'))throw Error('Unexpected external media')
const file=path.join(out,'Airkeep-Tour.html')
fs.writeFileSync(file,html)
console.log('Airkeep-Tour.html ·',Object.keys(asset).length,'embedded screenshots ·',fs.statSync(file).size,'bytes')
