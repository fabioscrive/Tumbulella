#!/bin/bash
# Crea download/Tumbulella-Android.apk, da Linux (Ubuntu/Debian). Prima va eseguito ../compila.sh, che prepara grafica e suoni.
# Servono: clang lld llvm aapt apksigner zipalign dalvik-exchange libandroid-23-java e un JDK. Non servono SDK o NDK.
# La firma sta FUORI dal repository: CHIAVE=percorso del file .p12, CHIAVE_PASS=la sua password.
# Con una chiave diversa Android non accetta l'aggiornamento: bisogna disinstallare la versione vecchia.
set -e
cd "$(dirname "$0")"; Q=$PWD; B=$Q/../.build/android; mkdir -p "$B/jni" "$B/cls" "$B/apk/assets"; AJ=/usr/lib/android-sdk/platforms/android-23/android.jar
: "${CHIAVE:?indica il file della firma con CHIAVE=...}" "${CHIAVE_PASS:?indica la password con CHIAVE_PASS=...}"
[ -d "$B/bionic" ] || { git clone -q --depth 1 --filter=blob:none --sparse https://github.com/aosp-mirror/platform_bionic "$B/bionic"; git -C "$B/bionic" sparse-checkout set --no-cone /libc/include/ /libc/kernel/ /libc/libc.map.txt '/libm/*.map.txt'; }
J=$(dirname "$(readlink -f "$(command -v javac)")")/../include; cp "$J/jni.h" "$J/linux/jni_md.h" "$B/jni/"
JNI="$B/jni" python3 nativo.py "$B/bionic" "$B/apk"
python3 icone.py
javac -nowarn -source 8 -target 8 -bootclasspath "$AJ" -d "$B/cls" java/it/fabiobisesti/tumbulella/*.java 2>&1 | grep -v -E 'warning|Picked up' || true
dalvik-exchange --dex --min-sdk-version=24 --output="$B/apk/classes.dex" "$B/cls"
cp ../sorgenti/assets.bin "$B/apk/assets/"
aapt package -f -M AndroidManifest.xml -S res -I "$AJ" -F "$B/base.apk" --min-sdk-version 24 --target-sdk-version 34
(cd "$B/apk"; python3 - "$B/base.apk" <<'PY'
import zipfile,sys
z=zipfile.ZipFile(sys.argv[1],'a'); Z,S=zipfile.ZIP_DEFLATED,zipfile.ZIP_STORED
for f,c in [('classes.dex',Z),('assets/assets.bin',S)]+[(f'lib/{a}/libtumbulella.so',Z) for a in('arm64-v8a','armeabi-v7a','x86_64')]: z.write(f,f,c)
PY
)
zipalign -f -p 4 "$B/base.apk" "$B/allineato.apk"
apksigner sign --ks "$CHIAVE" --ks-type PKCS12 --ks-pass env:CHIAVE_PASS --min-sdk-version 24 --out ../download/Tumbulella-Android.apk "$B/allineato.apk"
apksigner verify --min-sdk-version 24 --print-certs ../download/Tumbulella-Android.apk | head -2; echo "Fatto: download/Tumbulella-Android.apk"
