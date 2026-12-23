#!/usr/bin/env bash
# Builds the FFmpeg libraries that are shipped with mixo: audio only, without
# video codecs, network, programs or parts under the GPL or a nonfree license.
#
#   build.sh <windows-x86_64 | windows-aarch64 | linux> <directory for the result>
#
# The source is downloaded to ./ffmpeg-<version>.tar.xz unless it is there already.
# For Windows it is a cross build with zig: pip install -r requirements.txt
set -euo pipefail

VERSION=8.0.1
# The checksum of the archive that the FFmpeg release key (FCF986EA15E6E293A5644F10B4322F04D67658D8) has signed
SHA256=05ee0b03119b45c0bdb4df654b96802e909e0a752f72e4fe3794f487229e5a41

TARGET=$1
mkdir -p "$2"
OUT=$(cd "$2" && pwd)
HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
ARCHIVE=$PWD/ffmpeg-$VERSION.tar.xz
WORK=$PWD/build.ffmpeg/$TARGET

if [ ! -f "$ARCHIVE" ]; then
    curl -fsSL --retry 5 -o "$ARCHIVE" "https://ffmpeg.org/releases/ffmpeg-$VERSION.tar.xz"
fi
echo "$SHA256  $ARCHIVE" | sha256sum -c -

mkdir -p "$WORK"
tar -xf "$ARCHIVE" -C "$WORK" --strip-components=1
cd "$WORK"

# Names of the audio codecs in libavcodec/allcodecs.c: $1 is decoder or encoder.
# Wrappers of other libraries and of codecs of the system come later in the file.
audio_codecs() {
    awk -v kind="$1" '
        /^\/\* .* \*\/$/ { audio = /audio codecs|PCM codecs|DPCM codecs/ }
        audio && match($0, "ff_[a-z0-9_]+_" kind ";") {
            print substr($0, RSTART + 3, RLENGTH - length(kind) - 5)
        }' libavcodec/allcodecs.c | paste -sd,
}

AUDIO_PARSERS=aac,aac_latm,ac3,adx,amr,cook,dca,dolby_e,dvaudio,flac,ftr,g723_1,g729,gsm,misc4,mlp,mpegaudio,opus,sbc,sipr,tak,vorbis,xma
MUXERS=ac3,adts,aiff,amr,asf,au,avi,caf,dts,eac3,flac,flv,ipod,matroska,matroska_audio,mmf,mov,mp2,mp3,mp4,mpegts,nut,oga,ogg,opus,psp,tg2,tgp,truehd,tta,voc,w64,wav,wv

OPTIONS=(
    --prefix="$OUT"
    --enable-shared --disable-static
    --disable-autodetect --disable-network --disable-programs --disable-doc --disable-debug
    --disable-avdevice --disable-avfilter --disable-swscale
    --disable-everything
    --enable-demuxers
    --enable-decoder="$(audio_codecs decoder)"
    --enable-encoder="$(audio_codecs encoder)"
    --enable-parser="$AUDIO_PARSERS"
    --enable-muxer="$MUXERS"
    --enable-protocol=file
)

case "$TARGET" in
windows-*)
    ARCH=${TARGET#windows-}
    PYTHON=$(command -v "${PYTHON:-python3}")
    mkdir -p tools.zig
    for tool in ar ranlib; do
        printf '#!/bin/sh\nexec "%s" -m ziglang %s "$@"\n' "$PYTHON" "$tool" > "tools.zig/$tool"
    done
    # zig does not know --pic-executable, a flag for programs that it does not need either
    cat > tools.zig/cc <<EOF
#!/bin/sh
for arg; do
    shift
    case "\$arg" in
    -Wl,--pic-executable*) ;;
    *) set -- "\$@" "\$arg" ;;
    esac
done
exec "$PYTHON" -m ziglang cc -target $ARCH-windows-gnu "\$@"
EOF
    chmod +x tools.zig/*
    OPTIONS+=(
        --enable-cross-compile --target-os=mingw32 --arch="$ARCH"
        --cc="$PWD/tools.zig/cc" --ld="$PWD/tools.zig/cc"
        --ar="$PWD/tools.zig/ar" --ranlib="$PWD/tools.zig/ranlib"
        --nm="${NM:-nm}" --host-cc=cc
        --disable-pthreads --enable-w32threads --disable-stripping
        --extra-ldflags=-s
    )
    ;;
linux)
    # The libraries find each other in their own folder. The quotes and the second $ are for make.
    OPTIONS+=(--extra-ldflags="-Wl,-rpath,'\$\$ORIGIN'")
    ;;
*)
    echo "Unknown target: $TARGET" >&2
    exit 1
    ;;
esac

./configure "${OPTIONS[@]}" || { tail -40 ffbuild/config.log; exit 1; }
make -j"$(nproc)" > make.log 2>&1 || { tail -60 make.log; exit 1; }
if [ "$TARGET" = linux ]; then
    make install >> make.log 2>&1 || { tail -60 make.log; exit 1; }
else
    # Only the libraries: the rest of the installation needs a dlltool, and is for compiling against them
    mkdir -p "$OUT/bin"
    cp lib*/*-[0-9]*.dll "$OUT/bin/"
fi

# What goes with the libraries because of their license
cp COPYING.LGPLv2.1 "$OUT/"
{
    sed "s/@VERSION@/$VERSION/g" "$HERE/README.in.txt"
    grep '^#define FFMPEG_CONFIGURATION' config.h | cut -d'"' -f2- | sed 's/"$//' | fold -s -w 100
} > "$OUT/FFMPEG-README.txt"
