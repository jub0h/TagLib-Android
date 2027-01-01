#!/usr/bin/env python3
"""Static consistency checks for the Java/JNI/R8 boundary."""

from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BRIDGE = ROOT / "lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeBridge.java"
RULES = ROOT / "lib/consumer-rules.pro"
BUILD = ROOT / "lib/build.gradle.kts"
API_BASELINE = ROOT / "lib/api/lib.api"
CPP_ROOT = ROOT / "lib/src/main/cpp"


def fail(message: str) -> None:
    print(f"::error::{message}", file=sys.stderr)
    raise SystemExit(1)


def main() -> None:
    bridge_source = BRIDGE.read_text(encoding="utf-8")
    rules_source = RULES.read_text(encoding="utf-8")
    build_source = BUILD.read_text(encoding="utf-8")

    java_methods = re.findall(
        r"\bnative\s+[\w.$<>?\[\]]+\s+(\w+)\s*\(",
        bridge_source,
    )
    if not java_methods:
        fail("No NativeBridge native declarations were found.")
    if len(java_methods) != len(set(java_methods)):
        fail("NativeBridge contains duplicate native method names; explicit JNI overload handling is required.")

    cpp_source_parts = [
        path.read_text(encoding="utf-8", errors="replace")
        for path in CPP_ROOT.rglob("*")
        if path.suffix in {".cpp", ".h", ".hpp"}
    ]
    cpp_source = "\n".join(cpp_source_parts)
    symbol_pattern = (
        r"Java_io_github_jub0h_taglib_android_internal_NativeBridge_(\w+)"
    )
    native_symbols = re.findall(symbol_pattern, cpp_source)
    if len(native_symbols) != len(set(native_symbols)):
        fail("Duplicate NativeBridge JNI implementation symbols were found.")

    missing_symbols = sorted(set(java_methods) - set(native_symbols))
    extra_symbols = sorted(set(native_symbols) - set(java_methods))
    if missing_symbols or extra_symbols:
        fail(
            "Java/JNI method divergence. Missing native symbols: "
            + (", ".join(missing_symbols) or "none")
            + "; symbols without Java declarations: "
            + (", ".join(extra_symbols) or "none")
        )

    referenced_dtos = set(
        re.findall(
            r'"(io/github/jub0h/taglib/android/internal/Native[\w$]+)"',
            cpp_source,
        )
    )
    keep_classes = {
        value.replace(".", "/")
        for value in re.findall(
            r"-keep\s+class\s+(io\.github\.jub0h\.taglib\.android\.internal\.Native[\w$]+)",
            rules_source,
        )
    }
    missing_keep_rules = sorted(referenced_dtos - keep_classes)
    required_keep_rules = {
        "io/github/jub0h/taglib/android/internal/NativeBridge",
        "io/github/jub0h/taglib/android/internal/NativeTagLibException",
        "io/github/jub0h/taglib/android/internal/NativeResourceBudgets",
    }
    missing_keep_rules.extend(sorted(required_keep_rules - keep_classes))
    if missing_keep_rules:
        fail("JNI classes are not protected by consumer R8 rules: " + ", ".join(missing_keep_rules))

    if '-Xexplicit-api=strict' not in build_source:
        fail("Kotlin explicit API mode is not strict.")
    if not API_BASELINE.is_file() or API_BASELINE.stat().st_size == 0:
        fail("The committed Kotlin binary API baseline is missing or empty.")

    print(
        "JNI contract verified: "
        f"{len(java_methods)} native methods, "
        f"{len(referenced_dtos)} JNI DTO keep rules, strict explicit API, "
        "and a committed binary API baseline."
    )


if __name__ == "__main__":
    main()
