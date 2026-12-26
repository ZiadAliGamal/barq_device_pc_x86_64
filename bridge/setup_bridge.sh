#!/bin/bash
# Check the chosen ARM translator and write the board line that announces its ABI, before the build.
#   BARQ_ARM_BRIDGE=none|digitalis|local device/barq/barq_x86_64/bridge/setup_bridge.sh
# Run from the top of the tree. For digitalis it downloads the bundle, 8 MB; what the others need is in bridge/README.md.
set -euo pipefail
TOP=${ANDROID_BUILD_TOP:-$PWD}
MODE=${BARQ_ARM_BRIDGE:-digitalis}
# The same as in scripts/image/build.sh of the main repository.
RELEASE=android17-2026-11-23-5d66dd11
URL=https://github.com/DigitalisX64/digitalis-prebuilts/releases/download/$RELEASE/digitalis-prebuilts-$RELEASE.tar.gz
SHA256=682125b347789f65559669d3cfccb6ce84b59900c9923b89d3c092a19b8e7725
BOARD=$TOP/vendor/gbos-local/BoardConfigLocal.mk
MARK='# Written by device/barq/barq_x86_64/bridge/setup_bridge.sh'

die() { echo "setup_bridge: $*" >&2; exit 1; }
[[ -f $TOP/build/envsetup.sh ]] || die "run it from the top of the Android tree"

# upstream's BoardConfig.mk includes this local file when it exists.
write_board() {
    if [[ -f $BOARD ]] && ! grep -qxF "$MARK" "$BOARD"; then
        grep -q '^TARGET_NATIVE_BRIDGE_ABI' "$BOARD" || die "$BOARD is yours and sets no TARGET_NATIVE_BRIDGE_ABI"
        echo "setup_bridge: keeping your $BOARD"
        return
    fi
    mkdir -p "$(dirname "$BOARD")"
    printf '%s\nTARGET_NATIVE_BRIDGE_ABI := arm64-v8a\n' "$MARK" > "$BOARD"
}

case $MODE in
none)
    if [[ -f $BOARD ]] && grep -qxF "$MARK" "$BOARD"; then rm -f "$BOARD"; fi
    ;;
digitalis)
    DIR=$TOP/${BARQ_DIGITALIS_DIR:-vendor/digitalis/prebuilts}
    if [[ ! -e $DIR/SHA256SUMS && -z ${BARQ_DIGITALIS_DIR:-} ]]; then
        FILE=$(mktemp)
        curl -fsSL -o "$FILE" "$URL"
        sha256sum -c --quiet <<<"$SHA256  $FILE" || die "$URL is not what it was"
        mkdir -p "$DIR"
        tar -C "$DIR" --strip-components=1 -xzf "$FILE"
        rm -f "$FILE"
    fi
    for file in digitalis-prebuilts.mk SHA256SUMS system/lib64/libberberis_arm64.so; do
        [[ -s $DIR/$file ]] || die "missing $DIR/$file"
    done
    (cd "$DIR" && sha256sum -c --quiet SHA256SUMS) || die "$DIR does not match its SHA256SUMS"
    write_board
    ;;
local)
    DIR=$TOP/vendor/pc-ndk-local
    [[ -s $DIR/ndk_translation.mk ]] || die "missing $DIR/ndk_translation.mk"
    [[ -s $DIR/houdini/houdini.mk ]] || echo "setup_bridge: no $DIR/houdini: 32-bit ARM apps will not install"
    # Upstream's byte fixes for two translator bugs (WordCraft crash); it leaves other versions alone.
    python3 "$TOP/device/pc/pc_x86_64/ndk-translation-fixes/apply_ndk_fixes.py" "$DIR"
    write_board
    echo "setup_bridge: this image will hold proprietary files. Do not publish it."
    ;;
*) die "BARQ_ARM_BRIDGE is \"$MODE\"; use none, digitalis or local" ;;
esac
echo "setup_bridge: $MODE"
