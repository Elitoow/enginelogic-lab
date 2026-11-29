#!/usr/bin/env python3
"""Static hygiene scan. Reports paths/categories only; never prints matched values."""
import os
import re
import sys

ROOT = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else ".")
APPROVED_DOCUMENTATION_URL = re.compile(
    r"https://(?:github\.com|elitoow\.github\.io)/[^\s\"']+", re.I
)
TEXT_EXTENSIONS = {
    "", ".c", ".cc", ".cpp", ".h", ".hpp", ".ps1", ".mjs", ".js",
    ".html", ".css", ".json", ".csv", ".md", ".txt", ".yml", ".yaml",
    ".sh", ".cmake", ".gitignore", ".svg",
}
RULES = {
    "credential_assignment": re.compile(
        r"""(?i)(?:api[_-]?key|access[_-]?token|secret|password|client_secret)\s*[:=]\s*[\"'][^\"']{6,}[\"']"""
    ),
    "private_key": re.compile(r"-----BEGIN (?:RSA |EC |OPENSSH )?PRIVATE KEY-----"),
    "email_address": re.compile(r"\b[A-Z0-9._%+-]+@[A-Z0-9.-]+\.[A-Z]{2,}\b", re.I),
    "vin_like_identifier": re.compile(r"\b[A-HJ-NPR-Z0-9]{17}\b", re.I),
    "absolute_windows_path": re.compile(r"(?i)(?:[A-Z]:\\Users\\|[A-Z]:\\(?:PAVI|Projects|Work)\\)"),
    # The SVG XML namespace is a declaration, not a fetched runtime asset.
    "external_url": re.compile(r"https?://(?!(?:127\.0\.0\.1|localhost|www\.w3\.org/2000/svg))[^\s\"']+", re.I),
}

findings = []
for directory, subdirs, filenames in os.walk(ROOT):
    subdirs[:] = [d for d in subdirs if d not in {".git", ".serena", "node_modules", "build", "cmake-build-debug"}]
    for filename in filenames:
        path = os.path.join(directory, filename)
        extension = os.path.splitext(filename)[1].lower()
        try:
            if os.path.getsize(path) > 10_000_000:
                continue
            if extension in TEXT_EXTENSIONS:
                with open(path, "r", encoding="utf-8", errors="replace") as handle:
                    lines = handle.read().splitlines()
            elif extension in {".wasm", ".bin", ".dat"}:
                with open(path, "rb") as handle:
                    data = handle.read()
                lines = [item.decode("ascii", "ignore") for item in re.findall(rb"[\x20-\x7e]{4,}", data)]
            else:
                continue
        except OSError:
            continue
        for category, pattern in RULES.items():
            for line_number, line in enumerate(lines, 1):
                scan_line = line
                # Repository and Pages hyperlinks in Markdown are documentation,
                # not runtime network requests. Keep scanning every other URL.
                if category == "external_url" and extension == ".md":
                    scan_line = APPROVED_DOCUMENTATION_URL.sub("", scan_line)
                if pattern.search(scan_line):
                    findings.append((category, os.path.relpath(path, ROOT), line_number))

if findings:
    for category, path, line in findings:
        print(f"REVIEW {category} {path}:{line}")
    print(f"STATIC_AUDIT=REVIEW findings={len(findings)}")
    sys.exit(1)

print("STATIC_AUDIT=PASS categories=credentials,private_keys,email,VIN_like,absolute_paths,external_urls,wasm_printable_strings")
