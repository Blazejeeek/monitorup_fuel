#!/usr/bin/env python3
"""Naklejki MonitorUp.pl na front obudowy (#184, specyfikacja użytkownika z 25.11.2026).

Wynik (wszystko wektorowo, skala 1:1):
  naklejka_1_druk.pdf, naklejka_2_druk.pdf, naklejka_3_druk.pdf
      str. 1 – plik do druku: format netto + spad SPAD z każdej strony (tło wychodzi na spad),
      str. 2 – warstwa techniczna: linia cięcia (kontur z zaokrągleniem R) i otwory do wycięcia, wymiary.
  mapa_wiercenia.pdf  – front 1:1: otwory z wymiarami od lewego górnego narożnika drzwi, obrysy naklejek.
  podglad_frontu.png  – wizualizacja frontu z naklejkami.
  naklejki_A4_kontrolny.pdf – kontrolka do szybkiego wydruku (skala 1:2 na A4).

Wymiary w mm, X/Y od LEWEGO GÓRNEGO narożnika drzwi. Po pomiarze obudowy zmień stałe poniżej i uruchom:
  python3 naklejki_gen.py [folder_wyjściowy]
Wymaga: chromium (render PDF/PNG), czcionka Noto Sans."""
import pathlib, subprocess, sys

OUT = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else pathlib.Path(__file__).parent

# ---------------- PARAMETRY (do korekty po pomiarze obudowy) ----------------
FRONT_W, FRONT_H = 330, 400           # front drzwi (pomiar użytkownika 25.11)
HOLE_D = 22.3                         # otwór montażowy kontrolek i przycisku (drzwi)
NAKL_HOLE_D = 22.3                    # otwór wycinany w naklejce (można dać +0,5 mm luzu)
SPAD = 3                              # spad drukarski z każdej strony
R = 6                                 # promień narożników naklejek
N1 = dict(x=30, y=20, w=270, h=120)   # naklejka 1 – logo + kontrolki
N2 = dict(x=30, y=215, w=270, h=110)  # naklejka 2 – zdarzenia + zbiornik
N3 = dict(x=30, y=345, w=270, h=40)   # naklejka 3 – kasowanie alarmu
LAMPS = [(82, 105), (165, 105), (248, 105)]   # środki kontrolek: zielona, pomarańczowa, czerwona
BTN = (77, 365)                       # środek przycisku KASOWANIE ALARMU
LOCK = (300, 178)                     # zamek – TYLKO poglądowo (pozycja wg rzeczywistej obudowy)

TITLE = ["SYSTEM MONITOROWANIA", "POZIOMU CIECZY", "W ZBIORNIKU"]
LAMP_LABELS = [["STAN NORMALNY"], ["OSTRZEŻENIE"], ["ALARM"]]
EVENTS = [("amb", "s", "Poziom minimalny", "zaplanować uzupełnienie"),
          ("amb", "m", "Awaria czujnika", "wezwać serwis"),
          ("red", "s", "Poziom krytyczny", "uzupełnić zbiornik"),
          ("red", "m", "Przepełnienie", "wstrzymać napełnianie"),
          ("red", "f", "Nagły spadek poziomu", "sprawdzić szczelność")]
ZONES = [("red", "PRZEPEŁNIENIE"), ("grn", "STAN NORMALNY"), ("amb", "POZIOM MINIMALNY"), ("red", "POZIOM KRYTYCZNY")]

# ---------------- kolory ----------------
NAVY, HEAD, LINE, TXT, MUTED, ACC = "#101D33", "#0B1527", "#2A3A5A", "#EEF3FB", "#9FB0C9", "#38BDF8"
COL = dict(red="#EF4444", grn="#22C55E", amb="#F5B50B")
CUT = "#EC008C"                       # linia cięcia (warstwa techniczna)
F = "font-family='Noto Sans, DejaVu Sans, sans-serif'"


def T(x, y, t, size, fill=TXT, weight="normal", anchor="middle", ls=0):
    return (f"<text x='{x:.2f}' y='{y:.2f}' {F} font-size='{size}' font-weight='{weight}' fill='{fill}' "
            f"text-anchor='{anchor}' letter-spacing='{ls}'>{t}</text>")


def ring(cx, cy, col):
    r = NAKL_HOLE_D / 2
    return (f"<circle cx='{cx}' cy='{cy}' r='{r + 1.6}' fill='#05090F'/>"
            f"<circle cx='{cx}' cy='{cy}' r='{r + 3.8}' fill='none' stroke='{col}' stroke-width='3.6'/>"
            f"<circle cx='{cx}' cy='{cy}' r='{r}' fill='#05090F'/>")


def hrule(cx, y, label, size, half):
    w = len(label) * size * 0.37 + 4
    return (T(cx, y, label, size, TXT, "bold", ls=.6) +
            f"<line x1='{cx - half}' y1='{y - size * .35:.2f}' x2='{cx - w:.2f}' y2='{y - size * .35:.2f}' stroke='{MUTED}' stroke-width='.45'/>"
            f"<line x1='{cx + w:.2f}' y1='{y - size * .35:.2f}' x2='{cx + half}' y2='{y - size * .35:.2f}' stroke='{MUTED}' stroke-width='.45'/>")


# ---------- grafika naklejek we własnym układzie (0,0 = lewy górny róg netto); tło rysowane z zapasem b (spad) ----------
def art1(b):
    n, w, h = N1, N1["w"], N1["h"]
    s = [f"<rect x='{-b}' y='{-b}' width='{w + 2 * b}' height='{h + 2 * b}' fill='{NAVY}'/>",
         f"<rect x='{-b}' y='{-b}' width='{w + 2 * b}' height='{40 + b}' fill='{HEAD}'/>",
         f"<path d='M{-b} 37 Q 60 31 120 37 T 240 35 T {w + b} 33 V 44 Q 180 40 130 44 T {-b} 43 Z' fill='url(#wave)'/>",
         # logo (kafelek z falą)
         "<g transform='translate(12 6) scale(.62)'>"
         "<rect x='2' y='2' width='44' height='44' rx='8' fill='#0B1324' stroke='#38BDF8' stroke-width='3'/>"
         "<clipPath id='lg'><rect x='2' y='2' width='44' height='44' rx='8'/></clipPath>"
         "<g clip-path='url(#lg)'><path d='M0 24 Q8 19 16 24 T32 24 T48 24 V50 H0Z' fill='url(#tile)'/>"
         "<path d='M0 28 Q8 24 16 28 T32 28 T48 28 V50 H0Z' fill='#0EA5E9' opacity='.55'/></g>"
         "<path d='M11 12h9M11 18h6' stroke='#38BDF8' stroke-width='2.6' stroke-linecap='round'/></g>",
         f"<text x='47' y='25' {F} font-size='15' font-weight='bold' fill='{TXT}'>MonitorUp<tspan fill='{ACC}'>.pl</tspan></text>",
         f"<line x1='160' y1='8' x2='160' y2='30' stroke='{TXT}' stroke-width='.55'/>"]
    for k, t in enumerate(TITLE):
        s.append(T(165, 14 + k * 6, t, 4.6, TXT, "bold", "start", .15))
    s.append(hrule(w / 2, 58, "SYGNALIZACJA STANU ZBIORNIKA", 5.2, 115))
    for (X, Y), col, lab in zip(LAMPS, ("grn", "amb", "red"), LAMP_LABELS):
        cx, cy = X - n["x"], Y - n["y"]
        s.append(ring(cx, cy, COL[col]))
        y0 = cy + 24.5 if len(lab) == 1 else cy + 20.5
        for k, line in enumerate(lab):
            s.append(T(cx, y0 + k * 5.6, line, 5.4, COL[col], "bold", ls=.3))
    return "".join(s)


def art2(b):
    w, h = N2["w"], N2["h"]
    s = [f"<rect x='{-b}' y='{-b}' width='{w + 2 * b}' height='{h + 2 * b}' fill='{NAVY}'/>",
         f"<line x1='{w / 2}' y1='9' x2='{w / 2}' y2='{h - 8}' stroke='{LINE}' stroke-width='.6'/>",
         T(w / 4, 13, "SYGNALIZACJA ZDARZEŃ", 4.8, TXT, "bold", ls=.4),
         f"<line x1='8' y1='17' x2='{w / 2 - 7}' y2='17' stroke='{MUTED}' stroke-width='.4'/>",
         T(3 * w / 4, 13, "ZAKRESY POZIOMU W ZBIORNIKU", 4.8, TXT, "bold", ls=.3),
         f"<line x1='{w / 2 + 7}' y1='17' x2='{w - 8}' y2='17' stroke='{MUTED}' stroke-width='.4'/>"]
    TX, TW = 9, 14
    for k, (col, kind, what, todo) in enumerate(EVENTS):
        y, c = 30 + k * 16.5, COL[col]
        segs = ([(0, TW)] if kind == "s" else [(j * 5.4, 3.4) for j in range(3)] if kind == "m"
                else [(j * 3.75, 2.1) for j in range(4)])
        s += [f"<rect x='{TX + a:.2f}' y='{y - 3.4}' width='{bw:.2f}' height='3.4' rx='1.7' fill='{c}'/>" for a, bw in segs]
        s.append(T(TX + TW + 2.5, y - .4, {"s": "ciągłe", "m": "przerywane", "f": "szybkie"}[kind], 3.0, MUTED, anchor="start"))
        s.append(T(52, y - 1.3, what, 4.6, c, "bold", "start"))
        s.append(T(52, y + 4.2, "– " + todo, 3.7, TXT, anchor="start"))
    # zbiornik leżący ze strefami (proporcje poglądowe – progi ustawia się w sterowniku)
    KX, KY, KW, KH = w / 2 + 12, 32, 56, 48
    fr = [(.88, 1.0), (.36, .88), (.16, .36), (0, .16)]
    s += [f"<clipPath id='tk'><rect x='{KX}' y='{KY}' width='{KW}' height='{KH}' rx='13'/></clipPath>",
          f"<rect x='{KX}' y='{KY}' width='{KW}' height='{KH}' rx='13' fill='#05090F'/><g clip-path='url(#tk)'>"]
    for (lo, hi), (col, _) in zip(fr, ZONES):
        ya, yb = KY + KH * (1 - hi), KY + KH * (1 - lo)
        s.append(f"<rect x='{KX}' y='{ya:.2f}' width='{KW}' height='{yb - ya:.2f}' fill='{COL[col]}'/>")
        if lo > 0:
            s.append(f"<line x1='{KX}' y1='{yb:.2f}' x2='{KX + KW}' y2='{yb:.2f}' stroke='{NAVY}' stroke-width='.8'/>")
    s += ["</g>", f"<rect x='{KX}' y='{KY}' width='{KW}' height='{KH}' rx='13' fill='none' stroke='{TXT}' stroke-width='1.2'/>"]
    for sx in (KX + 10, KX + KW - 21):
        s.append(f"<path d='M{sx + 2} {KY + KH}h7l3 9h-13z' fill='{NAVY}' stroke='{TXT}' stroke-width='.8'/>")
    lab_y = [30, 46, 62, 78]
    for (lo, hi), (col, lab), ly in zip(fr, ZONES, lab_y):
        zy = KY + KH * (1 - (lo + hi) / 2)
        xin = KX + KW - (5 if lo > .8 or hi < .2 else 1)
        c = COL[col]
        s += [f"<polyline points='{xin:.2f},{zy:.2f} {KX + KW + 6},{zy:.2f} {KX + KW + 10},{ly - 1.5} {KX + KW + 13},{ly - 1.5}' fill='none' stroke='{c}' stroke-width='.5'/>",
              f"<circle cx='{xin:.2f}' cy='{zy:.2f}' r='1' fill='{c}'/>",
              T(KX + KW + 14, ly, lab, 3.9, c, "bold", "start", .15)]
    return "".join(s)


def art3(b):
    n, w, h = N3, N3["w"], N3["h"]
    cx, cy = BTN[0] - n["x"], BTN[1] - n["y"]
    return "".join([f"<rect x='{-b}' y='{-b}' width='{w + 2 * b}' height='{h + 2 * b}' fill='{NAVY}'/>",
                    ring(cx, cy, ACC),
                    f"<line x1='{cx + 30}' y1='9' x2='{cx + 30}' y2='{h - 9}' stroke='{TXT}' stroke-width='.6'/>",
                    T((cx + 30 + w) / 2, h / 2 + 3.6, "KASOWANIE ALARMU", 10.5, ACC, "bold", ls=.4)])


NAKL = [(N1, art1, [(x - N1["x"], y - N1["y"]) for x, y in LAMPS]),
        (N2, art2, []),
        (N3, art3, [(BTN[0] - N3["x"], BTN[1] - N3["y"])])]
DEFS = ("<defs><linearGradient id='tile' x1='0' y1='0' x2='0' y2='1'><stop offset='0' stop-color='#38BDF8'/><stop offset='1' stop-color='#0369A1'/></linearGradient>"
        "<linearGradient id='wave' x1='0' y1='0' x2='1' y2='0'><stop offset='0' stop-color='#0EA5E9'/><stop offset='.5' stop-color='#38BDF8'/><stop offset='1' stop-color='#0EA5E9'/></linearGradient></defs>")


def page(wmm, hmm, body, vb=None):
    vb = vb or f"0 0 {wmm} {hmm}"
    return f"<svg xmlns='http://www.w3.org/2000/svg' width='{wmm}mm' height='{hmm}mm' viewBox='{vb}'>{DEFS}{body}</svg>"


def dim_h(x1, x2, y, label, size=3):
    return (f"<line x1='{x1}' y1='{y}' x2='{x2}' y2='{y}' stroke='#333' stroke-width='.25' marker-start='url(#a)' marker-end='url(#a)'/>"
            + T((x1 + x2) / 2, y - 1.2, label, size, "#111"))


def dim_v(y1, y2, x, label, size=3):
    return (f"<line x1='{x}' y1='{y1}' x2='{x}' y2='{y2}' stroke='#333' stroke-width='.25' marker-start='url(#a)' marker-end='url(#a)'/>"
            f"<text transform='translate({x - 1.2} {(y1 + y2) / 2}) rotate(-90)' {F} font-size='{size}' fill='#111' text-anchor='middle'>{label}</text>")


ARROW = ("<defs><marker id='a' viewBox='0 0 10 10' refX='5' refY='5' markerWidth='4' markerHeight='4' orient='auto-start-reverse'>"
         "<path d='M0 2L10 5L0 8z' fill='#333'/></marker></defs>")
fmt = lambda v: f"{v:g}".replace(".", ",")


def druk(n, art):     # str. 1: netto + spad
    W, H = n["w"] + 2 * SPAD, n["h"] + 2 * SPAD
    return W, H, page(W, H, f"<g transform='translate({SPAD} {SPAD})'>{art(SPAD)}</g>")


def tech(n, holes, idx):  # str. 2: linia cięcia + otwory, wymiary (format = netto + 30 mm marginesu na opis)
    M = 15
    W, H = n["w"] + 2 * M, n["h"] + 2 * M + 10
    s = [ARROW, f"<rect width='{W}' height='{H}' fill='#fff'/><g transform='translate({M} {M + 6})'>",
         f"<g opacity='.18'>{art_clip(n, idx)}</g>",
         f"<rect x='0' y='0' width='{n['w']}' height='{n['h']}' rx='{R}' fill='none' stroke='{CUT}' stroke-width='.3'/>"]
    for hx, hy in holes:
        s += [f"<circle cx='{hx}' cy='{hy}' r='{NAKL_HOLE_D / 2}' fill='none' stroke='{CUT}' stroke-width='.3'/>",
              f"<path d='M{hx - 4} {hy}h8M{hx} {hy - 4}v8' stroke='#333' stroke-width='.2'/>",
              T(hx, hy + NAKL_HOLE_D / 2 + 4, f"⌀{fmt(NAKL_HOLE_D)} · x {fmt(hx)} · y {fmt(hy)}", 2.6, "#111")]
    s += [dim_h(0, n["w"], -3, f"{fmt(n['w'])} mm"), dim_v(0, n["h"], -3, f"{fmt(n['h'])} mm"), "</g>",
          T(M, H - 4, f"Naklejka {idx} – warstwa techniczna: linia cięcia (magenta, R{R}) i otwory do wycięcia. "
                      f"Wymiary netto, spad {SPAD} mm na str. 1. Współrzędne otworów od lewego górnego rogu naklejki.",
            2.8, "#111", anchor="start")]
    return W, H, page(W, H, "".join(s))


def art_clip(n, idx):
    return (f"<clipPath id='c{idx}'><rect width='{n['w']}' height='{n['h']}' rx='{R}'/></clipPath>"
            f"<g clip-path='url(#c{idx})'>{NAKL[idx - 1][1](0)}</g>")


def front(preview):
    s = []
    if preview:
        s += [f"<rect x='-20' y='-20' width='{FRONT_W + 40}' height='{FRONT_H + 40}' fill='#5B5F66'/>",
              f"<rect x='0' y='0' width='{FRONT_W}' height='{FRONT_H}' rx='8' fill='#E6E7E8' stroke='#B9BBBD' stroke-width='1'/>",
              f"<circle cx='{LOCK[0]}' cy='{LOCK[1]}' r='9' fill='#C7C9CC' stroke='#8D9196' stroke-width='1'/>"
              f"<circle cx='{LOCK[0]}' cy='{LOCK[1]}' r='5' fill='#9EA3A8'/>"
              f"<rect x='{LOCK[0] - .8}' y='{LOCK[1] - 3.5}' width='1.6' height='7' fill='#5D6268'/>"]
        for i, (n, art, _) in enumerate(NAKL, 1):
            s.append(f"<g transform='translate({n['x']} {n['y']})'>"
                     f"<rect x='.6' y='1.2' width='{n['w']}' height='{n['h']}' rx='{R}' fill='#000' opacity='.18'/>{art_clip(n, i)}</g>")
        for x, y in LAMPS + [BTN]:        # otwory w drzwiach (z zamontowanym elementem byłoby inaczej – tu pusty otwór)
            s.append(f"<circle cx='{x}' cy='{y}' r='{HOLE_D / 2}' fill='#1B1E22'/>")
        return page(FRONT_W + 40, FRONT_H + 40, "".join(s), f"-20 -20 {FRONT_W + 40} {FRONT_H + 40}")
    # mapa wiercenia 1:1
    M = 25
    s += [ARROW, f"<rect x='{-M}' y='{-M}' width='{FRONT_W + 2 * M}' height='{FRONT_H + 2 * M + 15}' fill='#fff'/>",
          f"<rect x='0' y='0' width='{FRONT_W}' height='{FRONT_H}' fill='none' stroke='#111' stroke-width='.4'/>"]
    for i, (n, _, _) in enumerate(NAKL, 1):
        s += [f"<rect x='{n['x']}' y='{n['y']}' width='{n['w']}' height='{n['h']}' rx='{R}' fill='none' stroke='#8AA' stroke-width='.3' stroke-dasharray='3 2'/>",
              T(n["x"] + 3, n["y"] + 5, f"naklejka {i}: {fmt(n['w'])}×{fmt(n['h'])}, X {fmt(n['x'])} Y {fmt(n['y'])}", 3, "#577", anchor="start")]
    s += [f"<circle cx='{LOCK[0]}' cy='{LOCK[1]}' r='9' fill='none' stroke='#999' stroke-width='.3' stroke-dasharray='1.5 1'/>",
          T(LOCK[0], LOCK[1] + 14, "zamek – wg obudowy", 2.6, "#777"), T(LOCK[0], LOCK[1] + 17.5, "(nie wiercić)", 2.6, "#777"),
          T(FRONT_W / 2, 178, "STREFA WOLNA – bez naklejek", 4, "#999")]
    names = ["kontrolka zielona", "kontrolka pomarańczowa", "kontrolka czerwona", "przycisk KASOWANIE"]
    for k, ((x, y), nm) in enumerate(zip(LAMPS + [BTN], names)):
        s += [f"<circle cx='{x}' cy='{y}' r='{HOLE_D / 2}' fill='none' stroke='#C00' stroke-width='.45'/>",
              f"<path d='M{x - 13} {y}h26M{x} {y - 13}v26' stroke='#C00' stroke-width='.2'/>",
              T(x + HOLE_D / 2 + 4, y - 2, f"{k + 1}. ⌀{fmt(HOLE_D)}", 3.2, "#C00", "bold", "start"),
              T(x + HOLE_D / 2 + 4, y + 3.5, f"X {fmt(x)} · Y {fmt(y)}", 3, "#111", "normal", "start")]
    # łańcuchy wymiarowe od lewej krawędzi i od góry
    xs = sorted({x for x, _ in LAMPS})
    s.append(dim_h(0, xs[0], -8, fmt(xs[0])))
    s += [dim_h(a, b, -8, fmt(b - a)) for a, b in zip(xs, xs[1:])]
    s.append(dim_h(0, BTN[0], FRONT_H + 8, fmt(BTN[0])))
    s += [dim_v(0, LAMPS[0][1], -8, fmt(LAMPS[0][1])), dim_v(0, BTN[1], -16, fmt(BTN[1])),
          dim_h(0, FRONT_W, -17, f"{fmt(FRONT_W)} (front)"), dim_v(0, FRONT_H, FRONT_W + 8, f"{fmt(FRONT_H)} (front)"),
          T(0, FRONT_H + 20, f"MAPA WIERCENIA – skala 1:1 (format {FRONT_W + 2 * M}×{FRONT_H + 2 * M + 15} mm, drukować bez skalowania). "
                             f"Wymiary w mm od lewego górnego narożnika drzwi.", 3.2, "#111", anchor="start"),
          T(0, FRONT_H + 25, f"Otwory ⌀{fmt(HOLE_D)} – sprawdzić z kartą elementu. Przed wierceniem zmierzyć drzwi i zamek – "
                             "położenie zamka ma pierwszeństwo.", 3.2, "#111", anchor="start")]
    return page(FRONT_W + 2 * M, FRONT_H + 2 * M + 15, "".join(s), f"{-M} {-M} {FRONT_W + 2 * M} {FRONT_H + 2 * M + 15}")



# ---------- arkusze A4 (poziomo) do ręcznego cięcia: spad, znaczniki cięcia, linie pomocnicze otworów i narożników ----------
GUIDE = "#9CA3AF"                     # linia pomocnicza (cienka, na krawędzi cięcia – znika po wycięciu)


def crop_marks(x, y, w, h, off=3, ln=5):
    """Znaczniki cięcia w narożnikach obszaru netto: od off do off+ln mm na zewnątrz."""
    d = []
    for cx, sx in ((x, -1), (x + w, 1)):
        for cy, sy in ((y, -1), (y + h, 1)):
            d.append(f"M{cx + sx * off} {cy}h{sx * ln}M{cx} {cy + sy * off}v{sy * ln}")
    return f"<path d='{''.join(d)}' stroke='#000' stroke-width='.25' fill='none'/>"


def placed(n, idx, holes, x, y):
    """Naklejka ze spadem umieszczona na arkuszu w (x, y) = lewy górny róg netto."""
    b = SPAD
    return (f"<clipPath id='r{idx}'><rect x='{-b}' y='{-b}' width='{n['w'] + 2 * b}' height='{n['h'] + 2 * b}'/></clipPath>"
            f"<g transform='translate({x} {y})'><g clip-path='url(#r{idx})'>{NAKL[idx - 1][1](b)}</g>"
            f"<rect x='0' y='0' width='{n['w']}' height='{n['h']}' rx='{R}' fill='none' stroke='{GUIDE}' stroke-width='.15'/>"
            + "".join(f"<circle cx='{hx}' cy='{hy}' r='{NAKL_HOLE_D / 2}' fill='none' stroke='{GUIDE}' stroke-width='.2'/>"
                      f"<path d='M{hx - 2} {hy}h4M{hx} {hy - 2}v4' stroke='{GUIDE}' stroke-width='.2'/>" for hx, hy in holes)
            + "</g>" + crop_marks(x, y, n["w"], n["h"]))


def arkusz(items, opis):
    W, H = 297, 210
    body = [f"<rect width='{W}' height='{H}' fill='#fff'/>"]
    for n, idx, holes, x, y in items:
        body.append(placed(n, idx, holes, x, y))
        body.append(T(x, y + n["h"] + 7.5, f"naklejka {idx}: {fmt(n['w'])}×{fmt(n['h'])} mm", 2.6, "#555", anchor="start"))
    body.append(T(W / 2, H - 2.5, opis, 2.4, "#555"))
    return W, H, page(W, H, "".join(body))


def reczne():
    n1, n2, n3 = (NAKL[i][0] for i in range(3))
    h1, h2, h3 = (NAKL[i][2] for i in range(3))
    x = (297 - n1["w"]) / 2
    gap = 16                                          # odstęp netto między naklejkami (znaczniki 3–8 mm z obu stron)
    y1 = (210 - (n1["h"] + gap + n3["h"])) / 2
    opis = (f"Drukować w skali 100 % (bez dopasowania do strony). Ciąć po znacznikach; narożniki zaokrąglić R{fmt(R)} "
            f"(szara linia pomocnicza), otwory ⌀{fmt(NAKL_HOLE_D)} wyciąć po szarym okręgu. Spad {fmt(SPAD)} mm.")
    return [arkusz([(n1, 1, h1, x, y1), (n3, 3, h3, x, y1 + n1["h"] + gap)], opis),
            arkusz([(n2, 2, h2, x, (210 - n2["h"]) / 2)], opis)]

CH = ["chromium", "--headless", "--no-sandbox", "--disable-gpu", "--no-pdf-header-footer", "--hide-scrollbars"]


def to_pdf(pages, name):   # pages: [(W, H, svg)] – każda strona w swoim formacie
    css = "".join(f"@page p{i}{{size:{w}mm {h}mm;margin:0}} .p{i}{{page:p{i};width:{w}mm;height:{h}mm}}" for i, (w, h, _) in enumerate(pages))
    body = "".join(f"<div class='p{i}'>{s}</div>" for i, (_, _, s) in enumerate(pages))
    html = OUT / f"_{name}.html"
    html.write_text(f"<!doctype html><meta charset='utf-8'><style>html,body{{margin:0}}*{{-webkit-print-color-adjust:exact;print-color-adjust:exact}}"
                    f"div{{overflow:hidden;break-after:page}}svg{{display:block;width:100%;height:100%}}{css}</style>{body}")
    subprocess.run(CH + [f"--print-to-pdf={OUT / name}", html.as_uri()], check=True, capture_output=True)
    html.unlink()


def to_png(svg, wmm, hmm, name, pxmm=4):
    html = OUT / f"_{name}.html"
    html.write_text(f"<!doctype html><meta charset='utf-8'><style>html,body{{margin:0}}svg{{display:block;width:{wmm * pxmm}px;height:{hmm * pxmm}px}}</style>{svg}")
    subprocess.run(CH + [f"--window-size={int(wmm * pxmm)},{int(hmm * pxmm)}", f"--screenshot={OUT / name}", html.as_uri()],
                   check=True, capture_output=True)
    html.unlink()


if __name__ == "__main__":
    for i, (n, art, holes) in enumerate(NAKL, 1):
        to_pdf([druk(n, art), tech(n, holes, i)], f"naklejka_{i}_druk.pdf")
    MW, MH = FRONT_W + 50, FRONT_H + 65
    to_pdf([(MW, MH, front(False))], "mapa_wiercenia.pdf")
    pv = front(True)
    to_png(pv, FRONT_W + 40, FRONT_H + 40, "podglad_frontu.png")
    # kontrolka A4 1:2 (podgląd + mapa obok siebie nie mieszczą się – dwie strony A4)
    to_pdf([(210, 297, page(210, 297, f"<rect width='210' height='297' fill='#fff'/><g transform='translate(15 15) scale(.5)'>"
                                      f"<g transform='translate(20 20)'>{pv[pv.index('</defs>') + 7:-6]}</g></g>"
                                      + T(15, 285, "Podgląd frontu – skala 1:2 (NIE do wiercenia). Pliki do druku: naklejka_1/2/3_druk.pdf, mapa_wiercenia.pdf.", 3.2, "#111", anchor="start")))],
           "naklejki_A4_kontrolny.pdf")
    to_pdf(reczne(), "naklejki_do_wyciecia_A4.pdf")
    print("OK")
