#!/bin/sh
# Download the Sierra C 3.1b DOS toolchain (the compiler the game was built with) into tools/match/toolchain.
# Needs curl, unzip and dosbox.
set -e
cd "$(dirname "$0")"
[ -d toolchain/SIERRA/BIN ] && { echo "toolchain present"; exit 0; }
mkdir -p toolchain
curl -fL -o toolchain/sierra.zip "https://drive.usercontent.google.com/download?id=1RSDLuhV24suwRLwBtbGlLCJKItPN28_k&export=download&confirm=t"
unzip -q -o toolchain/sierra.zip -d toolchain
rm toolchain/sierra.zip
