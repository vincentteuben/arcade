Import("env")
import os
import subprocess

crowpanel = env.subst("$PIOENV") == "crowpanel"
revision = ("363ba67931a6d73a2fa74a786148957aefe8af32" if crowpanel else
            "cf14e68f115d8d3f5ddd5e6767cfb7ee6c3490ca")
root = os.path.join(env.subst("$PROJECT_DIR"), ".pio",
                    "arcade-crowpanel-deps" if crowpanel else "arcade-deps")
raith = os.path.join(root, "raith")
if not os.path.isdir(os.path.join(raith, ".git")):
    os.makedirs(root, exist_ok=True)
    subprocess.check_call(["git", "clone", "https://github.com/vincentteuben/raith.git", raith])
try:
    subprocess.check_call(["git", "-C", raith, "cat-file", "-e", revision + "^{commit}"],
                          stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
except subprocess.CalledProcessError:
    subprocess.check_call(["git", "-C", raith, "fetch", "origin", revision])
if subprocess.check_output(["git", "-C", raith, "rev-parse", "HEAD"], text=True).strip() != revision:
    subprocess.check_call(["git", "-C", raith, "checkout", "--detach", revision])
env.Append(CPPPATH=[root, os.path.join(raith, "include")])
# Reuse the pinned engine's own dependency setup, with this project's build cache.
for name in ("contracts.py", "game_deps.py"):
    env.SConscript(os.path.join(raith, "scripts", name), exports={"env": env})

if env.subst("$PIOENV") == "linux":
    import sys
    atum = os.path.join(root, "atum")
    atum_revision = "d2ada88328e58b2dc6575d9a066e4eb950cc0cc9"
    if not os.path.isdir(os.path.join(atum, ".git")):
        subprocess.check_call(["git", "clone", "https://github.com/vincentteuben/atum.git", atum])
    try:
        subprocess.check_call(["git", "-C", atum, "cat-file", "-e", atum_revision + "^{commit}"],
                              stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    except subprocess.CalledProcessError:
        subprocess.check_call(["git", "-C", atum, "fetch", "origin", atum_revision])
    if subprocess.check_output(["git", "-C", atum, "rev-parse", "HEAD"], text=True).strip() != atum_revision:
        subprocess.check_call(["git", "-C", atum, "checkout", "--detach", atum_revision])
    env.Append(CPPPATH=[os.path.join(atum, "include")])
    subprocess.check_call([sys.executable, os.path.join(raith, "kernel", "build_native.py"),
                           os.path.join(env.subst("$BUILD_DIR"), "raith.img")])

if crowpanel:
    # Run the accepted upstream Xtensa image builder unchanged. Its PROJECT_DIR
    # identifies the RAITH kernel source checkout, not the Arcade application.
    # Preserve the real Arcade build directory and restore SCons variables.
    old_project = env["PROJECT_DIR"]
    old_build = env["BUILD_DIR"]
    build = os.path.abspath(env.subst("$BUILD_DIR"))
    try:
        env.Replace(PROJECT_DIR=raith, BUILD_DIR=build)
        env.SConscript(os.path.join(raith, "scripts", "crowpanel_raith.py"),
                       exports={"env": env})
    finally:
        env.Replace(PROJECT_DIR=old_project, BUILD_DIR=old_build)
