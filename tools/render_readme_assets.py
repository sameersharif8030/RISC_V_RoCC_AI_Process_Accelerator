"""Draw the README SVGs (GDSII layer palette); chart numbers come from results/."""
import csv
from html import escape
from pathlib import Path

from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.ttLib import TTFont

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "assets" / "readme"
THEMES = {
    "dark": {"bg": "#111318", "line": "#232A36", "m2": "#3B82F6", "diff": "#10B981",
             "poly": "#D97706", "ink": "#E5E7EB"},
    "light": {"bg": "#F8FAFC", "line": "#CBD5E1", "m2": "#1D4ED8", "diff": "#047857",
              "poly": "#B45309", "ink": "#0F172A"},
}
C = dict(THEMES["dark"])
_FONT = "DejaVuSansMono-Bold.ttf"
FONT = TTFont(next(p for p in (Path("/usr/share/fonts/TTF") / _FONT,
                               Path("/usr/share/fonts/truetype/dejavu") / _FONT)
                   if p.exists()))
GLYPHS, CMAP = FONT.getGlyphSet(), FONT.getBestCmap()
UPM = FONT["head"].unitsPerEm


def text(s, x, y, size, fill="ink", anchor="start"):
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
    return (f'<g fill="{C[fill]}" transform="translate({x:.1f} {y}) '
            f'scale({scale:.5f} {-scale:.5f})">{"".join(parts)}</g>')


def rect(x, y, w, h, fill="none", stroke="none", sw=2):
    return (f'<rect x="{x:.1f}" y="{y:.1f}" width="{w:.1f}" height="{h:.1f}" '
            f'fill="{C.get(fill, fill)}" stroke="{C.get(stroke, stroke)}" stroke-width="{sw}"/>')


def via(x, y, s=10):
    return rect(x - s / 2, y - s / 2, s, s, "poly")


def wire(d, colour="m2", flow=False):
    """Manhattan route; flow adds a moving dash that shows data direction."""
    out = f'<path d="{d}" fill="none" stroke="{C[colour]}" stroke-width="2.5"/>'
    if flow:
        out += f'<path class="f" d="{d}" fill="none" stroke="{C["ink"]}" stroke-width="2.5"/>'
    return out


def corners(w, h):
    return "".join(wire(d, "line") for d in (
        "M6 26V6H26", f"M{w - 26} 6H{w - 6}V26", f"M6 {h - 26}V{h - 6}H26",
        f"M{w - 26} {h - 6}H{w - 6}V{h - 26}"))


def svg(name, width, height, draw, title):
    title = escape(title)
    for theme, colours in THEMES.items():
        C.update(colours)
        style = ('.f{stroke-dasharray:6 90;animation:f 2.4s linear infinite}'
                 '@keyframes f{to{stroke-dashoffset:-96}}'
                 '@media (prefers-reduced-motion:reduce){.f{animation:none;opacity:0}}')
        grid = ('<pattern id="g" width="24" height="24" patternUnits="userSpaceOnUse">'
                f'<path d="M24 0H0V24" fill="none" stroke="{C["line"]}" opacity=".45"/></pattern>')
        (OUT / f"{name}-{theme}.svg").write_text(
            f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {width} {height}" '
            f'width="{width}" height="{height}" role="img" aria-label="{title}">'
            f'<title>{title}</title><style>{style}</style><defs>{grid}</defs>'
            f'{rect(0, 0, width, height, "bg")}{rect(0, 0, width, height, "url(#g)")}'
            f'{draw()}</svg>\n', encoding="utf-8")


def hero():
    css = (".w{animation:w 3.2s linear infinite}.r{animation:r 3.2s linear infinite}"
           "@keyframes w{0%{transform:translateX(0);opacity:0}10%,90%{opacity:1}"
           "100%{transform:translateX(610px);opacity:0}}"
           "@keyframes r{0%{transform:translateX(0);opacity:0}10%,90%{opacity:1}"
           "100%{transform:translateX(-610px);opacity:0}}"
           ".s{animation:s 3.6s linear infinite}"
           "@keyframes s{0%,100%{opacity:.35;filter:none}"
           "6%{opacity:1;filter:drop-shadow(0 0 5px #10B981)}20%{opacity:.35;filter:none}}"
           "@media (prefers-reduced-motion:reduce){.w,.r{display:none}.s{animation:none}}")
    b = [f"<style>{css}</style>",
         rect(10, 10, 1180, 300, stroke="line"), rect(80, 70, 1040, 180, stroke="line")]
    for i in range(40):
        x, colour = 60 + i * 27.5, "m2" if i % 4 == 1 else "line"
        b += [rect(x, 20, 14, 18, colour), rect(x, 282, 14, 18, colour)]
    for i in range(6):
        y, colour = 82 + i * 28, "m2" if i % 2 else "line"
        b += [rect(20, y, 18, 14, colour), rect(1162, y, 18, 14, colour)]
    b += [wire("M50 52H1150V268H50Z", "diff", True), wire("M58 60H1142V260H58Z", "m2", True)]
    b += [via(x, 52, 8) for x in range(122, 1100, 110)]
    b += [via(x, 260, 8) for x in range(177, 1100, 110)]
    # Packet lanes, hidden behind the title block.
    b.append('<mask id="t"><rect width="1200" height="320" fill="#fff"/>'
             '<rect x="325" y="135" width="570" height="69" fill="#000"/></mask><g mask="url(#t)">')
    for i in range(8):
        y = 90 + i * 20
        back = i % 2 == 0
        colour, cls = ("diff", "r") if back else ("poly", "w")
        b.append(f'<path d="M300 {y}H918" stroke="{C[colour]}" stroke-dasharray="4 5" '
                 'opacity=".3"/>')
        for k in range(2):
            start = 908 if back else 300
            delay = k * 1.6 + (i * 0.37) % 1.6
            b.append(f'<g class="{cls}" opacity="0" style="animation-delay:-{delay:.2f}s">'
                     f'{rect(start, y - 4.5, 9, 9, colour)}</g>')
    b.append("</g>")
    # Scratchpad stripes light up one at a time within each group of three.
    for col in range(3):
        for row, top in enumerate((82, 162)):
            for k in range(3):
                delay = 3.6 - (k * 0.3 + col * 0.9 + row * 0.45)
                b.append(f'<g class="s" style="animation-delay:-{delay % 3.6:.2f}s">'
                         f'{rect(105 + col * 40 + k * 10, top, 7, 74, "diff" if k < 2 else "m2")}</g>')
    for r in range(8):
        for col in (232, 268):
            b.append(rect(col, 84 + r * 20, 28, 11, "diff" if r % 3 else "m2"))
    for r in range(4):
        y = 95 + r * 40
        b += [wire(f"M925 {y}H1090", "m2", True), wire(f"M{940 + r * 45} 82V232", "m2")]
    for r in range(4):
        for col in range(4):
            x, y = 925 + col * 45, 82 + r * 40
            b += [rect(x, y, 30, 27, "line", "poly"), via(x + 30, y + 27, 7)]
    b += [text("RoCC AI MAC CoProcessor", 610, 170, 37, anchor="middle"),
          text("RISC-V RoCC-style INT8 accelerator", 610, 200, 19, anchor="middle")]
    return "".join(b)


def spec():
    cells = [("ISA", "RV32IM + custom-0", "m2"), ("ARRAY", "4x4 INT8", "poly"),
             ("MEM", "32K + 16K SPAD", "diff"), ("BIT-EXACT", "30,000/30,000", "diff")]
    b = []
    for i, (k, v, colour) in enumerate(cells):
        x = 10 + i * 297
        b += [wire(f"M{x} 26V10H{x + 16}", colour), wire(f"M{x + 273} 80H{x + 289}V64", colour),
              rect(x + 8, 18, 273, 54, stroke="line"),
              text(k, x + 144, 40, 14, colour, "middle"),
              text(v, x + 144, 64, 20, anchor="middle")]
    return "".join(b)


def nav(field, bits, label, colour):
    def draw():
        return (rect(3, 3, 184, 70, "bg", colour) + text(field, 95, 22, 13, colour, "middle")
                + text(label, 95, 48, 19, anchor="middle") + text(bits, 95, 66, 11, anchor="middle"))
    return draw


def header(title):
    def draw():
        half = len(title) * 18 * 0.6 / 2 + 30
        b = [rect(0, 4, 1200, 36, "line")]
        for side in (1, -1):
            edge = 600 - side * half
            start = 0 if side == 1 else 1200
            for i, colour in enumerate(("m2", "diff", "m2")):
                y = 13 + i * 9
                b += [wire(f"M{start} {y}H{edge:.0f}", colour, True), via(edge, y, 8)]
            for k, x in enumerate((70, 250, 390)):
                px = x if side == 1 else 1200 - x
                b += [wire(f"M{px} 4V{22 + k * 4}"), via(px, 22 + k * 4, 8)]
        b.append(text(title, 600, 28, 18, anchor="middle"))
        return "".join(b)
    return draw


def rows():
    with open(ROOT / "results/phase6/summary.csv", newline="", encoding="utf-8") as f:
        data = [r for r in csv.DictReader(f) if r["dataset"] == "mnist"]
    return {(r["mode"], int(r["latency"]), int(r["n_images"])): r for r in data}


def speedup():
    r = rows()
    b = [corners(1200, 270), text("SPEEDUP vs CPU ONLY (MNIST, simulation)", 40, 48, 22)]
    b += [wire(f"M{x} 70V240", "line") for x in range(210, 1100, 80)]
    for i, lat in enumerate((1, 10, 50)):
        v = (float(r["scalar", lat, 1000]["fw_cycles_per_sample"])
             / float(r["accel", lat, 1000]["fw_cycles_per_sample"]))
        y, end = 80 + i * 55, 210 + v * 80
        b += [text(f"latency {lat}", 40, y + 25, 17), rect(210, y, 890, 34, stroke="line"),
              rect(210, y, v * 80, 34, "m2"), via(end, y + 17, 14),
              text(f"{v:.2f}x", end + 18, y + 25, 20)]
    return "".join(b)


def cycles():
    r = rows()
    row = r["accel", 1, 10000]
    total = float(row["fw_cycles_per_sample"])
    reload_total = float(r["accel_reload", 1, 10000]["fw_cycles_per_sample"])
    parts = [("MAC", "mac_per_sample", "poly"), ("DMA", "dma_per_sample", "m2"),
             ("Other accel", "other_accel_per_sample", "diff"),
             ("Host CPU", "host_overhead_per_sample", "ink")]
    b = [corners(1200, 240), text(f"WHERE {total:,.1f} CYCLES GO (per image, latency 1)", 40, 48, 22)]
    x = 40.0
    for i, (label, key, colour) in enumerate(parts):
        v = float(row[key])
        w = 1120 * v / total
        b.append(rect(x, 70, w - 3, 50, colour))
        x += w
        lx = 40 + i * 285
        b += [rect(lx, 145, 14, 14, colour), text(label, lx + 24, 158, 17),
              text(f"{v:,.1f} ({100 * v / total:.1f}%)", lx + 24, 184, 15)]
    b.append(text(f"Reloading weights every image: {reload_total:,.0f} cycles", 40, 220, 15, "poly"))
    return "".join(b)


def macro(x, y, w, h, colour, name, *sub):
    b = [rect(px, py, 9, 7, colour) for px in range(x + 14, x + w - 12, 22)
         for py in (y - 7, y + h)]
    b.append(rect(x, y, w, h, "bg", colour))
    top = y + h / 2 - len(sub) * 11 + 6
    b.append(text(name, x + w / 2, top, 18, anchor="middle"))
    b += [text(s, x + w / 2, top + 24 * (i + 1), 13, anchor="middle") for i, s in enumerate(sub)]
    return "".join(b)


def architecture():
    b = [corners(1200, 500)]
    routes = ["M300 120H450", "M450 170H300", "M170 210V370", "M300 415H450",
              "M575 210V370", "M700 415H850", "M1000 370V210", "M850 145H700"]
    b += [wire(d, "m2", True) for d in routes]
    b += [macro(40, 75, 260, 135, "m2", "RV32IM CORE", "custom-0 (0x0B)"),
          macro(450, 75, 250, 135, "diff", "DECODE + FSM", "perf counters"),
          macro(850, 75, 300, 135, "poly", "POST-PROCESS", "bias, shift, ReLU", "saturate INT8"),
          macro(40, 370, 260, 90, "m2", "MEMORY", "32 KiB unified"),
          macro(450, 370, 250, 90, "diff", "DMA + SPAD", "4096 x 32-bit"),
          macro(850, 370, 300, 90, "poly", "4x4 MAC ARRAY", "output-stationary")]
    for d in routes:
        start, rest = d[1:].split("H" if "H" in d else "V")
        x, y = map(int, start.split())
        b += [via(x, y), via(int(rest), y) if "H" in d else via(x, int(rest))]
    b += [text("cmd", 375, 108, 14, anchor="middle"), text("resp", 375, 193, 14, anchor="middle"),
          text("load / store", 182, 300, 14), text("DMA read", 375, 403, 14, anchor="middle"),
          text("control", 587, 300, 14), text("operands", 775, 403, 14, anchor="middle"),
          text("INT32 sums", 988, 300, 14, anchor="end"),
          text("INT8 out", 775, 133, 14, anchor="middle")]
    return "".join(b)


def isa():
    fields = [("31..25", "funct7", 7, "diff"), ("24..20", "rs2", 5, "line"),
              ("19..15", "rs1", 5, "line"), ("14..12", "xd xs1 xs2", 5, "diff"),
              ("11..7", "rd", 5, "line"), ("6..0", "0x0B custom-0", 7, "m2")]
    b, x = [corners(1200, 140)], 30.0
    for bits, name, units, colour in fields:
        w = units * 1140 / 34
        b += [text(bits, x + w / 2, 36, 14, anchor="middle"),
              rect(x, 48, w, 56, "bg", colour, 4),
              text(name, x + w / 2, 83, 18, anchor="middle")]
        x += w
    b.append(text("funct7 selects the command; funct3 bits flag valid operands", 600, 128, 13,
                  anchor="middle"))
    return "".join(b)


def scratchpad():
    regions = [("IN", "0", "activations", "m2"), ("OUT", "200", "outputs", "poly"),
               ("W1", "256", "layer 1 weights, 3136 words", "diff"),
               ("W2", "3392", "layer 2 weights, 40 words", "diff")]
    b = [corners(1200, 200), text("SCRATCHPAD MAP (4096 x 32-bit, word addresses)", 40, 46, 20)]
    for (name, addr, note, colour), (x, w) in zip(regions, ((40, 150), (200, 150),
                                                            (360, 520), (890, 270))):
        b += [rect(x, 70, w, 60, "bg", colour, 4), text(name, x + w / 2, 108, 22, anchor="middle"),
              text(f"@ {addr}", x, 150, 13), text(note, x, 172, 13)]
    b.append(text("W1 and W2 stay resident between images (not drawn to scale)", 1160, 46, 13,
                  "poly", "end"))
    return "".join(b)


NAV = [("results", "funct7", "31..25", "RESULTS", "diff"),
       ("architecture", "rs2", "24..20", "ARCH", "m2"), ("isa", "rs1", "19..15", "ISA", "m2"),
       ("verification", "funct3", "14..12", "VERIFY", "diff"),
       ("run", "rd", "11..7", "RUN", "poly"), ("limitations", "opcode", "6..0", "LIMITS", "poly")]
HEADERS = [("results", "MACRO 01 // RESULTS"), ("architecture", "MACRO 02 // ARCHITECTURE"),
           ("isa", "MACRO 03 // ISA & OPCODES"), ("verification", "MACRO 04 // VERIFICATION"),
           ("run", "MACRO 05 // RUN & SYNTH")]


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    for old in OUT.glob("*.svg"):
        old.unlink()
    svg("hero", 1200, 320, hero, "RoCC AI MAC CoProcessor: RISC-V RoCC-style INT8 accelerator")
    svg("spec", 1200, 90, spec, "RV32IM, 4x4 INT8, 32 KiB memory and 16 KiB scratchpad")
    for slug, field, bits, label, colour in NAV:
        svg(f"nav-{slug}", 190, 76, nav(field, bits, label, colour), label)
    for slug, title in HEADERS:
        svg(f"h-{slug}", 1200, 44, header(title), title)
    for name, h, fn in (("speedup", 270, speedup), ("cycles", 240, cycles),
                        ("architecture", 500, architecture), ("isa", 140, isa),
                        ("scratchpad", 200, scratchpad)):
        svg(name, 1200, h, fn, name)


if __name__ == "__main__":
    main()
