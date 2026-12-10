// SPDX-License-Identifier: MIT
import fs from 'node:fs';
import path from 'node:path';
import os from 'node:os';
import {fileURLToPath} from 'node:url';
import {spawnSync} from 'node:child_process';
const root=path.resolve(path.dirname(fileURLToPath(import.meta.url)),'..');
const out=fs.mkdtempSync(path.join(os.tmpdir(),'olcm-tests-'));
const zig=process.argv[2]==='--zig'?process.argv[3]:null;
let failures=0;
try{
 for(const file of fs.readdirSync(path.join(root,'tests')).filter(f=>f.endsWith('.cpp'))){
  const src=path.join(root,'tests',file),bin=path.join(out,file+(zig?'.wasm':process.platform==='win32'?'.exe':'.out'));
  const args=zig?['cc','-x','c++','-std=c++17','-nostdlib','-fno-exceptions','-fno-rtti','-fsanitize-trap=all','-target','wasm32-freestanding','-Wl,--no-entry','-Wl,--export=run']:
    ['-std=c++17','-O1','-g','-fsanitize=address,undefined','-fno-omit-frame-pointer'];
  let inputs=[src];
  if(!zig){const main=path.join(out,'main.cpp');fs.writeFileSync(main,'extern "C" int run();\nint main(){return run();}\n');inputs.push(main);}
  const build=spawnSync(zig||process.env.CXX||'c++',[...args,'-I'+path.join(root,'src'),...inputs,'-o',bin],{encoding:'utf8',timeout:120000});
  if(build.status!==0)throw Error(`${file}: compile failed\n${build.error||build.stderr}`);
  let result;
  if(zig){const {instance}=await WebAssembly.instantiate(fs.readFileSync(bin));result=instance.exports.run();}
  else {const test=spawnSync(bin,[],{encoding:'utf8',timeout:30000});result=test.status;if(result)console.error(test.stderr);}
  if(result){console.error(`FAIL ${file}: fixture line ${result} (native exit may be truncated)`);++failures;}
  else console.log('PASS '+file);
 }
}finally{fs.rmSync(out,{recursive:true,force:true});}
if(failures)process.exitCode=1;
