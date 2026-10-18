# -*- coding: utf-8 -*-
# make_chart.py -- generate docs/benchmark.svg with pure stdlib (no installs)
# two panels: fragment (node-dense, pool helps) vs stringy (long strings, pool ~neutral)
import os

DATA = [
    ("fragment_0.25", 0.20, 1.79, 2.36),
    ("fragment_1",    0.81, 7.62, 9.35),
    ("fragment_4",    3.25, 33.45, 37.72),
    ("fragment_8",    6.51, 60.45, 73.45),
    ("stringy_0.25",  3.84, 7.21, 8.06),
    ("stringy_1",     15.35, 30.35, 32.56),
    ("stringy_4",     61.40, 131.35, 130.46),
    ("stringy_8",     122.80, 269.56, 290.54),
]
C_POOL, C_NOPOOL = "#4f81bd", "#c0504d"

def esc(s):
    return s.replace("&", "&amp;").replace("<", "&lt;")

def panel_svg(x0, title, rows, speed_note):
    """one chart panel: rows = [(label, pool_ms, nopool_ms)]"""
    w, top, bottom = 400, 60, 330
    ymax = max(max(p, n) for _, p, n in rows) * 1.18
    n = len(rows)
    slot = w / n
    barw = slot * 0.34
    out = []
    # y gridlines
    for frac in (0.25, 0.5, 0.75, 1.0):
        y = bottom - (bottom - top) * frac
        out.append(f'<line x1="{x0}" y1="{y:.0f}" x2="{x0+w}" y2="{y:.0f}" stroke="#e0e0e0" stroke-width="1"/>')
        out.append(f'<text x="{x0-6}" y="{y+4:.0f}" font-size="11" fill="#666" text-anchor="end">{ymax*frac:.0f}</text>')
    # baseline
    out.append(f'<line x1="{x0}" y1="{bottom}" x2="{x0+w}" y2="{bottom}" stroke="#333" stroke-width="1.5"/>')
    # bars + labels
    for i, (label, pool, nopool) in enumerate(rows):
        cx = x0 + slot * i + slot / 2
        h1 = (bottom - top) * pool / ymax
        h2 = (bottom - top) * nopool / ymax
        out.append(f'<rect x="{cx-barw-2:.0f}" y="{bottom-h1:.0f}" width="{barw:.0f}" height="{h1:.0f}" fill="{C_POOL}"/>')
        out.append(f'<rect x="{cx+2:.0f}" y="{bottom-h2:.0f}" width="{barw:.0f}" height="{h2:.0f}" fill="{C_NOPOOL}"/>')
        out.append(f'<text x="{cx-barw/2-2:.0f}" y="{bottom-h1-4:.0f}" font-size="9.5" fill="{C_POOL}" text-anchor="middle">{pool:.1f}</text>')
        out.append(f'<text x="{cx+barw/2+2:.0f}" y="{bottom-h2-4:.0f}" font-size="9.5" fill="{C_NOPOOL}" text-anchor="middle">{nopool:.1f}</text>')
        out.append(f'<text x="{cx:.0f}" y="{bottom+16}" font-size="11" fill="#333" text-anchor="middle">{esc(label)}</text>')
        out.append(f'<text x="{cx:.0f}" y="{bottom+30}" font-size="10" fill="#888" text-anchor="middle">{rows[i][0].split("_")[1]}MB-equiv</text>')
    out.append(f'<text x="{x0+w/2:.0f}" y="34" font-size="14" font-weight="bold" fill="#222" text-anchor="middle">{title}</text>')
    out.append(f'<text x="{x0+w/2:.0f}" y="48" font-size="11" fill="#2e6da4" text-anchor="middle">{speed_note}</text>')
    return "\n".join(out)

svg = []
svg.append('<svg xmlns="http://www.w3.org/2000/svg" width="920" height="400" font-family="Segoe UI, Arial, sans-serif">')
svg.append('<rect width="920" height="400" fill="white"/>')
svg.append(panel_svg(70, "fragment: many small objects (pool wins)",
                     [(d[0], d[2], d[3]) for d in DATA[:4]],
                     "pool speedup: 1.13x - 1.32x"))
svg.append(panel_svg(500, "stringy: long strings (pool ~neutral)",
                     [(d[0], d[2], d[3]) for d in DATA[4:]],
                     "pool speedup: ~1.0x (bottleneck is string alloc)"))
# legend
svg.append(f'<rect x="70" y="356" width="14" height="14" fill="{C_POOL}"/>')
svg.append('<text x="90" y="368" font-size="12" fill="#333">memory pool</text>')
svg.append(f'<rect x="190" y="356" width="14" height="14" fill="{C_NOPOOL}"/>')
svg.append('<text x="210" y="368" font-size="12" fill="#333">plain new (no pool)</text>')
svg.append('<text x="905" y="368" font-size="11" fill="#888" text-anchor="end">Release /O2, avg of 10 parses</text>')
svg.append('<text x="460" y="392" font-size="11" fill="#666" text-anchor="middle">parse time (ms), y-axis scale differs between panels</text>')
svg.append('</svg>')

os.makedirs(r"D:\VS\cpp-cjson\docs", exist_ok=True)
with open(r"D:\VS\cpp-cjson\docs\benchmark.svg", "w") as f:
    f.write("\n".join(svg))
print("saved docs/benchmark.svg,", os.path.getsize(r"D:\VS\cpp-cjson\docs\benchmark.svg"), "bytes")
