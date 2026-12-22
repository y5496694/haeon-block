const fs=require('node:fs'),path=require('node:path'),{spawnSync}=require('node:child_process');
process.chdir(path.resolve(__dirname,'..'));
fs.mkdirSync('work',{recursive:true});
for(const check of ['regress','fleet','modes','recipe-test','allrecipes',...(process.argv.includes('--browser')?['test-craft','gear-test','bench-ui','yard-ui','pc','multi']:[])]){
  console.log('Running',check);
  const result=spawnSync(process.execPath,[path.join('tests',check+'.cjs')],{stdio:'inherit',windowsHide:true});
  if(result.status!==0)process.exit(result.status||1);
}
