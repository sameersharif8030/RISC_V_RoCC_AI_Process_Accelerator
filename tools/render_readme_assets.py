"""Draw the README circuit-board SVGs; chart numbers come from results/."""
import csv
from pathlib import Path

from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.ttLib import TTFont

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "assets" / "readme"
BG, CREAM, ORANGE, TEAL, PINK = "#14102B", "#F2E9D0", "#FF6B35", "#2EC4B6", "#E0479E"
COPPER, COPPER_HI, CHIP, PIN = "#B8692F", "#F0A868", "#0B0918", "#C9C3B0"
FONT = TTFont("/usr/share/fonts/TTF/DejaVuSansMono-Bold.ttf" if Path(
    "/usr/share/fonts/TTF/DejaVuSansMono-Bold.ttf").exists()
    else "/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf")
GLYPHS, CMAP = FONT.getGlyphSet(), FONT.getBestCmap()
UPM = FONT["head"].unitsPerEm
BUS = (570, 600, 630)


def text(s, x, y, size, fill=CREAM, anchor="start"):
    """Text as paths, so it looks identical on every machine."""
    names = [CMAP.get(ord(c), CMAP[ord("?")]) for c in s]
    scale = size / UPM
    width = sum(GLYPHS[n].width for n in names) * scale
    x -= {"start": 0, "middle": width / 2, "end": width}[anchor]
    parts, pos = [], 0
    for n in names:
        pen = SVGPathPen(GLYPHS)
        GLYPHS[n].draw(pen)
        parts.append(f'<path transform="translate({pos} 0)" d="{pen.getCommands()}"/>')
        pos += GLYPHS[n].width
    return (f'<g fill="{fill}" transform="translate({x:.1f} {y}) '
            f'scale({scale:.5f} {-scale:.5f})">{"".join(parts)}</g>')


def trace(d, pulse=TEAL, delay=0.0):
    """A copper trace with a signal pulse travelling along it."""
    base = 'fill="none" stroke-linejoin="round" stroke-linecap="round"'
    return (f'<path d="{d}" {base} stroke="{COPPER}" stroke-width="6"/>'
            f'<path d="{d}" {base} stroke="{COPPER_HI}" stroke-width="1.5"/>'
            f'<path class="p" style="animation-delay:-{delay}s" d="{d}" {base} '
            f'stroke="{pulse}" stroke-width="3.5"/>')


def via(x, y):
    return (f'<circle cx="{x}" cy="{y}" r="8" fill="{COPPER_HI}"/>'
            f'<circle cx="{x}" cy="{y}" r="3" fill="{BG}"/>')


def chip(x, y, w, h, lines, accent=ORANGE, size=18):
    """An IC package: pins, body, pin-1 dot and a label."""
    out = []
    for px in range(x + 14, x + w - 12, 22):
        for py in (y - 8, y + h):
            out.append(f'<rect x="{px}" y="{py}" width="9" height="8" fill="{PIN}"/>')
    out.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="7" fill="{CHIP}" '
               f'stroke="{accent}" stroke-width="2"/>')
    out.append(f'<circle cx="{x + 13}" cy="{y + 13}" r="4" fill="{accent}"/>')
    top = y + h / 2 - (len(lines) - 1) * size * 0.75 + size * 0.36
    for i, line in enumerate(lines):
        out.append(text(line, x + w / 2, top + i * size * 1.5,
                        size if i == 0 else size * 0.72,
                        CREAM if i == 0 else TEAL, "middle"))
    return "".join(out)


def svg(name, height, body, title):
    style = ('.p{stroke-dasharray:14 186;animation:run 3s linear infinite}'
             '@keyframes run{from{stroke-dashoffset:200}to{stroke-dashoffset:0}}'
             '.g{animation:grid 2s linear infinite}'
             '@keyframes grid{from{transform:translateY(0)}to{transform:translateY(24px)}}'
             '@media (prefers-reduced-motion:reduce){.p,.g{animation:none}}')
    grain = ('<filter id="n" x="0" y="0" width="100%" height="100%">'
             '<feTurbulence type="fractalNoise" baseFrequency=".8" numOctaves="2" '
             'stitchTiles="stitch"/><feColorMatrix type="saturate" values="0"/></filter>'
             '<pattern id="dots" width="24" height="24" patternUnits="userSpaceOnUse">'
             f'<circle cx="2" cy="2" r="1.3" fill="{TEAL}" opacity=".22"/></pattern>')
    (OUT / f"{name}.svg").write_text(
        f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1200 {height}" '
        f'width="1200" height="{height}" role="img" aria-label="{title}">'
        f'<title>{title}</title><style>{style}</style><defs>{grain}</defs>'
        f'<rect width="1200" height="{height}" fill="{BG}"/>'
        f'<rect width="1200" height="{height}" fill="url(#dots)"/>{body}'
        f'<rect width="1200" height="{height}" filter="url(#n)" opacity=".13"/></svg>\n',
        encoding="utf-8")


def hero():
    b = [('<clipPath id="sun"><rect width="1200" height="190"/></clipPath>'
          f'<linearGradient id="s" x1="0" y1="0" x2="0" y2="1"><stop stop-color="{ORANGE}"/>'
          f'<stop offset="1" stop-color="{PINK}"/></linearGradient>'
          '<g clip-path="url(#sun)"><circle cx="600" cy="185" r="160" fill="url(#s)"/>')]
    for y, h in ((95, 3), (118, 5), (141, 7), (165, 9)):
        b.append(f'<rect x="420" y="{y}" width="360" height="{h}" fill="{BG}"/>')
    b.append(f'</g><clipPath id="floor"><rect y="320" width="1200" height="120"/></clipPath>'
             f'<g clip-path="url(#floor)" stroke="{PINK}" opacity=".5"><g class="g">')
    b += [f'<line x1="0" x2="1200" y1="{y}" y2="{y}"/>' for y in range(296, 465, 24)]
    b.append('</g>')
    b += [f'<line x1="600" y1="250" x2="{x}" y2="440"/>' for x in range(-600, 1801, 120)]
    b.append('</g>')
    b.append(chip(290, 190, 620, 110, [""]))
    b.append(text("rocc-clean", 600, 250, 50, anchor="middle"))
    b.append(text("RISC-V RoCC-style INT8 accelerator", 600, 282, 21, TEAL, "middle"))
    for i, y in enumerate((215, 245, 275)):
        x = 60 + i * 30
        b.append(trace(f"M290 {y} H{x + 30} L{x} {y + 30} V380", TEAL, i))
        b.append(trace(f"M910 {y} H{1170 - x} L{1200 - x} {y + 30} V380", ORANGE, i + .5))
        b += [via(x, 380), via(1200 - x, 380)]
    b += [trace(f"M{x} 308 V440", TEAL, i * .4) + via(x, 340) for i, x in enumerate(BUS)]
    svg("hero", 440, "".join(b), "rocc-clean: RISC-V RoCC-style INT8 AI accelerator")


def section(ref, slug, title):
    b = [trace(f"M{x} 0 V34", TEAL, i * .4) for i, x in enumerate(BUS)]
    b.append(chip(360, 38, 480, 66, [title], size=28))
    b.append(text(ref, 335, 80, 18, COPPER_HI, "end"))
    for i, y in enumerate((55, 71, 87)):
        b.append(trace(f"M840 {y} H{930 + i * 24} L{960 + i * 24} {y + 18} H1150", ORANGE, i))
        b.append(via(1150, y + 18))
    b += [trace(f"M{x} 112 V140", TEAL, i * .4 + .3) + via(x, 122) for i, x in enumerate(BUS)]
    svg(slug, 140, "".join(b), title)


def link():
    b = [trace(f"M{x} 0 V70", TEAL, i * .4) for i, x in enumerate(BUS)]
    svg("link", 70, "".join(b), "copper bus to the next section")


def architecture():
    b = [trace("M300 120 H450", ORANGE), trace("M450 165 H300", TEAL, 1),
         trace("M160 215 V370", TEAL, .5), trace("M300 415 H450", ORANGE, 1.5),
         trace("M575 210 V370", PINK), trace("M700 415 H850", TEAL, .8),
         trace("M975 370 V210", ORANGE, .2), trace("M850 165 H700", TEAL, 2)]
    b += [chip(40, 75, 260, 140, ["RV32IM CORE", "custom-0 (0x0B)"]),
          chip(450, 75, 250, 135, ["DECODE + FSM", "perf counters"], TEAL),
          chip(850, 75, 300, 135, ["POST-PROCESS", "bias, shift, ReLU", "saturate INT8"], PINK),
          chip(40, 370, 260, 90, ["MEMORY", "32 KiB unified"], TEAL),
          chip(450, 370, 250, 90, ["DMA + SPAD", "4096 x 32-bit"]),
          chip(850, 370, 300, 90, ["4x4 MAC ARRAY", "output-stationary"])]
    b += [text("cmd", 375, 105, 15, anchor="middle"), text("resp", 375, 190, 15, anchor="middle"),
          text("load / store", 175, 300, 15), text("DMA read", 375, 395, 15, anchor="middle"),
          text("control", 590, 295, 15), text("operands", 775, 395, 15, anchor="middle"),
          text("INT32 sums", 960, 295, 15, anchor="end"),
          text("INT8 out", 775, 145, 15, anchor="middle")]
    svg("architecture", 500, "".join(b), "System block diagram")


def rows():
    with open(ROOT / "results/phase6/summary.csv", newline="", encoding="utf-8") as f:
        data = [r for r in csv.DictReader(f) if r["dataset"] == "mnist"]
    return {(r["mode"], int(r["latency"]), int(r["n_images"])): r for r in data}


def speedup():
    r, b = rows(), [text("SPEEDUP vs CPU ONLY (MNIST, simulation)", 40, 45, 22)]
    for i, lat in enumerate((1, 10, 50)):
        value = (float(r["scalar", lat, 1000]["fw_cycles_per_sample"])
                 / float(r["accel", lat, 1000]["fw_cycles_per_sample"]))
        y = 75 + i * 60
        b.append(text(f"latency {lat}", 40, y + 26, 18, TEAL))
        b.append(f'<rect x="210" y="{y}" width="{value * 80:.0f}" height="36" fill="{ORANGE}"/>')
        b.append(text(f"{value:.2f}x", 225 + value * 80, y + 26, 20))
    svg("speedup", 270, "".join(b), "Speedup at memory latency 1, 10 and 50")


def cycles():
    row = rows()["accel", 1, 10000]
    total = float(row["fw_cycles_per_sample"])
    parts = [("MAC", "mac_per_sample", PINK), ("DMA", "dma_per_sample", ORANGE),
             ("Other accel", "other_accel_per_sample", TEAL),
             ("Host CPU", "host_overhead_per_sample", CREAM)]
    b = [text(f"WHERE {total:,.1f} CYCLES GO (per image, latency 1)", 40, 45, 22)]
    x = 40.0
    for i, (label, key, colour) in enumerate(parts):
        v = float(row[key])
        w = 1120 * v / total
        b.append(f'<rect x="{x:.1f}" y="70" width="{w:.1f}" height="50" fill="{colour}"/>')
        x += w
        lx = 40 + i * 285
        b.append(f'<rect x="{lx}" y="145" width="14" height="14" fill="{colour}"/>')
        b.append(text(label, lx + 24, 158, 17))
        b.append(text(f"{v:,.1f} ({100 * v / total:.1f}%)", lx + 24, 184, 15, TEAL))
    svg("cycles", 210, "".join(b), "Cycle breakdown per image")


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    hero()
    for i, (slug, title) in enumerate([
            ("s-results", "RESULTS"), ("s-arch", "ARCHITECTURE"),
            ("s-isa", "INSTRUCTIONS"), ("s-physical", "PHYSICAL DESIGN"),
            ("s-run", "REPRODUCE"), ("s-limits", "LIMITATIONS")], 1):
        section(f"U{i}", slug, title)
    link()
    architecture()
    speedup()
    cycles()


if __name__ == "__main__":
    main()
