#!/usr/bin/env bash
# spike1/scripts/setup-toolchain.sh - install the uwp-crossbuild toolchain
# (Linux host; CI runs this on ubuntu-latest). Caches under ~/.cache/uwp-crossbuild.
#
# Wine is pinned to 11.14 from WineHQ (not Ubuntu's repack): uwp-crossbuild
# verifies against 11.14, and Ubuntu 26.04 ships Wine 10.0 whose new-WoW64
# setupapi dies on the SDK web installer (setupapi:do_file_copyW Unsupported
# style(s) 0x10, exit 120 during sdksetup.exe /layout - observed on CI).
# WineHQ's resolute build is amd64-only; 32-bit SDK tools run via new-WoW64
# in the single ~/.wine prefix. Wine 11.15+ dropped the PE32 loader entirely
# (uwp-crossbuild issue #11), so 11.14 is the ceiling.
set -euo pipefail

XWIN_CACHE="${XWIN_CACHE:-$HOME/.cache/uwp-crossbuild}"
UCB_DIR="${UCB_DIR:-$HOME/.cache/uwp-crossbuild/uwp-crossbuild}"
XWIN_VERSION="0.9.0"
WINE_VERSION="11.14~resolute-1"

sudo="sudo"
[ "$(id -u)" = 0 ] && sudo=""

# --- OS packages (no Wine from Ubuntu; WineHQ pinned below) -------------------
if command -v apt-get >/dev/null; then
    $sudo apt-get update -qq
    $sudo apt-get install -y --no-install-recommends \
        clang lld llvm p7zip-full cabextract \
        curl python3 python3-pip unzip cmake git \
        gnupg ca-certificates
fi

# --- Wine 11.14 from WineHQ (pinned; Ubuntu's Wine 10.0 breaks sdksetup) ------
if ! command -v wine >/dev/null || ! wine --version 2>/dev/null | grep -q "11.14"; then
    . /etc/os-release
    codename="${UBUNTU_CODENAME:-resolute}"
    echo "--- WineHQ repo for $codename, pinning wine-devel $WINE_VERSION"
    $sudo mkdir -p /etc/apt/keyrings
    curl -kLs "https://dl.winehq.org/winehq.key" \
        | $sudo gpg --dearmor -o /etc/apt/keyrings/winehq-archive-keyring.gpg
    echo "deb [signed-by=/etc/apt/keyrings/winehq-archive-keyring.gpg] https://dl.winehq.org/wine-builds/ubuntu/ $codename main" \
        | $sudo tee /etc/apt/sources.list.d/winehq.list >/dev/null
    $sudo apt-get update -qq
    # winehq-devel meta pulls wine-devel (+amd64); i386 is not published for
    # resolute - new-WoW64 handles 32-bit inside the single prefix.
    $sudo apt-get install -y --no-install-recommends \
        "wine-devel=$WINE_VERSION" \
        "wine-devel-amd64=$WINE_VERSION" \
        winehq-devel 2>/dev/null || \
    $sudo apt-get install -y --no-install-recommends \
        "wine-devel=$WINE_VERSION" \
        "wine-devel-amd64=$WINE_VERSION"
    # WineHQ binaries land in /opt/wine-devel/bin; symlink into /usr/local/bin.
    for f in /opt/wine-devel/bin/*; do
        $sudo ln -sf "$f" "/usr/local/bin/$(basename "$f")"
    done
fi
wine --version

# --- winetricks + msxml6 (makepri needs it) -----------------------------------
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

# --- xwin (pre-built binary; SDK headers/libs/CRT) ----------------------------
if ! command -v xwin >/dev/null; then
    curl -sSL --fail \
        "https://github.com/Jake-Shadle/xwin/releases/download/${XWIN_VERSION}/xwin-${XWIN_VERSION}-x86_64-unknown-linux-musl.tar.gz" \
        | $sudo tar xz -C /usr/local/bin --strip-components=1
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

# --- native cppwinrt (deterministic; avoids Wine PE32 issues entirely) --------
"$UCB_DIR/scripts/fetch-cppwinrt-native.sh" || \
    echo "WARNING: native cppwinrt build failed; falling back to cppwinrt.exe under Wine" >&2

# --- openappx (pack + sign + deploy, pure Python) ----------------------------
if ! command -v openappx >/dev/null; then
    pip3 install --user 'openappx[sign]'
fi

echo "toolchain ready"
