#!/bin/sh
# Builds src/fonts/*.c from Google Fonts' OFL sources at a pinned commit.
set -eu

COMMIT=ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9
BASE="https://raw.githubusercontent.com/google/fonts/$COMMIT/ofl"
WORK=build/fonts
OUT=src/fonts
EXTRA=0xB7,0xB0,0x2212,0x203A,0x2026,0x2013,0x2014
TEXT=0x20-0x7E,$EXTRA

mkdir -p "$WORK" "$OUT"

fetch() {
    name=$1 path=$2 sum=$3
    if ! echo "$sum  $WORK/$name" | sha256sum -c - >/dev/null 2>&1; then
        curl -fsSL -o "$WORK/$name" "$BASE/$path"
        echo "$sum  $WORK/$name" | sha256sum -c - >/dev/null
    fi
}

fetch newsreader.ttf 'newsreader/Newsreader%5Bopsz%2Cwght%5D.ttf' \
    8a08d13f8a6c0d51be379a60af84f945f65369a67e509ee3c3bdcc421254d7c1
fetch instrument.ttf 'instrumentsans/InstrumentSans%5Bwdth%2Cwght%5D.ttf' \
    b24f1812584816958afcf22e22d08e44318c5e51651e25d2438efdde389b33b1
fetch jetbrains.ttf 'jetbrainsmono/JetBrainsMono%5Bwght%5D.ttf' \
    48715a42ec242c21e9f02692891e147d022299a52e48d5e413e1a942193ffeda
fetch OFL-Newsreader.txt newsreader/OFL.txt \
    fdfad38143ec470553cae82a1e45320bdd1b9ec70415d37bd0171051d8a4ded8
fetch OFL-InstrumentSans.txt instrumentsans/OFL.txt \
    9e27a72ed30eb49a08678f6a5d6ed98ec7ba5368f541637ee0683ec9134ef966
fetch OFL-JetBrainsMono.txt jetbrainsmono/OFL.txt \
    b2fe5e8987594e9ffd1d2ca52a2f5d73eb8335243893c5d6254b5ad69269591d

mkdir -p licences
cp "$WORK"/OFL-*.txt licences/

font() {
    name=$1 src=$2 axes=$3 size=$4 range=$5
    static="$WORK/$name.ttf"
    # shellcheck disable=SC2086
    python3 -m fontTools.varLib.instancer -q "$WORK/$src.ttf" $axes -o "$static"
    lv_font_conv --font "$static" -r "$range" --size "$size" --bpp 4 --format lvgl \
        --lv-include lvgl.h --lv-font-name "$name" --no-compress -o "$OUT/$name.c"
    echo "$OUT/$name.c"
}

font font_mono_10 jetbrains "wght=500" 10 "$TEXT"
font font_sans_13 instrument "wght=400 wdth=100" 13 "$TEXT"
font font_sans_14 instrument "wght=500 wdth=100" 14 "$TEXT"
font font_sans_28 instrument "wght=600 wdth=100" 28 "$TEXT"
font font_serif_22 newsreader "opsz=22 wght=400" 22 "$TEXT"
font font_serif_40 newsreader "opsz=72 wght=350" 40 "$TEXT"
font font_display_112 newsreader "opsz=72 wght=350" 112 "0x30-0x3A"
