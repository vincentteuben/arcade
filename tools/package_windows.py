"""Collect the native runner and its MinGW/SDL runtime dependencies."""
import pathlib, re, shutil, subprocess, sys
exe=pathlib.Path(sys.argv[1])
image=pathlib.Path(sys.argv[2])
bin_dir=pathlib.Path(sys.argv[3])
out=pathlib.Path(sys.argv[4])
out.mkdir(parents=True,exist_ok=True)
shutil.copy2(exe,out/'arcade.exe')
shutil.copy2(image,out/'raith.img')
queue=[out/'arcade.exe']
seen=set()
while queue:
    p=queue.pop()
    imports=subprocess.check_output(['objdump','-p',str(p)],text=True)
    for name in re.findall(r'DLL Name:\s*(\S+)',imports):
        if name.lower() in seen: continue
        seen.add(name.lower())
        dll=bin_dir/name
        if dll.is_file():
            shutil.copy2(dll,out/name);queue.append(out/name)
(out/'START-ARCADE.cmd').write_text('@echo off\ncd /d "%~dp0"\narcade.exe\nif errorlevel 1 pause\n',encoding='ascii')
assert any(p.name.lower()=='sdl3.dll' for p in out.iterdir()), 'SDL3 runtime missing'
