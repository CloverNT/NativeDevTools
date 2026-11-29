#!/usr/bin/env python3

from __future__ import annotations

import argparse
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
HEADERS = {
    "windows-x64": ROOT / "include" / "symbols" / "Windows.x64.h",
    "windows-arm64": ROOT / "include" / "symbols" / "Windows.arm64.h",
    "linux-x64": ROOT / "include" / "symbols" / "Linux.x64.h",
}
MULTI_OK = {"kCbMethodName"}

_DECL = re.compile(r"inline\s+constexpr\s+(SignatureView|RelRef|ImmRef|BytePatch)\s+(\w+)\s*=(.*?);", re.DOTALL)
_QUOTED = re.compile(r'"([^"]*)"')


def parse_header(header: Path) -> list[dict]:
    text = header.read_text(encoding="utf-8")
    out = []
    for m in _DECL.finditer(text):
        kind, name, body = m.group(1), m.group(2), m.group(3)
        quoted = _QUOTED.findall(body)
        pattern = "".join(quoted).strip()
        if not pattern:
            continue
        rest = body[body.rfind('"') + 1:]
        nums = [int(x, 0) for x in re.findall(r"(?<![\w.])(0x[0-9A-Fa-f]+|\d+)(?![\w.])", rest)]
        entry = {"type": kind, "name": name, "pattern": pattern}
        if kind == "RelRef":
            entry["rel"] = nums[0]
            entry["ref"] = (re.search(r"Ref::(\w+)", rest) or re.match("(.)", "Rel32")).group(1)
            if entry["ref"] == "R":
                entry["ref"] = "Rel32"
            entry["rel2"] = nums[1] if len(nums) > 1 else 0
        elif kind == "ImmRef":
            entry["rel"] = nums[0]
            entry["imm"] = (re.search(r"Imm::(\w+)", rest) or re.match("(.*)", "Disp32")).group(1)
        elif kind == "BytePatch":
            entry["rel"], entry["len"] = nums[0], nums[1]
        out.append(entry)
    return out


def compile_pattern(pattern: str) -> re.Pattern[bytes]:
    raw = []
    for tok in pattern.split():
        if tok in ("?", "??"):
            raw.append(b".")
        elif tok[0] == "?":
            lo = int(tok[1], 16)
            raw.append(b"[" + b"".join(re.escape(bytes([(h << 4) | lo])) for h in range(16)) + b"]")
        elif tok[1] == "?":
            hi = int(tok[0], 16) << 4
            raw.append(b"[" + re.escape(bytes([hi])) + b"-" + re.escape(bytes([hi | 15])) + b"]")
        else:
            raw.append(re.escape(bytes([int(tok, 16)])))
    return re.compile(b"".join(raw), re.DOTALL)


def text_section(path: Path) -> tuple[bytes, int]:
    data = path.read_bytes()
    if data[:2] == b"MZ":
        try:
            import pefile
        except ImportError:
            sys.exit("error: pefile is required for PE files -> pip install pefile")
        pe = pefile.PE(data=data, fast_load=True)
        for s in pe.sections:
            if s.Name.rstrip(b"\x00") == b".text":
                return s.get_data(), pe.OPTIONAL_HEADER.ImageBase + s.VirtualAddress
        raise RuntimeError(f"{path}: no .text section")
    try:
        import lief
        s = lief.parse(str(path)).get_section(".text")
        return bytes(s.content), s.virtual_address
    except ImportError:
        pass
    try:
        from elftools.elf.elffile import ELFFile
    except ImportError:
        sys.exit("error: lief or pyelftools is required for ELF files -> pip install lief")
    with path.open("rb") as f:
        s = ELFFile(f).get_section_by_name(".text")
        return s.data(), s["sh_addr"]


def sext(v: int, bits: int) -> int:
    return v - (1 << bits) if v & (1 << (bits - 1)) else v


def lo12(word: int) -> int | None:
    if (word & 0x7F800000) == 0x11000000:  # ADD (immediate)
        return ((word >> 10) & 0xFFF) << (12 if (word >> 22) & 1 else 0)
    if (word & 0x3B000000) == 0x39000000:  # LDR/STR (unsigned immediate)
        return ((word >> 10) & 0xFFF) << (word >> 30)
    return None


def decode(entry: dict, text: bytes, va: int, off: int) -> str:
    t = entry["type"]
    rel = entry.get("rel", 0)
    if t == "RelRef":
        if entry["ref"] == "Rel32":
            return hex(va + off + rel + 4 + struct.unpack_from("<i", text, off + rel)[0])
        w = struct.unpack_from("<I", text, off + rel)[0]
        if entry["ref"] == "Bl":
            if (w & 0x7C000000) != 0x14000000:
                return "not a B/BL!"
            return hex(va + off + rel + sext(w & 0x3FFFFFF, 26) * 4)
        if (w & 0x9F000000) != 0x90000000:
            return "not an ADRP!"
        page = ((va + off + rel) & ~0xFFF) + (sext(((w >> 5) & 0x7FFFF) << 2 | ((w >> 29) & 3), 21) << 12)
        low = lo12(struct.unpack_from("<I", text, off + entry["rel2"])[0])
        return "bad lo12 insn!" if low is None else hex(page + low)
    if t == "ImmRef":
        if entry["imm"] == "Disp32":
            return hex(struct.unpack_from("<i", text, off + rel)[0] & 0xFFFFFFFFFFFFFFFF if False else
                       struct.unpack_from("<i", text, off + rel)[0])
        low = lo12(struct.unpack_from("<I", text, off + rel)[0])
        return "not an LDR/STR!" if low is None else hex(low)
    if t == "BytePatch":
        return text[off + rel:off + rel + entry["len"]].hex(" ").upper()
    return ""


def main() -> int:
    ap = argparse.ArgumentParser(description="Verify a platform symbol header against QQ binaries.")
    ap.add_argument("platform", choices=sorted(HEADERS))
    ap.add_argument("binaries", nargs="+", type=Path)
    args = ap.parse_args()

    header = HEADERS[args.platform]
    entries = parse_header(header)
    print(f"{len(entries)} anchors parsed from {header.relative_to(ROOT)}\n")

    texts = {}
    for b in args.binaries:
        tag = (re.search(r"\d{4,6}", str(b)) or re.search(r"[^/\\]+$", str(b))).group(0)
        texts[tag] = text_section(b)

    header_line = "anchor".ljust(28) + "".join(v.rjust(9) for v in texts) + "  verdict / decoded (first binary)"
    print(header_line)
    print("-" * len(header_line))
    failures = 0
    for e in entries:
        rx = compile_pattern(e["pattern"])
        counts, first = {}, None
        for tag, (text, va) in texts.items():
            hits = []
            for m in rx.finditer(text):
                hits.append(m.start())
                if len(hits) > 4:
                    break
            counts[tag] = len(hits)
            if first is None and hits:
                first = decode(e, text, va, hits[0]) or hex(va + hits[0])
        ok = all((c >= 1 if e["name"] in MULTI_OK else c == 1) for c in counts.values())
        failures += 0 if ok else 1
        print(e["name"].ljust(28) + "".join(str(c).rjust(9) for c in counts.values()) +
              ("  OK  " if ok else "  **FAIL**  ") + (first or ""))
    print(f"\n{failures} anchor(s) failed to resolve uniquely." if failures
          else "\nAll anchors resolve uniquely in every binary.")
    return 1 if failures else 0


if __name__ == "__main__":
    raise SystemExit(main())
