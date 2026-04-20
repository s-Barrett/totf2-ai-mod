#!/bin/bash
set -e

# TOTF2 AI Mod - Build & Deploy Script
# Builds the mod, injects into APK, signs, and optionally deploys to Quest

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
NDK_CLANG="${ANDROID_NDK:-/opt/android-ndk}/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android29-clang++"
KEYSTORE="$SCRIPT_DIR/debug.keystore"
KEYSTORE_PASS="android"
KEY_ALIAS="debug"
APK_IN="$SCRIPT_DIR/base.apk"
OBB_IN=""
MOD_SRC="$SCRIPT_DIR/libmain_wrapper.cpp"
MOD_OUT="$SCRIPT_DIR/build/libmain.so"
APK_OUT="$SCRIPT_DIR/build/totf2-modded.apk"

# Find OBB
for f in "$SCRIPT_DIR"/*.obb; do
    [ -f "$f" ] && OBB_IN="$f" && break
done

usage() {
    echo "TOTF2 AI Mod Builder"
    echo ""
    echo "Usage: $0 [command]"
    echo ""
    echo "Commands:"
    echo "  build     Compile the mod and create signed APK"
    echo "  deploy    Build + install to connected Quest"
    echo "  install   Install pre-built APK to Quest (no compile)"
    echo ""
    echo "Requirements:"
    echo "  - Android NDK (set ANDROID_NDK or install to /opt/android-ndk)"
    echo "  - Android SDK build-tools (zipalign, apksigner)"
    echo "  - adb (for deploy/install)"
    echo "  - Place the original TOTF2 APK as 'base.apk' in this directory"
    echo "  - Place the OBB file (main.*.obb) in this directory"
    exit 1
}

check_deps() {
    if [ ! -f "$NDK_CLANG" ]; then
        echo "ERROR: Android NDK not found at $NDK_CLANG"
        echo "Install with: yay -S android-ndk"
        echo "Or set ANDROID_NDK=/path/to/ndk"
        exit 1
    fi
    if ! command -v zipalign &>/dev/null; then
        echo "ERROR: zipalign not found. Install android-sdk-build-tools"
        exit 1
    fi
    if ! command -v apksigner &>/dev/null; then
        echo "ERROR: apksigner not found. Install android-sdk-build-tools"
        exit 1
    fi
    if [ ! -f "$APK_IN" ]; then
        echo "ERROR: base.apk not found in $SCRIPT_DIR"
        echo ""
        echo "Get it from your Quest:"
        echo "  adb shell pm path com.HalfbrickStudios.TheThrilloftheFight2"
        echo "  adb pull <path> base.apk"
        exit 1
    fi
}

generate_keystore() {
    if [ ! -f "$KEYSTORE" ]; then
        echo "Generating debug keystore..."
        keytool -genkeypair -keystore "$KEYSTORE" -alias "$KEY_ALIAS" \
            -keyalg RSA -keysize 2048 -validity 10000 \
            -storepass "$KEYSTORE_PASS" -keypass "$KEYSTORE_PASS" \
            -dname "CN=TOTF2Mod,O=Mod,C=US" 2>/dev/null
    fi
}

compile_mod() {
    echo "Compiling mod..."
    mkdir -p "$SCRIPT_DIR/build"
    "$NDK_CLANG" -shared -fPIC -o "$MOD_OUT" "$MOD_SRC" \
        -llog -ldl -std=c++17 -O2 -DANDROID -static-libstdc++
    echo "  Built: $MOD_OUT ($(wc -c < "$MOD_OUT") bytes)"
}

inject_apk() {
    echo "Injecting mod into APK..."
    python3 -c "
import zipfile, sys
with open('$MOD_OUT', 'rb') as f: mod = f.read()
with zipfile.ZipFile('$APK_IN') as zin, zipfile.ZipFile('$SCRIPT_DIR/build/modded_raw.apk', 'w') as zout:
    for item in zin.infolist():
        if item.filename.startswith('META-INF/'): continue
        zout.writestr(item, mod if item.filename == 'lib/arm64-v8a/libmain.so' else zin.read(item.filename))
"
    echo "  Aligning..."
    zipalign -f 4 "$SCRIPT_DIR/build/modded_raw.apk" "$APK_OUT"
    rm "$SCRIPT_DIR/build/modded_raw.apk"

    echo "  Signing..."
    generate_keystore
    apksigner sign --ks "$KEYSTORE" --ks-pass "pass:$KEYSTORE_PASS" \
        --key-pass "pass:$KEYSTORE_PASS" --ks-key-alias "$KEY_ALIAS" "$APK_OUT" 2>&1 | grep -v WARNING

    echo "  Output: $APK_OUT ($(du -h "$APK_OUT" | cut -f1))"
}

deploy_to_quest() {
    if ! command -v adb &>/dev/null; then
        echo "ERROR: adb not found. Install android-tools"
        exit 1
    fi
    if ! adb devices 2>/dev/null | grep -q "device$"; then
        echo "ERROR: No Quest connected. Plug in via USB and enable developer mode."
        exit 1
    fi

    echo "Uninstalling previous version..."
    adb uninstall com.HalfbrickStudios.TheThrilloftheFight2 2>/dev/null || true

    echo "Installing modded APK..."
    adb install "$APK_OUT"

    if [ -n "$OBB_IN" ]; then
        echo "Pushing OBB (this takes ~40 seconds)..."
        OBB_NAME=$(basename "$OBB_IN")
        adb shell rm -rf /sdcard/Android/obb/com.HalfbrickStudios.TheThrilloftheFight2
        adb shell mkdir -p /sdcard/Android/obb/com.HalfbrickStudios.TheThrilloftheFight2
        adb push "$OBB_IN" "/sdcard/Android/obb/com.HalfbrickStudios.TheThrilloftheFight2/$OBB_NAME"
    else
        echo "WARNING: No OBB file found. The game needs its OBB to run."
        echo "Place the OBB file in: $SCRIPT_DIR/"
    fi

    echo ""
    echo "Done! Launch Thrill of the Fight 2 on your Quest."
}

case "${1:-}" in
    build)
        check_deps
        compile_mod
        inject_apk
        echo ""
        echo "Build complete! To install on Quest: $0 install"
        ;;
    deploy)
        check_deps
        compile_mod
        inject_apk
        deploy_to_quest
        ;;
    install)
        if [ ! -f "$APK_OUT" ]; then
            echo "ERROR: No built APK found. Run '$0 build' first."
            exit 1
        fi
        deploy_to_quest
        ;;
    *)
        usage
        ;;
esac
