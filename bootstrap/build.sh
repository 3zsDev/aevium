#!/bin/sh
# Builds the official `av` from the Aevium sources (compiler/main.av) with a seed (a ready-made `av`). Run it
# from anywhere.
#     sh bootstrap/build.sh            # the seed builds compiler/main.av into bin/av
#     sh bootstrap/build.sh --check    # then bin/av builds it again and the two must be the same bytes
#   (a seed older than the sources may make a first bin/av that differs from what that bin/av makes of itself:
#   --check then installs the second one and wants a third build to equal it)
set -e
tag=v0.10.0
root=$(cd "$(dirname "$0")/.." && pwd)
cd "$root"

check=no
for a in "$@"; do
    case "$a" in
        --check) check=yes ;;
        *) echo "usage: sh bootstrap/build.sh [--check]" >&2; exit 2 ;;
    esac
done

case "$(uname -s)-$(uname -m)" in
    Linux-x86_64) sys=linux-x86_64; flags="-t x86 --arch x86_64 --os linux" ;;
    Darwin-arm64) sys=macos-arm64; flags="-t arm64 --os macos" ;;
    *) echo "error: no seed for $(uname -s) $(uname -m) (there are seeds for Linux x86-64, macOS arm64 and Windows x86-64)" >&2
       echo "       an av for this system made elsewhere can build it: AV_SEED=/path/to/av sh bootstrap/build.sh" >&2
       exit 1 ;;
esac

if command -v sha256sum > /dev/null 2>&1; then sha() { sha256sum "$1" | cut -d' ' -f1; }
else sha() { shasum -a 256 "$1" | cut -d' ' -f1; }; fi

if [ -n "$AV_SEED" ]; then
    seed=$AV_SEED
    echo "seed: $seed (AV_SEED, not checked)"
else
    seed=bootstrap/$sys/av
    if [ ! -f "$seed" ]; then
        url=https://github.com/3zsDev/aevium/releases/download/$tag/av-$sys
        echo "seed: downloading $url"
        mkdir -p "bootstrap/$sys"
        if command -v curl > /dev/null 2>&1; then curl -fL --retry 3 -o "$seed.part" "$url"
        else wget -O "$seed.part" "$url"; fi || { rm -f "$seed.part"; echo "error: the seed could not be downloaded" >&2; exit 1; }
        mv "$seed.part" "$seed"
    fi
    want=$(grep " $sys/av\$" bootstrap/SHA256SUMS | cut -d' ' -f1)
    got=$(sha "$seed")
    if [ -z "$want" ] || [ "$got" != "$want" ]; then
        echo "error: $seed does not match bootstrap/SHA256SUMS (sha256 $got, expected ${want:-no line for $sys/av}); remove it to download it again" >&2
        exit 1
    fi
    # A copy from Windows or a zip loses the executable bit
    chmod +x "$seed"
    echo "seed: $seed (sha256 $got, checked)"
fi

work=$(mktemp -d "${TMPDIR:-/tmp}/av-build.XXXXXX")
trap 'rm -rf "$work"' EXIT

# build <av> <folder>: <av> builds compiler/main.av into <folder>/main (the build cache off, as in the
# verified self-builds)
build() {
    echo "$1 builds compiler/main.av ($flags) ..."
    AEVIUM_CACHE=0 "$1" build compiler/main.av $flags -o "$2" --no-color
    [ -s "$2/main" ] || { echo "error: no $2/main" >&2; exit 1; }
}

build "$seed" "$work/a"
mkdir -p bin
cp "$work/a/main" bin/av.new
chmod +x bin/av.new
mv -f bin/av.new bin/av
echo "bin/av: sha256 $(sha bin/av)"

# install <file>: bin/av becomes <file>
install() { cp "$1" bin/av.new; chmod +x bin/av.new; mv -f bin/av.new bin/av; echo "bin/av: sha256 $(sha bin/av)"; }

if [ $check = yes ]; then
    build bin/av "$work/b"
    if cmp -s bin/av "$work/b/main"; then
        echo "fixed point: bin/av builds itself, the same bytes"
    else
        echo "bin/av built itself into different bytes (the seed is older than the sources): one more round"
        install "$work/b/main"
        build bin/av "$work/c"
        if cmp -s bin/av "$work/c/main"; then
            echo "fixed point: bin/av builds itself, the same bytes"
        else
            echo "error: bin/av built itself into different bytes again (sha256 $(sha "$work/c/main"))" >&2
            exit 1
        fi
    fi
fi
bin/av version
