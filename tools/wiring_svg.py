"""Extract the wiring diagram from docs/wiring.html into a standalone, theme-aware SVG.

Usage: python tools/wiring_svg.py docs/wiring.html docs/wiring.svg
"""
import re
import sys

html = open(sys.argv[1], encoding='utf-8').read()
svg = re.search(r'<svg .*?</svg>', html, re.S).group(0)
svg = re.sub(r'\s*<!--.*?-->', '', svg)

STYLE = """
<title>BongoCat wiring</title>
<style>
svg{--bg:#ffffff;--ink:#121614;--dim:#5b645f;--panel:#f3f6f4;--v33:#d4202f;--gnd:#121614;--sig:#1747c8;--i2c:#c27200;--sen:#7b3fc4;color:var(--ink)}
@media (prefers-color-scheme:dark){svg{--bg:#0d1210;--ink:#e7ece9;--dim:#9aa59f;--panel:#151c18;--v33:#ff5a5f;--gnd:#cfd6d2;--sig:#7aa2ff;--i2c:#f2b33d;--sen:#c59cff}}
text{font-family:"JetBrains Mono",Consolas,ui-monospace,monospace;font-size:13px;fill:currentColor}
.s{font-size:11px}
.t{font-family:Inter,"Segoe UI",system-ui,sans-serif;font-weight:600;font-size:13px}
.n{font-family:Inter,"Segoe UI",system-ui,sans-serif;font-size:12px;fill:var(--dim)}
.w{fill:none;stroke-width:3;stroke-linejoin:round;stroke-linecap:round}
.v33{stroke:var(--v33)}.gnd{stroke:var(--gnd)}.sig{stroke:var(--sig)}.i2c{stroke:var(--i2c)}.sen{stroke:var(--sen)}
.dv33{fill:var(--v33)}.dgnd{fill:var(--gnd)}
.mod{fill:var(--panel);stroke:var(--ink);stroke-width:1.5}
.pad{fill:#c9a24a}
.bd text{fill:#f1f4f2}.bd .s{fill:#a9b4ae}.bd .off{opacity:.45}
</style>"""

_, _, w, h = re.search(r'viewBox="([^"]+)"', svg).group(1).split()
head, rest = svg.split('>', 1)
head = head.replace('<svg ', f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" ', 1)
svg = head + '>' + STYLE + f'\n<rect width="{w}" height="{h}" fill="var(--bg)"/>' + rest

with open(sys.argv[2], 'w', encoding='utf-8', newline='\n') as f:
    f.write(svg + '\n')
