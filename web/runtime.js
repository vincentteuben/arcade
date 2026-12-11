// Browser application adapter. ATUM is generic and RAITH is a separate module.
const RAITH_ADDRESS=256, APP_ADDRESS=65536, W=800,H=480,N=W*H,KW=1280,KH=720,KN=KW*KH;
async function sha256(bytes){
    if(!globalThis.crypto?.subtle)throw Error("SHA-256 unavailable in this host");
    return Array.from(new Uint8Array(await crypto.subtle.digest("SHA-256",bytes)),x=>x.toString(16).padStart(2,"0")).join("");
}
async function verify(bytes,size,hash,label){
    if(bytes.length!==size||await sha256(bytes)!==hash)throw Error(label+" integrity check failed");
}
function bootApplication(bytes){
    const mod=new WebAssembly.Module(bytes);
    let e;
    const dv=()=>new DataView(e.memory.buffer);
    const wasi={
        proc_exit:code=>{throw Error("WASM exit "+code)},
        fd_write:(fd,iov,n,written)=>{let total=0;const v=dv();for(let i=0;i<n;i++)total+=v.getUint32(iov+i*8+4,true);v.setUint32(written,total,true);return 0},
        fd_close:()=>8,fd_seek:()=>8,fd_read:()=>8,fd_fdstat_get:()=>8,
        environ_sizes_get:(a,b)=>{dv().setUint32(a,0,true);dv().setUint32(b,0,true);return 0},
        environ_get:()=>0,args_sizes_get:(a,b)=>{dv().setUint32(a,0,true);dv().setUint32(b,0,true);return 0},args_get:()=>0,
        clock_time_get:(id,precision,p)=>{dv().setBigUint64(p,BigInt(Math.floor(performance.now()*1e6)),true);return 0}
    };
    const env={emscripten_notify_memory_growth:()=>{},emscripten_resize_heap:()=>0,abort:()=>{throw Error("WASM abort")}};
    const imports={wasi_snapshot_preview1:wasi,env};
    for(const i of WebAssembly.Module.imports(mod))
        if(i.kind!=="function"||typeof imports[i.module]?.[i.name]!=="function")
            throw Error("Unsupported application import "+i.module+"."+i.name);
    e=new WebAssembly.Instance(mod,imports).exports;
    for(const n of ["arcade_width","arcade_height","arcade_pixels","arcade_init","arcade_frame","arcade_pointer","arcade_reset","_initialize"])
        if(typeof e[n]!=="function")throw Error("Missing application export "+n);
    if(!(e.memory instanceof WebAssembly.Memory))throw Error("Missing application memory");
    e._initialize();
    if(e.arcade_width()!==W||e.arcade_height()!==H||e.arcade_init()!==0)throw Error("Arcade init failed");
    return e;
}
async function bootStoredArcade(store,burner,manifest){
    await verify(burner,manifest.burner_bytes,manifest.burner_sha256,"ATUM");
    if(!store.capacity()||RAITH_ADDRESS+manifest.raith_bytes>APP_ADDRESS||APP_ADDRESS+manifest.app_bytes>store.capacity())throw Error("Invalid persistent address space");
    function read(address,size){
        const bytes=new Uint8Array(size);
        for(let i=0;i<size;i++){const value=store.read(address+i);if(value<0)throw Error("Persistent read failed");bytes[i]=value}
        return bytes;
    }
    const savedRaith=read(RAITH_ADDRESS,manifest.raith_bytes),savedApp=read(APP_ADDRESS,manifest.app_bytes);
    await verify(savedRaith,manifest.raith_bytes,manifest.raith_sha256,"Stored RAITH");
    await verify(savedApp,manifest.app_bytes,manifest.app_sha256,"Stored Arcade");
    let instance,app=null;
    const invoke=bytes=>{
        const mod=new WebAssembly.Module(bytes),imports=WebAssembly.Module.imports(mod);
        if(imports.length!==1||imports[0].module!=="raith"||imports[0].name!=="render"||imports[0].kind!=="function")throw Error("Unexpected RAITH imports");
        instance=new WebAssembly.Instance(mod,{raith:{render:(seconds,ptr,count)=>{
            if(count!==KN)return 1;
            if(!app)app=bootApplication(savedApp);
            if(app.arcade_frame()!==0)return 1;
            const source=new Uint8Array(app.memory.buffer,app.arcade_pixels(),N*2);
            const dst=new Uint16Array(instance.exports.memory.buffer,ptr,count);
            dst.fill(0);
            for(let y=0;y<H;y++)for(let x=0;x<W;x++){
                const i=y*W+x;
                dst[y*KW+x]=source[2*i]*256+source[2*i+1];
            }
            return 0;
        }}});
        const e=instance.exports;
        for(const n of ["kernel","raith_frame","raith_width","raith_height","raith_pixels"])
            if(typeof e[n]!=="function")throw Error("Missing RAITH export "+n);
        if(e.raith_width()!==KW||e.raith_height()!==KH)throw Error("RAITH resolution mismatch");
        return {result:e.kernel(),instance};
    };
    const loader=atumBootloader(burner,store,invoke),boot=loader.boot(RAITH_ADDRESS);
    if(!boot||boot.result!==0)throw Error("ATUM CRC / RAITH boot failed");
    const e=boot.instance.exports, cropped=new Uint8Array(N*2);
    return {
        frame(t=0){
            if(e.raith_frame(t)!==0)throw Error("RAITH frame failed");
            const source=new Uint8Array(e.memory.buffer,e.raith_pixels(),KN*2);
            for(let y=0;y<H;y++)cropped.set(source.subarray(y*KW*2,(y*KW+W)*2),y*W*2);
        },
        pixels:()=>cropped,
        pointer(id,x,y,down){if(app)app.arcade_pointer(id,x,y,down?1:0)},
        reset(){if(app)app.arcade_reset()},
        applicationPixels:()=>new Uint8Array(app.memory.buffer,app.arcade_pixels(),N*2)
    };
}
