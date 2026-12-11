"""Serve the verified CI distribution with an explicit one-click iPad installer."""
import base64
import hashlib
import http.server
import json
import os
import pathlib
import urllib.request


def ipad_page(page, package):
    """Only adapt the local iPad page; the LLM launcher remains unchanged."""
    marker = '<div id="repair" hidden style="padding:10px">'
    end = 'action(false);\n</script>'
    if page.count(marker) != 1 or page.count(end) != 1:
        raise RuntimeError('Unexpected CI launcher format; cannot add iPad installer')
    page = page.replace(marker, marker + '''
<p><button id="install-local" style="padding:16px 24px;font-size:18px;background:#ffdc00;color:#111;border:0;border-radius:8px">Install &amp; play</button></p>
<p>The verified package is already included on this local page. No download or file selection is needed.</p>
''')
    payload = base64.b64encode(package).decode('ascii')
    handler = '''
const localPackage64 = "''' + payload + '''";
$("install-local").onclick=async()=>{
    if(busy)return;
    busy=true;
    for(const n of ["boot","file","install-local"])$(n).disabled=true;
    try{
        report("Installing verified local package...");
        const bytes=Uint8Array.from(atob(localPackage64),c=>c.charCodeAt(0));
        await installPackage(indexedDB,manifest,bytes);
        await start();
    }catch(e){$("repair").hidden=false;report("FAIL · "+e.message)}
    finally{
        busy=false;
        for(const n of ["boot","file","install-local"])$(n).disabled=false;
    }
};
action(false);
</script>'''
    return page.replace(end, handler)


class LocalHandler(http.server.SimpleHTTPRequestHandler):
    def end_headers(self):
        self.send_header('Cache-Control', 'no-store')
        super().end_headers()


def main():
    root=pathlib.Path(__file__).resolve().parents[1]
    dist=root/'build-ipad'
    dist.mkdir(exist_ok=True)
    base='https://raw.githubusercontent.com/vincentteuben/arcade/atum-dist/'
    def get(name):
        with urllib.request.urlopen(base+name,timeout=60) as response:
            return response.read()
    delivery=json.loads(get('delivery.json'))
    for name,key in [('installed.html','installed_sha256'),('arcade.atum','package_sha256')]:
        data=get(name)
        if hashlib.sha256(data).hexdigest()!=delivery[key]:
            raise RuntimeError('Distribution checksum mismatch: '+name)
        (dist/name).write_bytes(data)
    page=ipad_page((dist/'installed.html').read_text(encoding='utf-8'),(dist/'arcade.atum').read_bytes())
    (dist/'index.html').write_text(page,encoding='utf-8')
    print('ATUM / RAITH / ARCADE: http://localhost:8080 | source '+delivery['source'],flush=True)
    print('First use: tap Install & play. No file picker needed.',flush=True)
    os.chdir(dist)
    http.server.ThreadingHTTPServer(('127.0.0.1',8080),LocalHandler).serve_forever()


if __name__ == '__main__':
    main()
