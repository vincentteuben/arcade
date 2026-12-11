import hashlib,json,pathlib,subprocess,sys
out=pathlib.Path(sys.argv[1])
dist=out/'dist'
dist.mkdir(exist_ok=True)
sha=lambda b:hashlib.sha256(b).hexdigest()
app=(out/'application.wasm').read_bytes()
burner=(out/'atum/burner.wasm').read_bytes()
raith=(out/'raith/raith.img').read_bytes()
assert len(app)<1024*1024-65536 and len(raith)<65536-256
package=b'ATUMPKG1'+burner+raith+app
pin={'source':subprocess.check_output(['git','rev-parse','HEAD'],text=True).strip()}
for label,data in [('burner',burner),('raith',raith),('app',app),('package',package)]:
    pin[label+'_bytes']=len(data)
    pin[label+'_sha256']=sha(data)
atum=(out/'deps/atum/web/burner.js').read_text()
bridge=atum[atum.index('function atumBootloader('):]
page=pathlib.Path('web/installed.html').read_text()
page=page.replace('__ATUM_BOOT__',bridge).replace('__CORE__',pathlib.Path('web/runtime.js').read_text()).replace('__STORAGE__',pathlib.Path('web/storage.js').read_text()).replace('__PIN__',json.dumps(pin,separators=(',',':')))
assert '__ATUM_BOOT__' not in page and '__PIN__' not in page
(dist/'installed.html').write_bytes(page.encode())
(dist/'arcade.atum').write_bytes(package)
(dist/'manifest.json').write_text(json.dumps(pin,indent=2)+'\n')
(dist/'delivery.json').write_text(json.dumps({'source':pin['source'],'installed_sha256':sha(page.encode()),'package_sha256':sha(package)},indent=2)+'\n')
(dist/'README.md').write_text('# Arcade / ATUM distribution\n\nInstall arcade.atum explicitly with installed.html. Normal boot is read-only. Same C++ launcher and Hello World as native.\n')
print('Arcade package',len(package),'bytes; launcher',len(page.encode()),'bytes')
