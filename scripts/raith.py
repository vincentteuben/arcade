Import("env")
import os
import subprocess

revision = "cf14e68f115d8d3f5ddd5e6767cfb7ee6c3490ca"
root = os.path.join(env.subst("$PROJECT_DIR"), ".pio", "arcade-deps")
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
