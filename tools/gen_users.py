"""Sinh firmware/Core/Src/app_users_db.c từ data/users.txt.

Cách dùng (chạy từ thư mục gốc repo):
    python tools/gen_users.py
    python tools/gen_users.py --out AlcoholMeter/Core/Src/app_users_db.c   # ghi thẳng vào dự án

Định dạng users.txt: mỗi dòng "UID_HEX;Họ tên", UID 4 byte (8 ký tự hex), dòng '#' là chú thích.
"""
import argparse
import pathlib
import re
import sys
import unicodedata

ROOT = pathlib.Path(__file__).resolve().parent.parent


def c_string(s: str) -> str:
    """Chuỗi C an toàn: escape \\ và ", giữ nguyên UTF-8."""
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'


def main() -> int:
    # Console Windows mặc định cp1252 không in được tiếng Việt
    for stream in (sys.stdout, sys.stderr):
        if hasattr(stream, "reconfigure"):
            stream.reconfigure(encoding="utf-8", errors="replace")
    ap = argparse.ArgumentParser()
    ap.add_argument("--src", default=str(ROOT / "data" / "users.txt"))
    ap.add_argument("--out", default=str(ROOT / "firmware" / "Core" / "Src" / "app_users_db.c"))
    args = ap.parse_args()

    text = pathlib.Path(args.src).read_text(encoding="utf-8-sig")
    rows, seen = [], set()
    for no, raw in enumerate(text.splitlines(), 1):
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        if ";" not in line:
            print(f"Dòng {no}: thiếu dấu ';' -> {raw!r}", file=sys.stderr)
            return 1
        uid, name = (p.strip() for p in line.split(";", 1))
        uid = uid.replace(" ", "").replace(":", "").upper()
        if not re.fullmatch(r"[0-9A-F]{8}", uid):
            print(f"Dòng {no}: UID phải là 8 ký tự hex (4 byte) -> {uid!r}", file=sys.stderr)
            return 1
        if uid in seen:
            print(f"Dòng {no}: UID {uid} bị trùng", file=sys.stderr)
            return 1
        seen.add(uid)
        # NFC: dạng dựng sẵn (precomposed) để font TouchGFX có đủ glyph
        name = unicodedata.normalize("NFC", name)
        b = bytes.fromhex(uid)
        rows.append("  {{ {{{}}}, {} }},".format(", ".join(f"0x{x:02X}" for x in b), c_string(name)))

    if not rows:
        print("users.txt không có dòng dữ liệu nào", file=sys.stderr)
        return 1

    out = (
        "/* FILE TỰ SINH bởi tools/gen_users.py từ data/users.txt – KHÔNG SỬA TAY. */\n"
        '#include "app_users_db.h"\n\n'
        "const UserEntry g_users[] = {\n" + "\n".join(rows) + "\n};\n"
        "const int g_userCount = (int)(sizeof(g_users) / sizeof(g_users[0]));\n"
    )
    out_path = pathlib.Path(args.out)
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text(out, encoding="utf-8", newline="\n")
    print(f"Đã sinh {len(rows)} thẻ -> {out_path}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
