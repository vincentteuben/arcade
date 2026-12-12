import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {join} from "node:path";
import vm from "node:vm";
import {pathToFileURL} from "node:url";
const dist=join(process.argv[2],"dist");
const {IDBFactory}=await import(pathToFileURL(process.argv[3]).href);
const idb=new IDBFactory(),html=readFileSync(join(dist,"installed.html"),"utf8");
const script=html.match(/<script>([\s\S]*)<\/script>/)[1];
assert.ok(!/\batob\s*\(|\bfetch\s*\(|localStorage|__PIN__/.test(script));
const pin=JSON.parse(readFileSync(join(dist,"manifest.json")));
const pack=new Uint8Array(readFileSync(join(dist,"arcade.atum")));
const hash=b=>createHash("sha256").update(b).digest("hex");
assert.equal(pack.length,pin.package_bytes);assert.equal(hash(pack),pin.package_sha256);
function context(){
    const c=vm.createContext({Uint8Array,Uint16Array,ArrayBuffer,DataView,WebAssembly,crypto,performance,Error,Number,String,Math,Promise});
    return vm.runInContext(script.slice(0,script.indexOf("const manifest="))+"\n({installPackage,bootInstalled})",c);
}
const installer=context();
await assert.rejects(installer.bootInstalled(idb,pin),/not installed/);
assert.equal((await idb.databases()).length,0);
for(const offset of [0,8,8+pin.burner_bytes,8+pin.burner_bytes+pin.raith_bytes]){
    const bad=pack.slice();bad[offset]^=1;
    await assert.rejects(installer.installPackage(idb,pin,bad));
}
assert.equal((await idb.databases()).length,0);
await installer.installPackage(idb,pin,pack);
const e=await context().bootInstalled(idb,pin);
function draw(){
    e.frame();
    assert.deepEqual(Buffer.from(e.pixels()),Buffer.from(e.applicationPixels()));
    return hash(e.pixels());
}
const menu=draw();
assert.notEqual(e.pixels()[(116*800+24)*2]+e.pixels()[(116*800+24)*2+1],0);
assert.equal(draw(),menu);
e.pointer(0,96,190,true);
const hello=draw();assert.notEqual(hello,menu);
let white=0;
for(let y=180;y<280;y++)for(let x=90;x<700;x++){
    const i=2*(y*800+x);if(e.pixels()[i]===255&&e.pixels()[i+1]===255)white++;
}
assert.ok(white>100);
e.pointer(0,100,420,true);assert.equal(draw(),hello);
e.pointer(0,100,420,false);assert.equal(draw(),hello);
e.pointer(0,100,420,true);assert.equal(draw(),menu);
e.pointer(0,100,420,false);assert.equal(draw(),menu);
console.log("ATUM -> RAITH -> Arcade WASM PASS", {menu,hello,white});
const again=await context().bootInstalled(idb,pin);again.frame();assert.equal(hash(again.pixels()),menu);
console.log("Independent context, persistent boot, exact framebuffer, navigation, corrupt packages PASS");
