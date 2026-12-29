#!/bin/bash
# Ricompila il gioco per Windows e Steam Deck, da Linux. Uso: ./compila.sh
# Servono: python3, pip, curl, unzip. Il resto lo scarica da solo in .build/
set -e
cd "$(dirname "$0")"; Q=$PWD; V=2.32.10; B=$Q/.build; mkdir -p "$B" download
python3 -c "import ziglang,numpy,scipy,PIL,soundfile,reportlab" 2>/dev/null || { python3 -m venv "$B/venv"; . "$B/venv/bin/activate"; pip install -q ziglang numpy scipy pillow soundfile reportlab; }
U=https://github.com/libsdl-org/SDL/releases/download/release-$V
[ -d "$B/SDL2-$V" ] || { curl -sfL $U/SDL2-$V.tar.gz | tar xz -C "$B"; mkdir -p "$B/inc"; cp -r "$B/SDL2-$V/include" "$B/inc/SDL2"; }
[ -d "$B/mingw" ] || { mkdir -p "$B/tmp"; curl -sfL $U/SDL2-devel-$V-mingw.tar.gz | tar xz -C "$B/tmp"; mv "$B/tmp/SDL2-$V/x86_64-w64-mingw32" "$B/mingw"; }
[ -f "$B/lib/libSDL2-2.0.so.0" ] || { python3 -m pip download -q --no-deps -d "$B/tmp" pysdl2-dll==$V --platform manylinux_2_28_x86_64 --only-binary=:all:; mkdir -p "$B/lib"; unzip -p "$B"/tmp/pysdl2_dll*.whl 'sdl2dll/dll/libSDL2-2.0.so' > "$B/lib/libSDL2-2.0.so.0"; }
[ -f cartelle/cartelle.pdf ] && [ -f cartelle/cartelle.json ] || python3 cartelle/cartelle.py
python3 strumenti/risorse.py
[ -f pacchetto/immagini-steam/copertina.png ] || python3 grafica/steam.py
cd sorgenti; ZIG="python3 -m ziglang cc -O2 -Wno-misleading-indentation -I."
D="$B/deck/Tumbulella"; rm -rf "$B/deck" "$B/windows"; mkdir -p "$D/lib"
$ZIG -s -target x86_64-linux-gnu.2.28 -I"$B/inc" main.c -o "$D/tumbulella" "$B/lib/libSDL2-2.0.so.0" -Wl,-rpath,'$ORIGIN/lib' -lm
$ZIG -s -target x86_64-linux-gnu.2.28 inst.c -o "$D/INSTALLA"
cp "$B/lib/libSDL2-2.0.so.0" "$D/lib/"; chmod 755 "$D/lib/libSDL2-2.0.so.0"; cp -r ../pacchetto/icona.png ../pacchetto/immagini-steam "$D/"; cp ../pacchetto/LEGGIMI-SteamDeck.txt "$D/LEGGIMI.txt"
tar czf ../download/Tumbulella-SteamDeck.tar.gz -C "$B/deck" Tumbulella
W="$B/windows/Tumbulella"; mkdir -p "$W"
$ZIG -s -target x86_64-windows-gnu -I"$B/mingw/include" main.c app.rc -o "$W/Tumbulella.exe" "$B/mingw/lib/libSDL2.a" -lm -lkernel32 -luser32 -lgdi32 -lwinmm -limm32 -lole32 -loleaut32 -lversion -luuid -ladvapi32 -lsetupapi -lshell32 -ldinput8 -lws2_32 -Wl,--subsystem,windows
rm -f "$W"/*.pdb; cp ../pacchetto/LEGGIMI-Windows.txt "$W/LEGGIMI.txt"; rm -f ../download/Tumbulella-Windows.zip
(cd "$B/windows"; python3 -m zipfile -c "$Q/download/Tumbulella-Windows.zip" Tumbulella)
cp ../cartelle/cartelle.pdf ../download/Tumbulella-cartelle.pdf; echo "Fatto: guarda nella cartella download/"
