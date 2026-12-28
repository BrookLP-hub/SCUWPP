#!/usr/bin/env bash
# spike1/scripts/setup-toolchain.sh - install the uwp-crossbuild toolchain
# (Linux host; CI runs this on ubuntu-latest). Caches under ~/.cache/uwp-crossbuild.
set -euo pipefail

XWIN_CACHE="${XWIN_CACHE:-$HOME/.cache/uwp-crossbuild}"
UCB_DIR="${UCB_DIR:-$HOME/.cache/uwp-crossbuild/uwp-crossbuild}"

sudo="sudo"
[ "$(id -u)" = 0 ] && sudo=""

# --- OS packages -------------------------------------------------------------
# Deliberately NO wine32:i386 / multiarch: Wine 10's new-WoW64 mode runs the
# 32-bit SDK tools (sdksetup, 32-bit makepri) inside the single ~/.wine
# prefix. Installing wine32:i386 instead routes 32-bit processes to a separate
# ~/.wine32 prefix and sdksetup /layout dies there with exit 120 - observed.
if command -v apt-get >/dev/null; then
    $sudo apt-get update -qq
    $sudo apt-get install -y --no-install-recommends \
        wine wine64 winetricks clang lld llvm p7zip-full cabextract \
        curl python3 python3-pip unzip
fi

# --- winetricks + msxml6 (makepri needs it; 32-bit wine required) -------------
if ! command -v winetricks >/dev/null; then
    $sudo curl -kLs -o /usr/local/bin/winetricks \
        https://raw.githubusercontent.com/Winetricks/winetricks/master/src/winetricks
    $sudo chmod +x /usr/local/bin/winetricks
fi
# Pre-seed the winetricks cache from download.microsoft.com: winetricks'
# own first source (web.archive.org) is slow and its certificate sometimes
# fails verification behind proxies.
if [ ! -f "$HOME/.wine/drive_c/windows/system32/msxml6.dll" ]; then
    mkdir -p "$HOME/.cache/winetricks/msxml6"
    if [ ! -f "$HOME/.cache/winetricks/msxml6/msxml6-KB2957482-enu-amd64.exe" ]; then
        curl -kLs -o "$HOME/.cache/winetricks/msxml6/msxml6-KB2957482-enu-amd64.exe" \
            "https://download.microsoft.com/download/2/7/7/277681BE-4048-4A58-ABBA-259C465B1699/msxml6-KB2957482-enu-amd64.exe"
    fi
    winetricks -q msxml6 || echo "WARNING: msxml6 partial - watch makepri" >&2
fi

# --- xwin (SDK headers/libs; also pre-seeds the msxml6 download cache above) --
if ! command -v xwin >/dev/null; then
    if ! command -v cargo >/dev/null; then
        $sudo apt-get install -y -qq cargo
    fi
    cargo install xwin --locked
fi
xwin --accept-license --arch x86_64 --sdk-version 10.0.22621 \
    --cache-dir "$XWIN_CACHE/xwin-download" splat --output "$XWIN_CACHE/xwin"

# --- uwp-crossbuild ----------------------------------------------------------
if [ ! -d "$UCB_DIR" ]; then
    git clone --depth 1 https://github.com/gianlucamazza/uwp-crossbuild.git "$UCB_DIR"
fi
"$UCB_DIR/scripts/fix-header-case.sh" "$XWIN_CACHE/xwin/sdk/include/cppwinrt/winrt" --canonical

# --- SDK tools (midlrt, makepri, cppwinrt.exe; ~1.1 GB, cached) ----------------
"$UCB_DIR/scripts/fetch-sdk.sh"

# --- openappx (pack + sign + deploy, pure Python) ----------------------------
if ! command -v openappx >/dev/null; then
    pip3 install --user 'openappx[sign]'
fi

echo "toolchain ready"
