#!/usr/bin/env python3
from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

try:
    import pefile
except ImportError:
    sys.exit("error: pefile is required -> pip install pefile")

SYMBOLS_H = Path(__file__).resolve().parent.parent / "include" / "Symbols.h"
MULTI_OK = {"kCbMethodName"}

_DECL = re.compile(r"inline\s+constexpr\s+(SignatureView|RelRef)\s+(\w+)\s*=(.*?);", re.DOTALL)
_QUOTED = re.compile(r'"([^"]*)"')


def parse_signatures(header: Path) -> list[tuple[str, str]]:
    text = header.read_text(encoding="utf-8")
    out = []
    for m in _DECL.finditer(text):
        name = m.group(2)
        pattern = "".join(_QUOTED.findall(m.group(3))).strip()
        if pattern:
            out.append((name, pattern))
    return out


def compile_pattern(pattern: str) -> re.Pattern[bytes]:
    raw = bytearray()
    for tok in pattern.split():
        raw += b"." if tok == "??" else re.escape(bytes([int(tok, 16)]))
    return re.compile(bytes(raw), re.DOTALL)


def text_section(dll: Path) -> bytes:
    pe = pefile.PE(str(dll), fast_load=True)
    for s in pe.sections:
        if s.Name.rstrip(b"\x00") == b".text":
            return s.get_data()
    raise RuntimeError(f"{dll}: no .text section")


def count(data: bytes, rx: re.Pattern[bytes]) -> int:
    n = 0
    for _ in rx.finditer(data):
        n += 1
        if n > 4:  # we only care about 0 / 1 / many
            break
    return n


def main() -> int:
    ap = argparse.ArgumentParser(description="Verify Symbols.h signatures against QQNT.dll build(s).")
    ap.add_argument("dlls", nargs="+", type=Path, help="one or more QQNT.dll files")
    args = ap.parse_args()

    sigs = [(name, compile_pattern(pat)) for name, pat in parse_signatures(SYMBOLS_H)]
    print(f"{len(sigs)} signatures parsed from {SYMBOLS_H.name}\n")

    versions = []
    texts = {}
    for dll in args.dlls:
        tag = (re.search(r"\d{4,6}", str(dll)) or re.search(r"[^/\\]+$", str(dll))).group(0)
        versions.append(tag)
        texts[tag] = text_section(dll)

    header = "signature".ljust(28) + "".join(v.rjust(9) for v in versions) + "  verdict"
    print(header)
    print("-" * len(header))

    failures = 0
    for name, rx in sigs:
        counts = {v: count(texts[v], rx) for v in versions}
        ok = all((c >= 1 if name in MULTI_OK else c == 1) for c in counts.values())
        if not ok:
            failures += 1
        note = "" if name not in MULTI_OK else " (multi-copy ok)"
        print(name.ljust(28) + "".join(str(counts[v]).rjust(9) for v in versions) +
              ("  OK" + note if ok else "  **FAIL**"))

    print(f"\n{failures} signature(s) failed to resolve uniquely." if failures
          else "\nAll signatures resolve uniquely in every version.")
    return 1 if failures else 0


if __name__ == "__main__":
    raise SystemExit(main())
