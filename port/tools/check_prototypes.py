#!/usr/bin/env python3
"""
Find calls that x86 would pass differently than the PS1 did.

The decomp's files may declare a function in another way than it is defined.
With whole integers and pointers nothing changes, but a float is returned in
another register, an f64 takes twice an f32's room, and of a u8 only 8 bits are
right. Lists each function whose
declarations and definition do not agree on where those are, and the calls
without any prototype.

usage: check_prototypes.py <decomp root>
"""
import re
import sys
from pathlib import Path

REAL = {"f32": "f32", "float": "f32", "f64": "f64", "double": "f64"}
# only their low bits are passed, or returned: the PS1's compiler gave whole registers
NARROW = {"u8": "u8", "s8": "s8", "char": "s8", "u16": "u16", "s16": "s16", "short": "s16"}


def kind(text, is_return=False):
    text = re.sub(r"\b(extern|static|inline|const|volatile)\b", "", text).strip()
    if "*" in text or "(" in text or "[" in text:
        return "i"
    word = text.split()[0] if text.split() else ""
    if word in ("Point", "Vec", "Vector") and not is_return:
        return word
    return REAL.get(word) or NARROW.get(word, "i")


def split(params):
    out, depth, cur = [], 0, ""
    for c in params:
        depth += (c == "(") - (c == ")")
        if c == "," and depth == 0:
            out.append(cur)
            cur = ""
        else:
            cur += c
    out.append(cur)
    return out


def main():
    root = Path(sys.argv[1])
    decls, defs, bodies = {}, {}, {}
    pat = re.compile(r"^((?:extern |static |inline |const )*[A-Za-z_]\w*[ \t*]+(?:\w+[ \t*]+)*)\b(func_8[0-9A-F]{7})\s*\(((?:[^()]|\([^()]*\))*)\)\s*([;{])", re.M)
    for p in sorted(root.glob("include/**/*.h")) + sorted(root.glob("src/**/*.c")):
        text = re.sub(r"/\*.*?\*/", "", p.read_text(encoding="latin-1"), flags=re.S)
        for m in pat.finditer(text):
            if m.group(1).split()[0] in ("return", "else"):
                continue
            ps = [] if m.group(3).strip() in ("", "void") else [kind(x) for x in split(m.group(3))]
            where = f"{p.relative_to(root)}:{text.count(chr(10), 0, m.start()) + 1}"
            entry = (kind(m.group(1), True), tuple(ps), where, m.group(3).strip() == "")
            # overlays share their addresses: a name belongs to one of them
            addr = int(m.group(2)[5:], 16)
            key = (m.group(2), p.parent.name if 0x800C04B0 <= addr < 0x800E0640 else "")
            (defs if m.group(4) == "{" else decls).setdefault(key, []).append(entry)
    bad = 0
    for key, ds in sorted(defs.items()):
        ret, ps, where, _ = ds[0]
        for r, q, w, empty in decls.get(key, []) + ds[1:]:
            # an argument read as the narrower of the two is right either way
            real = r != ret or (not empty and any(a != b and (b != "i" or a in REAL.values()) for a, b in zip(ps, q)))
            more = not empty and len(q) != len(ps) and any(x in REAL.values() for x in ps + q)
            if real or more:
                bad += 1
                print(f"{key[0]}: {where} {ret}{ps} but {w} {r}{q}")
    exe = {k[0] for k in defs}
    for key in decls:
        if key[1] and key not in defs and key[1] != "slus_009.97":
            print("not defined:", key[0], decls[key][0][2])
    print(f"{len(defs)} functions, {bad} that differ")
    if len(sys.argv) > 2:
        for f in sys.argv[2:]:
            print(f, [d for k, d in defs.items() if k[0] == f])
    return bad


if __name__ == "__main__":
    sys.exit(1 if main() else 0)
