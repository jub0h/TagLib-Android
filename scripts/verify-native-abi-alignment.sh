#!/usr/bin/env bash
set -euo pipefail

if [[ $# -ne 2 ]]; then
    echo "Usage: $0 <library.aar> <android-ndk-root>" >&2
    exit 2
fi

aar_path=$1
ndk_root=$2
readelf="$ndk_root/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-readelf"

if [[ ! -f "$aar_path" ]]; then
    echo "AAR not found: $aar_path" >&2
    exit 1
fi
if [[ ! -x "$readelf" ]]; then
    echo "NDK llvm-readelf not found: $readelf" >&2
    exit 1
fi

command -v unzip >/dev/null 2>&1 || {
    echo "unzip is required to inspect the AAR" >&2
    exit 1
}

tmp_dir=$(mktemp -d)
trap 'rm -rf "$tmp_dir"' EXIT
archive_entries="$tmp_dir/entries.txt"
unzip -Z1 "$aar_path" > "$archive_entries"

verify_abi() {
    local abi=$1
    local expected_alignment=$2
    local expected_machine=$3
    local entry="jni/$abi/libtaglib_android.so"
    local library="$tmp_dir/$abi.so"
    local header_output
    local program_headers
    local alignments
    local raw_alignment
    local hex_alignment
    local alignment

    if ! grep -Fqx -- "$entry" "$archive_entries"; then
        echo "Missing native library in AAR: $entry" >&2
        return 1
    fi

    unzip -p "$aar_path" "$entry" > "$library"
    header_output=$("$readelf" --file-header "$library")
    local machine_line
    machine_line=$(grep -m1 'Machine:' <<< "$header_output" || true)
    if [[ "$machine_line" != *"$expected_machine"* ]]; then
        echo "Unexpected ELF machine for $abi; expected $expected_machine" >&2
        return 1
    fi

    program_headers=$("$readelf" --program-headers --wide "$library")
    alignments=$(awk '$1 == "LOAD" { print $NF }' <<< "$program_headers")
    if [[ -z "$alignments" ]]; then
        echo "No PT_LOAD segments found for $abi" >&2
        return 1
    fi

    while IFS= read -r raw_alignment; do
        [[ -n "$raw_alignment" ]] || continue
        if [[ ! "$raw_alignment" =~ ^0x[[:xdigit:]]+$ ]]; then
            echo "Unrecognized PT_LOAD alignment for $abi: $raw_alignment" >&2
            return 1
        fi
        hex_alignment=${raw_alignment#0x}
        alignment=$((16#$hex_alignment))
        if (( alignment < expected_alignment || alignment % expected_alignment != 0 )); then
            echo "Invalid PT_LOAD alignment for $abi: $raw_alignment (expected at least $expected_alignment bytes)" >&2
            return 1
        fi
    done <<< "$alignments"

    echo "Verified $abi ($expected_machine): all PT_LOAD segments are aligned to at least $expected_alignment bytes."
}

verify_abi arm64-v8a 16384 AArch64
verify_abi x86_64 16384 "Advanced Micro Devices X86-64"
verify_abi armeabi-v7a 4096 ARM
verify_abi x86 4096 "Intel 80386"
