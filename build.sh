set -e
cmake -G Ninja -S . -B build "-DCMAKE_TOOLCHAIN_FILE=$(cat ndkpath.txt)/build/cmake/android.toolchain.cmake" \
    -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=24 -DANDROID_STL=c++_static -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build -- -k 0
qpm qmod manifest
python3 - <<'EOF'
import json, os, zipfile
mod = json.load(open("mod.json"))
files = ["mod.json", "cover.png"]
for name in mod.get("modFiles", []) + mod.get("lateModFiles", []) + mod.get("libraryFiles", []):
    files.append(next(p for p in (f"build/{name}", f"extern/libs/{name}") if os.path.exists(p)))
with zipfile.ZipFile("ImageFactory.qmod", "w", zipfile.ZIP_DEFLATED) as z:
    for f in files:
        z.write(f, os.path.basename(f))
EOF
