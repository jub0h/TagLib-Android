#!/usr/bin/env python3
"""Verify the Android release AAR, embedded JNI exports, and consumer R8 rules."""

from __future__ import annotations

import argparse
import io
import re
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BUILD_FILE = ROOT / "lib/build.gradle.kts"
CMAKE_FILE = ROOT / "lib/src/main/cpp/CMakeLists.txt"
BRIDGE_FILE = ROOT / "lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeBridge.java"
CPP_ROOT = ROOT / "lib/src/main/cpp"
ABI_NAMES = ("arm64-v8a", "armeabi-v7a", "x86_64", "x86")
BRIDGE_PREFIX = "Java_io_github_jub0h_taglib_android_internal_NativeBridge_"
REQUIRED_KEEP_CLASSES = {
    "io/github/jub0h/taglib/android/internal/NativeBridge",
    "io/github/jub0h/taglib/android/internal/NativeTagLibException",
    "io/github/jub0h/taglib/android/internal/NativeResourceBudgets",
}


def fail(message: str) -> None:
    print(f"::error::{message}", file=sys.stderr)
    raise SystemExit(1)


def read_text(path: Path) -> str:
    try:
        return path.read_text(encoding="utf-8")
    except OSError as failure:
        fail(f"Unable to read {path.relative_to(ROOT)}: {failure}")


def verify_source_configuration() -> tuple[set[str], set[str]]:
    build_source = read_text(BUILD_FILE)
    cmake_source = read_text(CMAKE_FILE)

    if not re.search(r"\bminSdk\s*=\s*24\b", build_source):
        fail("The library minSdk must remain 24.")

    missing_abis = sorted(abi for abi in ABI_NAMES if f'"{abi}"' not in build_source)
    if missing_abis:
        fail("The Android Gradle configuration is missing ABI filters: " + ", ".join(missing_abis))

    if "TAGLIB_ANDROID_MAX_PAGE_SIZE 16384" not in cmake_source or \
            "TAGLIB_ANDROID_MAX_PAGE_SIZE 4096" not in cmake_source:
        fail("CMake no longer declares the required 16 KiB and 4 KiB ELF page-size policies.")

    bridge_source = read_text(BRIDGE_FILE)
    native_methods = set(re.findall(
        r"\bnative\s+[\w.$<>?\[\]]+\s+(\w+)\s*\(",
        bridge_source,
    ))
    if not native_methods:
        fail("No NativeBridge native declarations were found.")

    cpp_parts = [
        path.read_text(encoding="utf-8", errors="replace")
        for path in CPP_ROOT.rglob("*")
        if path.suffix in {".cpp", ".h", ".hpp"}
    ]
    cpp_source = "\n".join(cpp_parts)
    source_symbols = set(re.findall(
        re.escape(BRIDGE_PREFIX) + r"(\w+)",
        cpp_source,
    ))
    if native_methods != source_symbols:
        missing = sorted(native_methods - source_symbols)
        extra = sorted(source_symbols - native_methods)
        fail(
            "NativeBridge source declarations and JNI exports diverge; missing: "
            + (", ".join(missing) or "none")
            + "; extra: "
            + (", ".join(extra) or "none")
        )

    referenced_dtos = set(re.findall(
        r'"(io/github/jub0h/taglib/android/internal/Native[\w$]+)"',
        cpp_source,
    ))
    required_classes = REQUIRED_KEEP_CLASSES | referenced_dtos
    return {BRIDGE_PREFIX + method for method in native_methods}, required_classes


def verify_aar(
    aar_path: Path,
    ndk_root: Path,
    expected_symbols: set[str],
    required_classes: set[str],
) -> None:
    if not aar_path.is_file():
        fail(f"Release AAR does not exist: {aar_path}")

    llvm_nm = ndk_root / "toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-nm"
    if not llvm_nm.is_file():
        fail(f"NDK llvm-nm was not found: {llvm_nm}")

    try:
        aar = zipfile.ZipFile(aar_path)
    except (OSError, zipfile.BadZipFile) as failure:
        fail(f"Unable to open release AAR: {failure}")

    with aar:
        entries = set(aar.namelist())
        required_entries = (
            "AndroidManifest.xml",
            "classes.jar",
            "proguard.txt",
            "assets/third_party/taglib-notice.txt",
            "assets/third_party/COPYING.MPL",
        )
        for required_entry in required_entries:
            if required_entry not in entries:
                fail(f"Release AAR is missing required entry: {required_entry}")

        notice = aar.read("assets/third_party/taglib-notice.txt").decode("utf-8", errors="replace")
        for marker in (
            "TagLib 2.3.2",
            "MPL-1.1",
            "deadc2990767dfbda0701e0ab35fdeea653db08f",
            "https://github.com/taglib/taglib/tree/v2.3.2",
            "eight fail-closed source patches",
            "COPYING.MPL",
        ):
            if marker not in notice:
                fail(f"The bundled TagLib notice is missing required attribution: {marker}")

        mpl_text = aar.read("assets/third_party/COPYING.MPL").decode("utf-8", errors="replace")
        if not mpl_text.lstrip().startswith("MOZILLA PUBLIC LICENSE") or "Version 1.1" not in mpl_text[:256]:
            fail("The AAR does not contain the expected Mozilla Public License 1.1 text.")

        try:
            classes_archive = zipfile.ZipFile(io.BytesIO(aar.read("classes.jar")))
        except (KeyError, zipfile.BadZipFile) as failure:
            fail(f"Unable to inspect classes.jar in the release AAR: {failure}")

        with classes_archive:
            class_entries = set(classes_archive.namelist())
            missing_classes = sorted(
                class_name + ".class"
                for class_name in required_classes
                if class_name + ".class" not in class_entries
            )
            if missing_classes:
                fail("Release classes.jar is missing JNI-resolved classes: " + ", ".join(missing_classes))

        try:
            consumer_rules = aar.read("proguard.txt").decode("utf-8", errors="replace")
        except KeyError:
            fail("Release AAR does not package consumer R8 rules as proguard.txt.")

        missing_rules = sorted(
            class_name.replace("/", ".")
            for class_name in required_classes
            if not re.search(
                r"(?m)^\s*-keep\s+class\s+"
                + re.escape(class_name.replace("/", "."))
                + r"(?:\s|\{|$)",
                consumer_rules,
            )
        )
        if missing_rules:
            fail("Release AAR consumer rules do not keep JNI-resolved classes: " + ", ".join(missing_rules))

        with tempfile.TemporaryDirectory(prefix="taglib-android-aar-") as temporary_directory:
            temporary_root = Path(temporary_directory)
            for abi in ABI_NAMES:
                entry = f"jni/{abi}/libtaglib_android.so"
                if entry not in entries:
                    fail(f"Release AAR is missing native ABI library: {entry}")

                library = temporary_root / f"{abi}.so"
                library.write_bytes(aar.read(entry))
                result = subprocess.run(
                    [str(llvm_nm), "-D", "--defined-only", str(library)],
                    check=False,
                    capture_output=True,
                    text=True,
                )
                if result.returncode != 0:
                    fail(f"llvm-nm failed for {abi}: {result.stderr.strip()}")

                exported_symbols = {
                    line.split()[-1].split("@", 1)[0]
                    for line in result.stdout.splitlines()
                    if line.split()
                }
                missing_symbols = sorted(expected_symbols - exported_symbols)
                if missing_symbols:
                    fail(
                        f"The {abi} library does not export all NativeBridge JNI methods: "
                        + ", ".join(missing_symbols)
                    )
                if "JNI_OnLoad" not in exported_symbols:
                    fail(f"The {abi} library does not export JNI_OnLoad.")

                print(
                    f"Verified {abi}: {len(expected_symbols)} NativeBridge JNI exports, "
                    "JNI_OnLoad, and packaged consumer R8 rules."
                )


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("aar", type=Path, help="Release AAR produced by :lib:assembleRelease")
    parser.add_argument("ndk_root", type=Path, help="Installed Android NDK root directory")
    arguments = parser.parse_args()

    expected_symbols, required_classes = verify_source_configuration()
    verify_aar(
        arguments.aar,
        arguments.ndk_root,
        expected_symbols,
        required_classes,
    )
    print(
        "Android release AAR verified: minSdk 24, four configured ABIs, "
        f"{len(required_classes)} JNI-resolved keep rules, and {len(expected_symbols)} JNI methods."
    )


if __name__ == "__main__":
    main()
