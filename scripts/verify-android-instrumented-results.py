#!/usr/bin/env python3
"""Fail when required library instrumentation suites did not produce test results."""

from __future__ import annotations

import argparse
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

REQUIRED_SUITES = {
    "AndroidSourceAccessInstrumentationTest",
    "JniLifecycleInstrumentationTest",
    "PublicationConcurrencyInstrumentationTest",
    "WritePreservationInstrumentationTest",
}


def fail(message: str) -> None:
    print(f"::error::{message}", file=sys.stderr)
    raise SystemExit(1)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("report_directory", type=Path)
    arguments = parser.parse_args()

    report_directory = arguments.report_directory
    if not report_directory.is_dir():
        fail(f"Android instrumentation result directory is missing: {report_directory}")

    reports = sorted(report_directory.rglob("*.xml"))
    if not reports:
        fail("Android instrumentation produced no XML test reports.")

    test_count = 0
    failed_count = 0
    executed_suites: set[str] = set()
    for report in reports:
        try:
            root = ET.parse(report).getroot()
        except (ET.ParseError, OSError) as failure:
            fail(f"Unable to parse instrumentation report {report}: {failure}")

        for testcase in root.iter("testcase"):
            test_count += 1
            class_name = testcase.attrib.get("classname", "")
            suite_name = class_name.rsplit(".", 1)[-1]
            if suite_name:
                executed_suites.add(suite_name)
            failed_count += sum(
                1 for child in testcase if child.tag in {"failure", "error"}
            )

    if test_count == 0:
        fail("Android instrumentation reports contain no executed test cases.")
    if failed_count:
        fail(f"Android instrumentation reports contain {failed_count} failed test cases.")

    missing_suites = sorted(REQUIRED_SUITES - executed_suites)
    if missing_suites:
        fail("Required library instrumentation suites did not run: " + ", ".join(missing_suites))

    print(
        f"Verified {test_count} Android instrumentation test cases across "
        f"{len(executed_suites)} suites; all required library suites ran."
    )


if __name__ == "__main__":
    main()
