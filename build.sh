#!/bin/bash
set -e
cd "$(dirname "$0")"

if [ -z "${ANDROID_NDK:-}" ] && [ -f "$HOME/.bashrc" ]; then
  # shellcheck disable=SC1091
  source "$HOME/.bashrc"
fi
if [ -z "${ANDROID_NDK:-}" ]; then
  for cand in "$HOME/android-ndk-r27" "$HOME"/android-ndk-*; do
    if [ -d "$cand/sources/android/native_app_glue" ]; then
      ANDROID_NDK="$cand"
      break
    fi
  done
fi
: "${ANDROID_NDK:?ANDROID_NDK nahi mila (ANDROID_NDK env ya $HOME/android-ndk-* set karo)}"
[ -d "$ANDROID_NDK/sources/android/native_app_glue" ] || { echo "Invalid ANDROID_NDK: $ANDROID_NDK"; exit 1; }

HOST_ARCH="$(uname -m)"
TC_ARM64="$ANDROID_NDK/toolchains/llvm/prebuilt/linux-arm64"
TC_X86="$ANDROID_NDK/toolchains/llvm/prebuilt/linux-x86_64"
SYSROOT_ARGS=()
CXX_LINK_ARGS=()
CXX_EXTRA_LIBS=()

if [ -x "$TC_ARM64/bin/clang++" ]; then
  CC="$TC_ARM64/bin/clang"
  CXX="$TC_ARM64/bin/clang++"
  CXX_LINK_ARGS=(-static-libstdc++)
elif [ "$HOST_ARCH" = "x86_64" ] && [ -x "$TC_X86/bin/clang++" ]; then
  CC="$TC_X86/bin/clang"
  CXX="$TC_X86/bin/clang++"
  CXX_LINK_ARGS=(-static-libstdc++)
elif [ -d "$TC_X86/sysroot" ] && command -v clang >/dev/null 2>&1 && command -v clang++ >/dev/null 2>&1; then
  SYSROOT="$TC_X86/sysroot"
  CC="clang"
  CXX="clang++"
  SYSROOT_ARGS=("--sysroot=$SYSROOT")
  NDK_LIBCXX="$SYSROOT/usr/lib/aarch64-linux-android"
  NDK_UNWIND_A="$(find "$TC_X86/lib/clang" -path '*/aarch64/libunwind.a' 2>/dev/null | head -n 1)"
  [ -n "$NDK_UNWIND_A" ] || { echo "NDK libunwind.a nahi mila: $TC_X86/lib/clang"; exit 1; }
  CXX_LINK_ARGS=(-nostdlib++ -L"$(dirname "$NDK_UNWIND_A")")
  CXX_EXTRA_LIBS=("$NDK_LIBCXX/libc++_static.a" "$NDK_LIBCXX/libc++abi.a")
else
  echo "Compatible clang/clang++ toolchain nahi mila (ANDROID_NDK=$ANDROID_NDK, arch=$HOST_ARCH)"
  exit 1
fi

TARGET="--target=aarch64-linux-android24"
SRC="app/src/main/cpp"
GLUE="$ANDROID_NDK/sources/android/native_app_glue"
ANDROID_JAR="${ANDROID_JAR:-}"
if [ -z "$ANDROID_JAR" ] || [ ! -f "$ANDROID_JAR" ]; then
  for jar in "$PREFIX/share/java/android.jar" "$PREFIX/share/aapt/android.jar"; do
    if [ -f "$jar" ]; then
      ANDROID_JAR="$jar"
      break
    fi
  done
fi
[ -n "$ANDROID_JAR" ] && [ -f "$ANDROID_JAR" ] || { echo "android.jar nahi mila ($PREFIX/share/java ya $PREFIX/share/aapt)"; exit 1; }
OUT="build"
NAME="CDP"
KS="$HOME/cdp.keystore"

[ -f "$SRC/main.cpp" ] || { echo "main.cpp nahi mila: $SRC"; exit 1; }

rm -rf "$OUT"
mkdir -p "$OUT/obj" "$OUT/apk/lib/arm64-v8a"

echo "[1/4] Compile"
$CC $TARGET "${SYSROOT_ARGS[@]}" -fPIC -O2 -I"$GLUE" -c "$GLUE/android_native_app_glue.c" -o "$OUT/obj/glue.o"
for f in "$SRC"/*.cpp; do
  n=$(basename "$f" .cpp)
  echo "  $n.cpp"
  $CXX $TARGET "${SYSROOT_ARGS[@]}" -std=c++17 -O2 -fPIC -Wall -I"$GLUE" -I"$SRC" -c "$f" -o "$OUT/obj/$n.o"
done

echo "[2/4] Link"
$CXX $TARGET "${SYSROOT_ARGS[@]}" -shared "${CXX_LINK_ARGS[@]}" -Wl,-u,ANativeActivity_onCreate -Wl,--threads=1 \
  -o "$OUT/apk/lib/arm64-v8a/libcdp.so" "$OUT"/obj/*.o \
  "${CXX_EXTRA_LIBS[@]}" -llog -landroid -lEGL -lGLESv3 -lm

./scripts/bump-version.sh --force
VERSION_CODE=$(sed -n 's/^VERSION_CODE=//p' version.properties 2>/dev/null | tr -d '[:space:]')
VERSION_NAME=$(sed -n 's/^VERSION_NAME=//p' version.properties 2>/dev/null | tr -d '[:space:]')
VERSION_CODE=${VERSION_CODE:-1}
VERSION_NAME=${VERSION_NAME:-2.1}
echo "Version: $VERSION_NAME (code $VERSION_CODE)"

echo "[3/4] Package"
cat > "$OUT/AndroidManifest.xml" <<EOF
<?xml version="1.0" encoding="utf-8"?>
<manifest xmlns:android="http://schemas.android.com/apk/res/android"
    package="com.cdp.game"
    android:versionCode="$VERSION_CODE"
    android:versionName="$VERSION_NAME">
    <uses-sdk android:minSdkVersion="24" android:targetSdkVersion="28"/>
    <uses-feature android:glEsVersion="0x00030000" android:required="true"/>
    <application
        android:label="CDP"
        android:hasCode="false"
        android:allowBackup="false"
        android:theme="@android:style/Theme.NoTitleBar.Fullscreen">
        <activity
            android:name="android.app.NativeActivity"
            android:screenOrientation="sensorLandscape"
            android:configChanges="orientation|keyboardHidden|screenSize|screenLayout">
            <meta-data android:name="android.app.lib_name" android:value="cdp"/>
            <intent-filter>
                <action android:name="android.intent.action.MAIN"/>
                <category android:name="android.intent.category.LAUNCHER"/>
            </intent-filter>
        </activity>
    </application>
</manifest>
EOF
aapt package -f -M "$OUT/AndroidManifest.xml" -I "$ANDROID_JAR" -F "$OUT/unsigned.apk"
(cd "$OUT/apk" && aapt add ../unsigned.apk lib/arm64-v8a/libcdp.so)

echo "[4/4] Sign"
if command -v zipalign >/dev/null 2>&1; then
  zipalign -f 4 "$OUT/unsigned.apk" "$OUT/aligned.apk"
else
  cp "$OUT/unsigned.apk" "$OUT/aligned.apk"
fi
[ -f "$KS" ] || keytool -genkeypair -keystore "$KS" -storepass android -keypass android \
  -alias cdp -keyalg RSA -keysize 2048 -validity 10000 -dname "CN=CDP"
apksigner sign --ks "$KS" --ks-pass pass:android --key-pass pass:android \
  --out "$OUT/$NAME.apk" "$OUT/aligned.apk"

cp "$OUT/$NAME.apk" "/sdcard/Download/$NAME.apk"
echo "Done: /sdcard/Download/$NAME.apk"