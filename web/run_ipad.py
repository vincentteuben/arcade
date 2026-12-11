"""Retrieve only the published CI distribution and serve locally."""
import hashlib,http.server,json,os,pathlib,sys,urllib.request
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
(dist/'index.html').write_bytes((dist/'installed.html').read_bytes())
print('ATUM / RAITH / ARCADE: http://localhost:8080 | source '+delivery['source'],flush=True)
os.chdir(dist)
http.server.ThreadingHTTPServer(('127.0.0.1',8080),http.server.SimpleHTTPRequestHandler).serve_forever()
