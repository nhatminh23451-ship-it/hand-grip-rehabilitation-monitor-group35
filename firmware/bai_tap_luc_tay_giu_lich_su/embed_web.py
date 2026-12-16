from pathlib import Path

d = Path(__file__).resolve().parent
p = d / "bai_tap_luc_tay_giu_lich_su.ino"
s = p.read_text(encoding="utf-8")
html = (d / "web_ui.html").read_text(encoding="utf-8")
start = s.index('const char TRANG_WEB[] = R"HTML(')
end = s.index(')HTML";', start) + len(')HTML";')
assert ')HTML"' not in html
s = s[:start] + 'const char TRANG_WEB[] = R"HTML(\n' + html + ')HTML";' + s[end:]
p.write_text(s, encoding="utf-8")
print(f"Embedded {len(html)} characters")
