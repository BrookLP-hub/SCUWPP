#!/usr/bin/env bash
# spike1/scripts/build-linux.sh - full cross-build of the Spike 1 MSIX.
#
#   build-linux.sh <repo-root> <out-dir>
#
# Steps: javac (JDK >= 25) -> build native with uwp-crossbuild (+ws2_32) ->
# assemble layout (manifest, winmd, assets, Java class, Corretto runtime) ->
# openappx pack + sign. Everything Windows-specific runs under Wine;
# nothing touches a Windows machine.
#
# CRT: /MT (static) is passed through to clang-cl. The AppContainer resolves
# only the *_app store CRT set; a /MD build imports desktop MSVCP140.dll /
# VCRUNTIME140.dll and pe-import-audit rejects it (uwp-crossbuild gotcha n°19,
# observed 0x80270300 on Xbox OS 26100.8866). Static CRT needs no framework
# package dependency on the console.
#
# Signing: preferred is the SCUWPP_PFX Actions secret (base64) decoded by CI
# into $RUNNER_TEMP and passed as SCUWPP_PFX_PATH. Fallback is the committed
# certs/SCUWPP-dev.pfx (a throwaway self-signed dev cert, password "dev" - but
# it should still move to the secret; see TODO in the workflow).
set -euo pipefail

REPO="${1:?repo root}"
OUT="${2:?out dir}"
SPIKE="$REPO/spike1"
UCB_DIR="${UCB_DIR:-$HOME/.cache/uwp-crossbuild/uwp-crossbuild}"
XWIN_CACHE="${XWIN_CACHE:-$HOME/.cache/uwp-crossbuild/xwin}"
WORK="$OUT.work"
SDK_ROOT="${UWP_SDK_ROOT:-$HOME/.cache/uwp-crossbuild/sdk}"

export PATH="$HOME/.local/bin:$PATH"

mkdir -p "$OUT" "$WORK"

# ---------------------------------------------------------------------------
# 1. Java workload: compiled once with any JDK >= 25, the .class is portable
# ---------------------------------------------------------------------------
if ! command -v javac >/dev/null; then
    echo "error: javac (JDK >= 25) is required" >&2
    exit 1
fi
javac --release 25 -d "$WORK/app" "$SPIKE/java/spike/JitTest.java"

# ---------------------------------------------------------------------------
# 2. Corretto 25 Windows runtime: copy from the JDK zip, no jlink needed for
#    the spike (bin + lib + conf only; jmods/include/src dropped).
#    Corretto bundles msvcp140/vcruntime140* in bin/, which is exactly what
#    jvm.dll needs inside the AppContainer.
# ---------------------------------------------------------------------------
JDK_ZIP="$WORK/corretto-win.zip"
if [ ! -f "$JDK_ZIP" ]; then
    curl -kLs -o "$JDK_ZIP" \
        "https://corretto.aws/downloads/resources/25.0.0.36.2/amazon-corretto-25.0.0.36.2-windows-x64-jdk.zip"
fi
if [ ! -d "$WORK/jdk" ]; then
    unzip -q -o "$JDK_ZIP" -d "$WORK/jdk"
fi
JDK_DIR=$(find "$WORK/jdk" -maxdepth 1 -mindepth 1 -type d | head -1)
[ -n "$JDK_DIR" ] || { echo "corretto zip layout unexpected" >&2; exit 1; }

# ---------------------------------------------------------------------------
# 3. Native build: drive uwp-crossbuild's lower-level scripts directly, one
#    --link-arg more than build-app.sh allows (ws2_32 for the log listener).
#    This is build-app.sh's sequence, inlined and adjusted - keep it in sync.
#    /MT goes in the trailing clang-cl args so it reaches every TU and the PCH.
# ---------------------------------------------------------------------------
NAME=SCUWPP
GEN="$WORK/gen"
rm -rf "$GEN"
"$UCB_DIR/scripts/gen-projection.sh" --idl "$SPIKE/app.idl" --name "$NAME" --out "$GEN" >/dev/null

# prepare_layout equivalents
rm -rf "$OUT"
mkdir -p "$OUT"
[ ! -e "$OUT/$NAME.exe" ] || rm "$OUT/$NAME.exe"

SOURCES=("$SPIKE/App.cpp" "$SPIKE/Logger.cpp" "$SPIKE/JvmHost.cpp" "$SPIKE/module.cpp")
UWP_OBJ_DIR="$WORK/obj" \
    "$UCB_DIR/scripts/build.sh" --uwp --pch "$SPIKE/pch.h" \
    --out "$OUT/$NAME.exe" \
    --link-arg ws2_32.lib \
    "${SOURCES[@]}" -- /MT /I"$GEN" /I"$SPIKE" /I"$SPIKE/jni"

"$UCB_DIR/scripts/pe-import-audit.sh" --allow-kernel32 "$OUT/$NAME.exe"

# ---------------------------------------------------------------------------
# 4. Layout: manifest, winmd, assets, Java class, Corretto runtime
# ---------------------------------------------------------------------------
cp "$SPIKE/AppxManifest.xml" "$OUT/"
cp "$GEN/$NAME.winmd" "$OUT/"
cp -r "$SPIKE/Assets" "$OUT/"
mkdir -p "$OUT/app"
cp -r "$WORK/app/." "$OUT/app/"

mkdir -p "$OUT/jre"
for d in bin lib conf; do
    cp -r "$JDK_DIR/$d" "$OUT/jre/"
done

echo "layout assembled: $OUT"
ls -la "$OUT"

# ---------------------------------------------------------------------------
# 5. Pack + sign with openappx
# ---------------------------------------------------------------------------
PFX="${SCUWPP_PFX_PATH:-$REPO/certs/SCUWPP-dev.pfx}"
[ -f "$PFX" ] || { echo "error: no signing cert at $PFX (set SCUWPP_PFX_PATH or commit certs/SCUWPP-dev.pfx)" >&2; exit 1; }
openappx pack --root "$OUT" --out "$OUT/../SCUWPP-Spike1.msix"
openappx sign --package "$OUT/../SCUWPP-Spike1.msix" --pfx "$PFX" --password dev
echo "signed: $OUT/../SCUWPP-Spike1.msix"
