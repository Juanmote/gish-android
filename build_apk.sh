#!/bin/bash
# Packages Free Gish into an APK without Gradle (aapt2 + javac + d8 + apksigner).
set -e
SDK=/opt/android-sdk
BT=$SDK/build-tools/36.1.0
PLAT=$SDK/platforms/android-36/android.jar
NDKBIN=$SDK/ndk/28.2.13676358/toolchains/llvm/prebuilt/linux-x86_64/bin
G="$(cd "$(dirname "$0")" && pwd)"
O=$G/out
rm -rf $O && mkdir -p $O/{res,classes,dex,stage/lib/arm64-v8a,stage/assets/game}

# Variant settings (defaults = Free Gish build)
PACKS=${PACKS:-freegish}
PKG=${PKG:-com.juanmote.freegish}
OUTAPK=${OUTAPK:-FreeGish-arm64.apk}
VCODE=${VCODE:-8}
VNAME=${VNAME:-1.7}
# STORYFIX=1 (launcher build): layers with the translated text of the story pictures
STORYFIX=${STORYFIX:-0}

# Game data -> APK assets root (read in place by the engine, never copied)
rm -rf $O/stage/assets && mkdir -p $O/stage/assets/datapacks
for p in $PACKS; do [ "$p" = none ] || cp -r $G/datapacks/$p $O/stage/assets/datapacks/; done
cp $G/freegish.bmp $O/stage/assets/
cp $G/assets/* $O/stage/assets/   # touch.png (botones táctiles)
[ "$STORYFIX" = 1 ] && cp -r $G/storyfix $O/stage/assets/

# Native libraries (stripped)
for l in build-arm64/libmain.so build-arm64/sdl2/libSDL2.so build-arm64/openal/libopenal.so; do
  $NDKBIN/llvm-strip --strip-unneeded -o $O/stage/lib/arm64-v8a/$(basename $l) $G/$l
done

# Resources + manifest
$BT/aapt2 compile --dir $G/${RES:-res} -o $O/res/res.zip
$BT/aapt2 link -o $O/base.apk -I $PLAT --manifest $G/AndroidManifest.xml \
  --java $O/gen $O/res/res.zip --min-sdk-version 24 --target-sdk-version 35 \
  --version-code $VCODE --version-name $VNAME --rename-manifest-package $PKG

# Java -> dex
find $G/java $O/gen -name "*.java" > $O/sources.txt
javac -nowarn -source 8 -target 8 -encoding UTF-8 -cp $PLAT -d $O/classes @$O/sources.txt 2>&1 | grep -v "warning\|^Note:" || true
$BT/d8 --release --min-api 24 --lib $PLAT --output $O/dex $(find $O/classes -name "*.class")

# Assemble: native libs stored uncompressed (extractNativeLibs=false), page-aligned
cp $O/base.apk $O/unaligned.apk
cp $O/dex/classes.dex $O/stage/
( cd $O/stage && zip -q -r -0 ../unaligned.apk lib && zip -q -r -9 ../unaligned.apk classes.dex assets )
$BT/zipalign -f -P 16 4 $O/unaligned.apk $O/aligned.apk

# Sign
KS=$G/freegish.keystore
[ -f $KS ] || keytool -genkeypair -keystore $KS -storepass freegish -keypass freegish -alias freegish \
  -keyalg RSA -keysize 2048 -validity 10000 -dname "CN=Juanmote, O=FreeGish Port" >/dev/null 2>&1
$BT/apksigner sign --ks $KS --ks-pass pass:freegish --key-pass pass:freegish --ks-key-alias freegish \
  --out $G/$OUTAPK $O/aligned.apk
$BT/apksigner verify $G/$OUTAPK && ls -la $G/$OUTAPK
