#!/usr/bin/env python3
"""Naklejka na wierzch sterownika MonitorUp.pl (pokrywa modułu KinCony B8M) – ikonografia jak nakładka drzwi.
Wszystkie współrzędne w mm względem lewego górnego rogu pokrywy, zmierzone na skanie płaskim 600 dpi (01.12.2026):
pokrywa 112,86 × 45,30 mm (wysokość zgodna z suwmiarką 45,22). Naklejka mniejsza od pokrywy o luz z każdej strony (INSET_*; dół i prawa skrócone po przymiarce).
Wyjście: SVG/PDF 1:1 z linią cięcia (magenta, warstwa CutContour), arkusz A4 do próby, PNG podglądu."""
import subprocess, pathlib
OUT = pathlib.Path(__file__).parent

FW, FH = 112.86, 45.30                  # pokrywa
INSET_L, INSET_T = 0.4, 0.4             # luz z lewej i od góry (przymiarka OK)
INSET_R, INSET_B = 2.4, 1.4             # prawa −2 mm, dół −1 mm po przymiarce 01.12.2026
INSET = INSET_L
W, H, R = FW - INSET_L - INSET_R, FH - INSET_T - INSET_B, 1.2   # naklejka
OLED = (33.10, 19.13, 23.20, 12.11)     # widoczne okno wyświetlacza (x, y, szer., wys.)
OLED_M = 0.3                            # zapas wycięcia wokół okna
LED_D = 3.6                             # otwór diody (świecąca kopułka ok. 3,5 mm)
LED_X = (65.26, 70.96, 76.66, 82.31)    # rząd 1: OUT1–4, rząd 2: OUT5–8
LED_Y = (26.70, 35.66)
PWR = (16.78, 35.55)                    # dioda POWER
TUYA_LED = (22.03, 35.56)               # dioda TUYA – otwór bez opisu
TUYA_BTN = (19.42, 17.82, 4.2)          # przycisk TUYA (⌀3,6 na skanie) – otwór bez opisu
SEAL = (78.6, 8.4, 31.0, 11.0)          # plomba gwarancyjna GlobalSmart (79,0–109,2 × 8,7–19,0)

NAVY, PANEL, LINE, TXT, MUTED, ACC = "#0b1324", "#111c31", "#2a3a58", "#e8eef8", "#93a4bf", "#38bdf8"
GRN, AMB, RED, OFF = "#22c55e", "#f59e0b", "#ef4444", "#3b4a66"
CUTC = "#ff00ff"
F = "font-family='DejaVu Sans, sans-serif'"

OUTS = {1: (GRN, "STAN NORMALNY"), 2: (AMB, "OSTRZEŻENIE"), 3: (RED, "ALARM"),
        4: (RED, "SYGNALIZATOR"), 5: (AMB, "USTERKA ZBIORCZA")}

# rzędy opisów zacisków: (góra komórek, podział, dół) – ze skanu
TOP_Y = (1.62, 4.78, 7.98)
BOT_Y = (38.12, 40.45, 42.72)
TOP = [
    ([13.34, 16.47, 19.77, 23.07, 26.37, 29.68, 33.02, 36.70, 39.98, 46.61],
     ["1", "2", "3", "4", "5", "6", "7", "8", "GND"], {0: ACC}, [("WEJŚCIA CYFROWE", 0, 9)]),
    ([49.49, 52.20, 55.01, 61.68, 65.36, 68.92, 72.45, 75.69],
     ["A", "B", "GND", "A4", "A3", "A2", "A1"], {3: ACC}, [("RS485", 0, 2), ("WEJŚCIA ANALOG.", 2, 7)]),
    ([76.83, 83.04, 86.57, 90.13, 93.30, 96.60, 101.71, 104.16, 106.64],
     ["GND", "47", "48", "7", "40", "3V3", "–", "+"], {6: TXT, 7: TXT}, [("GPIO", 0, 6), ("12–24V", 6, 8)]),
]
BOT = [
    ([14.67, 18.42, 21.25, 24.83, 28.51, 32.60, 36.32, 40.00, 43.39, 46.65],
     ["DC", "1", "2", "3", "4", "5", "6", "7", "8"], {k: OUTS[k][0] for k in OUTS}, [("WYJŚCIA", 0, 9)]),
    ([49.57, 53.36, 57.45, 62.40, 65.76, 69.00, 72.20, 77.39],
     ["3V3", "SCL", "SDA", "13", "14", "21", "GND"], {}, [("I²C", 0, 3), ("GPIO", 3, 7)]),
]

def t(x, y, s, size, fill=TXT, weight="normal", anchor="start", ls=0):
    return f"<text x='{x:.2f}' y='{y:.2f}' {F} font-size='{size}' font-weight='{weight}' fill='{fill}' text-anchor='{anchor}' letter-spacing='{ls}'>{s}</text>"

def holes():
    """Otwory okrągłe (cx, cy, r) we współrzędnych pokrywy."""
    h = [(x, y, LED_D / 2) for y in LED_Y for x in LED_X]
    h.append((PWR[0], PWR[1], LED_D / 2))
    h.append((TUYA_LED[0], TUYA_LED[1], LED_D / 2))
    h.append((TUYA_BTN[0], TUYA_BTN[1], TUYA_BTN[2] / 2))
    return h

def oled_cut():
    x, y, w, h = OLED
    return x - OLED_M, y - OLED_M, w + 2 * OLED_M, h + 2 * OLED_M

def strip(blocks, y_cell, y_grp, top):
    g = []
    yc0, yc1 = y_cell; yg0, yg1 = y_grp
    for xs, labs, hi, groups in blocks:
        g.append(f"<rect x='{xs[0]}' y='{min(yc0, yg0)}' width='{xs[-1]-xs[0]:.2f}' height='{max(yc1, yg1)-min(yc0, yg0):.2f}' "
                 f"rx='.4' fill='{PANEL}' stroke='{LINE}' stroke-width='.22'/>")
        for i, lab in enumerate(labs):
            x0, x1 = xs[i], xs[i + 1]
            col = hi.get(i)
            if col:
                g.append(f"<rect x='{x0+.22:.2f}' y='{yc0+.22:.2f}' width='{x1-x0-.44:.2f}' height='{yc1-yc0-.44:.2f}' rx='.35' fill='{col}'/>")
            if i:
                g.append(f"<line x1='{x0}' y1='{yc0}' x2='{x0}' y2='{yc1}' stroke='{LINE}' stroke-width='.22'/>")
            size = min(1.9, (x1 - x0 - .6) / (len(lab) * .66))
            g.append(t((x0 + x1) / 2, (yc0 + yc1) / 2 + size * .36, lab, round(size, 2), NAVY if col else MUTED, "bold", "middle"))
        g.append(f"<line x1='{xs[0]}' y1='{yc1 if top else yc0}' x2='{xs[-1]}' y2='{yc1 if top else yc0}' stroke='{LINE}' stroke-width='.22'/>")
        for name, a, b in groups:
            if a:
                g.append(f"<line x1='{xs[a]}' y1='{yg0}' x2='{xs[a]}' y2='{yg1}' stroke='{LINE}' stroke-width='.22'/>")
            fs = min(1.4, (xs[b] - xs[a] - .8) / (len(name) * .72))
            g.append(t((xs[a] + xs[b]) / 2, (yg0 + yg1) / 2 + fs * .4, name, round(fs, 2), MUTED, "bold", "middle", .1))
    return g

def sticker(ox=0.0, oy=0.0, cut=True, uid="a", bleed=0.0, art=True):
    """Naklejka; (ox, oy) = położenie lewego górnego rogu naklejki na arkuszu."""
    g = [f"<g transform='translate({ox - INSET_L:.3f} {oy - INSET_T:.3f})'>",
         f"<defs><clipPath id='k{uid}'><rect x='{INSET_L-bleed}' y='{INSET_T-bleed}' width='{W+2*bleed:.2f}' height='{H+2*bleed:.2f}' rx='{R if not bleed else 0}'/></clipPath>"
         f"<linearGradient id='g{uid}' x1='0' y1='0' x2='0' y2='1'><stop offset='0' stop-color='#38bdf8'/><stop offset='1' stop-color='#0369a1'/></linearGradient>"
         f"<clipPath id='c{uid}'><rect x='12' y='8' width='40' height='48' rx='7'/></clipPath></defs>",
         f"<g clip-path='url(#k{uid})'>",
         f"<rect x='-1' y='-1' width='{FW+2}' height='{FH+2}' fill='{NAVY}'/>",
         f"<path d='M-1 9.6 Q {FW*.12} 8.8 {FW*.25} 9.6 T {FW*.5} 9.6 T {FW*.75} 9.6 T {FW+1} 9.6 V10.2 H-1Z' fill='url(#g{uid})' opacity='.85'/>"]
    g += strip(TOP, (TOP_Y[0], TOP_Y[1]), (TOP_Y[1], TOP_Y[2]), True)
    g += strip(BOT, (BOT_Y[1], BOT_Y[2]), (BOT_Y[0], BOT_Y[1]), False)
    # oznaczenia producenta płytki przy złączach (anteny, USB-C, przyciski, Ethernet)
    g += [t(2.3, 41.6, "ANT Wi-Fi", 1.4, MUTED, "bold"),
          t(81.6, 42.4, "USB-C", 1.4, MUTED, "bold", "middle"),
          f"<rect x='85.6' y='36.1' width='10.0' height='4.85' rx='.4' fill='none' stroke='{LINE}' stroke-width='.22'/>",
          t(90.6, 37.95, "DW · RESET", 1.15, MUTED, "bold", "middle"), t(90.6, 40.3, "KEY", 1.15, MUTED, "bold", "middle"),
          t(102.6, 41.4, "ETHERNET", 1.4, MUTED, "bold", "middle")]
    # logo
    g += [f"<g transform='translate(23.6 9.9) scale(.12)'>"
          f"<rect x='12' y='8' width='40' height='48' rx='7' fill='{NAVY}' stroke='#38bdf8' stroke-width='3'/>"
          f"<g clip-path='url(#c{uid})'><path d='M0 30 Q8 25 16 30 T32 30 T48 30 T64 30 V64 H0Z' fill='url(#g{uid})'/>"
          "<path d='M0 34 Q8 30 16 34 T32 34 T48 34 T64 34 V64 H0Z' fill='#0ea5e9' opacity='.55'/></g>"
          "<path d='M20 20h8M20 26h5' stroke='#38bdf8' stroke-width='2.5' stroke-linecap='round'/></g>",
          t(30.6, 14.5, f"MonitorUp<tspan fill='{ACC}'>.pl</tspan>", 2.9, TXT, "bold"),
          t(30.7, 16.95, "STEROWNIK POZIOMU", 1.2, MUTED, "bold", ls=.3)]
    # wejścia – kolor jak komórki zacisków
    def key(y, lab, fill, size):
        return [f"<rect x='2.6' y='{y-1.45:.2f}' width='2.5' height='1.85' rx='.3' fill='{fill}'/>",
                t(3.85, y - .05, lab, size, NAVY, "bold", "middle")]
    g += key(23.6, "A4", ACC, 1.15) + [t(5.9, 23.6, "przetwornik 4–20 mA", 1.5, TXT)]
    g += key(26.5, "DI1", ACC, 1.05) + [t(5.9, 26.5, "kasowanie alarmu", 1.5, TXT)]
    g += key(29.4, "±", TXT, 1.3) + [t(5.9, 29.4, "zasilanie 12–24 V DC", 1.5, TXT)]
    # dioda zasilania
    g += [f"<circle cx='{PWR[0]}' cy='{PWR[1]}' r='{LED_D/2+.4}' fill='none' stroke='{GRN}' stroke-width='.35'/>",
          t(PWR[0], PWR[1] - 2.9, "ZASILANIE", 1.3, MUTED, "bold", "middle", .12)]
    g += [f"<circle cx='{TUYA_LED[0]}' cy='{TUYA_LED[1]}' r='{LED_D/2}' fill='#05080f'/>",
          f"<circle cx='{TUYA_BTN[0]}' cy='{TUYA_BTN[1]}' r='{TUYA_BTN[2]/2}' fill='#05080f'/>"]
    # okno wyświetlacza
    x, y, w, h = oled_cut()
    g += [f"<rect x='{x-.9:.2f}' y='{y-.9:.2f}' width='{w+1.8:.2f}' height='{h+1.8:.2f}' rx='1.2' fill='none' stroke='{ACC}' stroke-width='.35'/>",
          f"<rect x='{x:.2f}' y='{y:.2f}' width='{w:.2f}' height='{h:.2f}' rx='.5' fill='#05080f'/>"]
    # diody wyjść
    for r, yy in enumerate(LED_Y):
        for c, xx in enumerate(LED_X):
            n = r * 4 + c + 1
            col = OUTS.get(n, (OFF, ""))[0]
            g += [f"<circle cx='{xx}' cy='{yy}' r='{LED_D/2+.4}' fill='none' stroke='{col}' stroke-width='.38'/>",
                  f"<circle cx='{xx}' cy='{yy}' r='{LED_D/2}' fill='#05080f'/>",
                  t(xx, yy - 2.75, str(n), 1.7, col if n in OUTS else MUTED, "bold", "middle")]
    g.append(t(LED_X[0] - 2.2, 20.6, "WYJŚCIA", 1.3, MUTED, "bold", ls=.22))
    # legenda wyjść
    lx, ly = 86.9, 22.3
    for k, (n, (col, lab)) in enumerate(OUTS.items()):
        yy = ly + k * 2.45
        g += [f"<circle cx='{lx}' cy='{yy-.5}' r='.75' fill='{col}'/>",
              t(lx + 1.4, yy, f"OUT{n}", 1.3, MUTED, "bold"), t(lx + 6.6, yy, lab, 1.45 if len(lab) < 13 else 1.25, col, "bold")]
    yy = ly + 5 * 2.45
    g += [f"<circle cx='{lx}' cy='{yy-.5}' r='.65' fill='none' stroke='{OFF}' stroke-width='.28'/>",
          t(lx + 1.4, yy, "OUT6–8", 1.3, MUTED, "bold"), t(lx + 7.7, yy, "rezerwa", 1.45, MUTED)]
    # pole na plombę (bez nadruku)
    sx, sy, sw, sh = SEAL
    g.append(f"<rect x='{sx}' y='{sy}' width='{sw}' height='{sh}' rx='1' fill='{NAVY}' stroke='{LINE}' stroke-width='.22' stroke-dasharray='.8 .6'/>")
    g.append("</g>")
    if not art:
        g = [g[0]]
    if cut:
        x, y, w, h = oled_cut()
        g.append(f"<g fill='none' stroke='{CUTC}' stroke-width='.1' id='CutContour'>"
                 f"<rect x='{INSET_L}' y='{INSET_T}' width='{W:.2f}' height='{H:.2f}' rx='{R}'/>"
                 f"<rect x='{x:.2f}' y='{y:.2f}' width='{w:.2f}' height='{h:.2f}' rx='.5'/>"
                 + "".join(f"<circle cx='{cx}' cy='{cy}' r='{r}'/>" for cx, cy, r in holes()) + "</g>")
    g.append("</g>")
    return "\n".join(g)

def render(svg_body, w, h, name, bg="#ffffff", png_scale=4):
    s = f"<svg xmlns='http://www.w3.org/2000/svg' width='{w}mm' height='{h}mm' viewBox='0 0 {w} {h}'>{svg_body}</svg>"
    (OUT / f"{name}.svg").write_text(s)
    html = OUT / f"_{name}.html"
    html.write_text(f"<!doctype html><meta charset='utf-8'><style>@page{{size:{w}mm {h}mm;margin:0}}html,body{{margin:0;background:{bg};"
                    f"-webkit-print-color-adjust:exact;print-color-adjust:exact}}svg{{display:block;width:{w}mm;height:{h}mm}}</style>" + s)
    ch = ["chromium", "--headless", "--no-sandbox", "--disable-gpu", "--no-pdf-header-footer", "--hide-scrollbars"]
    subprocess.run(ch + [f"--print-to-pdf={OUT/(name+'.pdf')}", html.as_uri()], check=True, capture_output=True)
    px = lambda mm: round(mm / 25.4 * 96)
    subprocess.run(ch + [f"--window-size={px(w)},{px(h)}", f"--force-device-scale-factor={png_scale}",
                         f"--screenshot={OUT/(name+'.png')}", html.as_uri()], check=True, capture_output=True)
    html.unlink()

if __name__ == "__main__":
    render(sticker(1, 1, True, "s"), round(W + 2, 2), round(H + 2, 2), "naklejka_sterownik", NAVY, 6)
    body = [f"<rect width='210' height='297' fill='#fff'/>",
            f"<text x='15' y='18' {F} font-size='5' font-weight='bold'>MonitorUp.pl – naklejka na wierzch sterownika, skala 1:1</text>",
            f"<text x='15' y='25' {F} font-size='3.2' fill='#444'>Drukować bez skalowania („rozmiar rzeczywisty”). Odcinek kontrolny = 50 mm. Linia cięcia: magenta.</text>",
            "<path d='M15 32h50M15 30v4M65 30v4' stroke='#000' stroke-width='.4'/>",
            f"<text x='40' y='38' {F} font-size='3' text-anchor='middle'>50 mm</text>",
            f"<text x='15' y='287' {F} font-size='3' fill='#444'>Naklejka {W:.1f} × {H:.1f} mm (pokrywa {FW} × {FH} mm, luz: lewo {INSET_L}, góra {INSET_T}, prawo {INSET_R}, dół {INSET_B} mm).</text>"]
    for k in range(4):
        body.append(sticker(round((210 - W) / 2, 2), 48 + k * 57, True, f"a{k}"))
    render("".join(body), 210, 297, "naklejka_sterownik_A4_test", "#fff", 2)
    # xTool M2 (druk CMYK + cięcie laserem): grafika ze spadem 1 mm bez linii cięcia + osobny plik konturów, ten sam obszar
    render(sticker(1, 1, False, "x", bleed=1.0), round(W + 2, 2), round(H + 2, 2), "naklejka_xtool_druk", NAVY, 6.25)
    cut_only = sticker(1, 1, True, "c", art=False).replace(f"stroke='{CUTC}' stroke-width='.1'", "stroke='#ff0000' stroke-width='.05'")
    (OUT / "naklejka_xtool_ciecie.svg").write_text(
        f"<svg xmlns='http://www.w3.org/2000/svg' width='{W+2:.2f}mm' height='{H+2:.2f}mm' viewBox='0 0 {W+2:.2f} {H+2:.2f}'>{cut_only}</svg>")
    print("OK")
