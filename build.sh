#!/bin/bash
set -e
cd "$(dirname "$0")"

: "${ANDROID_NDK:?ANDROID_NDK set nahi hai (source ~/.bashrc)}"
TC="$ANDROID_NDK/toolchains/llvm/prebuilt/linux-arm64"
CC="$TC/bin/clang"
CXX="$TC/bin/clang++"
TARGET="--target=aarch64-linux-android24"
SRC="app/src/main/cpp"
GLUE="$ANDROID_NDK/sources/android/native_app_glue"
ANDROID_JAR="$PREFIX/share/java/android.jar"
OUT="build"
NAME="CDP"
KS="$HOME/cdp.keystore"

[ -f "$SRC/main.cpp" ] || { echo "main.cpp nahi mila: $SRC"; exit 1; }

if command -v git >/dev/null 2>&1 && [ -n "$(git status --porcelain -- app/ 2>/dev/null)" ]; then
  ./scripts/bump-version.sh
fi
VERSION_CODE=$(sed -n 's/^VERSION_CODE=//p' version.properties 2>/dev/null | tr -d '[:space:]')
VERSION_NAME=$(sed -n 's/^VERSION_NAME=//p' version.properties 2>/dev/null | tr -d '[:space:]')
VERSION_CODE=${VERSION_CODE:-1}
VERSION_NAME=${VERSION_NAME:-2.1}
echo "Version: $VERSION_NAME (code $VERSION_CODE)"

rm -rf "$OUT"
mkdir -p "$OUT/obj" "$OUT/apk/lib/arm64-v8a"

echo "[1/4] Compile"
$CC $TARGET -fPIC -O2 -I"$GLUE" -c "$GLUE/android_native_app_glue.c" -o "$OUT/obj/glue.o"
for f in "$SRC"/*.cpp; do
  n=$(basename "$f" .cpp)
  echo "  $n.cpp"
  $CXX $TARGET -std=c++17 -O2 -fPIC -Wall -I"$GLUE" -I"$SRC" -c "$f" -o "$OUT/obj/$n.o"
done

echo "[2/4] Link"
$CXX $TARGET -shared -static-libstdc++ -Wl,-u,ANativeActivity_onCreate -Wl,--threads=1 \
  -o "$OUT/apk/lib/arm64-v8a/libcdp.so" "$OUT"/obj/*.o \
  -llog -landroid -lEGL -lGLESv3 -lm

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