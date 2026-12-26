#!/bin/bash
# Apply Barq OS' patches on top of a synced tree. Safe to run again: what a project already has is skipped.
#   device/barq/barq_x86_64/apply_barq_patches.sh [--check]
# --check changes nothing and says which patches are missing or no longer apply (exit 1).
# Upstream's device/pc/pc_x86_64/patches/apply.sh comes first; scripts/build_barq_iso_vm.sh runs both.
set -euo pipefail
HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
TOP=${ANDROID_BUILD_TOP:-$PWD}
CHECK=0
case ${1:-} in
'') ;;
--check) CHECK=1 ;;
*) echo "usage: $0 [--check]" >&2; exit 2 ;;
esac
[[ -f $TOP/build/envsetup.sh ]] || { echo "apply_barq_patches: run it from the top of the Android tree" >&2; exit 1; }
KERNEL=$TOP/device/pc/pc_x86_64/kernel
BAD=0

# The Subject of a patch as git am writes it; a long one goes on in indented lines.
subject_of() {
    awk '/^Subject: /{s=$0; sub(/^Subject: (\[PATCH[^]]*\] )?/, "", s)
        while ((getline line) > 0 && line ~ /^[ \t]/) { sub(/^[ \t]+/, " ", line); s = s line }
        print s; exit}' "$1"
}

has_commit() { # project subject. No grep -q: git log would die of SIGPIPE, which pipefail turns into "no".
    git -C "$1" log --format=%s -300 | grep -xF -- "$2" >/dev/null
}

apply_project() { # project path
    local project=$1 patch subject
    [[ -d $TOP/$project ]] || { echo "$project: not in the tree" >&2; BAD=1; return; }
    for patch in "$HERE/patches/$project"/*.patch; do
        subject=$(subject_of "$patch")
        if has_commit "$TOP/$project" "$subject"; then
            echo "$project: has \"$subject\""
        elif ((CHECK)); then
            echo "$project: missing \"$subject\""
            BAD=1
        elif git -C "$TOP/$project" am -q --3way "$patch"; then
            echo "$project: applied \"$subject\""
        else
            git -C "$TOP/$project" am --abort || true
            echo "$project: $(basename "$patch") does not apply; rebase it on this version" >&2
            exit 1
        fi
    done
}

# build_kernel.sh applies every kernel/patches/*.patch in name order and merges kernel/config.d/*.config, so ours
# go beside upstream's with a prefix that sorts last. Copies of patches we dropped are removed.
stage_kernel() {
    local kind=$1 ext=$2 file target
    for target in "$KERNEL/$kind"/zz-barq-*."$ext"; do
        [[ -e $target ]] || continue
        file=$HERE/kernel/$kind/${target##*/zz-barq-}
        [[ -e $file ]] && continue
        if ((CHECK)); then echo "kernel: stale $(basename "$target")"; BAD=1; else rm -f "$target"; fi
    done
    for file in "$HERE/kernel/$kind"/*."$ext"; do
        [[ -e $file ]] || continue
        target=$KERNEL/$kind/zz-barq-$(basename "$file")
        cmp -s "$file" "$target" && continue
        if ((CHECK)); then
            echo "kernel: missing $(basename "$file")"
            BAD=1
        else
            cp "$file" "$target"
            echo "kernel: staged $(basename "$file")"
        fi
    done
}

PROJECTS=$(cd "$HERE/patches" && find . -name '*.patch' -printf '%h\n' | sort -u)
while read -r dir; do
    [[ -n $dir ]] && apply_project "${dir#./}"
done <<< "$PROJECTS"
stage_kernel patches patch
stage_kernel config.d config
exit "$BAD"
