# Obudowa Sparrow 0.3 (2026-12-24), wstepny projekt "profesjonalny": przod = jedna plyta 225 x 70 zaslaniajaca boki,
# spod i pokrywe; boki przykrecane z boku (4 wkrety), pokrywa trzymana wpustem w rowkach bokow, bez wkretow.
# Wnetrze, ekrany, galka, tyl i spod jak w 0.2. 225 x 160 x 70.
# Wszystkie czesci drukowane na plasko, licem zewnetrznym do stolu, bez podpor.
# Spod przykrecany od dolu do bokow, przodu i tylu; pokrywa przykrecana od dolu przez spod w jej slupki.
import cadquery as cq, math, os, sys
OUT = sys.argv[1]; os.makedirs(os.path.join(OUT, "stl"), exist_ok=True)
W, D, H, T = 225.0, 160.0, 70.0, 4.0     # v0.5: Adam 16.12 - szerokosc 225, wolne miejsce za galka (galka zostaje x 189)
C = 0.2            # luz
GD = 1.2           # glebokosc rowka w boku
TG = 2.0           # grubosc piora (pierwsze 2 mm plyty od lica, lezy na stole)
REC = 0.0          # 0.3: przod na samej krawedzi (lico y = 0)
SCREW_D = 2.5      # otwor pod wkret 2,9 mm / M3 samogwintujacy
BOLT_D, CSK_D = 3.4, 6.6

def box(x0, x1, y0, y1, z0, z1):
    return cq.Workplane("XY").box(x1-x0, y1-y0, z1-z0, centered=False).translate((x0, y0, z0))
def mirror_x(s): return s.mirror("YZ", basePointVector=(W/2, 0, 0))
def mirror_y(s): return s.mirror("XZ", basePointVector=(0, D/2, 0))
def teardrop_z(x, y, z0, z1, d, up):
    # otwor wzdluz Z, z "daszkiem" 45 st. w kierunku `up` (kierunek do gory w druku)
    r = d / 2
    c = cq.Workplane("XY").workplane(offset=z0).center(x, y).circle(r).extrude(z1 - z0)
    ux, uy = up
    sq = (cq.Workplane("XY").workplane(offset=z0).center(x, y).rect(r*math.sqrt(2), r*math.sqrt(2))
          .extrude(z1 - z0).rotate((x, y, 0), (x, y, 1), 45).translate((ux*r*0.5, uy*r*0.5, 0)))
    return c.union(sq)

Z0 = T                     # gorna powierzchnia spodu (z = 4) - wnetrze jak w 0.2
REV = 0.5                  # 0.3: korpus cofniety 0.5 mm za krawedz przodu (cien, przod zaslania wszystkie styki)
Y0, Y1 = REC, REC + T      # przod: lico zewn. (y 0) i wewn. (y 4)
XI = T + C                 # krawedz plyt miedzy bokami (4.2 / 220.8)
LZ1 = H - REV              # 69.5 wierzch pokrywy
LZ0 = H - T                # 66 spod pokrywy
# ---------- PRZOD 0.3: jedna plyta 225 x 70 na cala szerokosc i wysokosc, zaslania boki, spod i pokrywe.
# Drukowana licem do stolu. Faza 0.6 mm na krawedziach lica. Pole ekranow wglebione 0.6 mm (zmiana filamentu
# na wysokosci 0.6 mm daje dwukolorowe lico: rama w kolorze 1, pole ekranow w kolorze 2).
PZ0, PZ1 = Z0 + C, LZ0 - C
front = box(0, W, Y0, Y1, 0, H).faces("<Y").edges().chamfer(0.6)
FIELD = (9.0, 171.0, 6.0, 64.0)      # pole ekranow x0, x1, z0, z1
FIELD_D = 0.6
FIELD_ON = False                      # 25.12: wglebienie wisi w powietrzu przy druku licem do stolu - lico plaskie
if FIELD_ON:
    front = front.cut(box(FIELD[0], FIELD[1], Y0 - 1, Y0 + FIELD_D, FIELD[2], FIELD[3]).edges("|Y").fillet(3.0))
PANEL_SCREW_X = (25.0, 193.0)  # bloczki pod wkrety od spodu (jak w 0.2)
PANEL_BLK_H = {25.0: 5.0, 193.0: 10.0, 210.0: 10.0}
BACK_SCREW_X = (25.0, 210.0)
for x in PANEL_SCREW_X:
    front = front.union(box(x - 5, x + 5, Y1 - 0.01, Y1 + 8, PZ0, PZ0 + PANEL_BLK_H[x]))
    front = front.cut(teardrop_z(x, Y1 + 4, PZ0 - 1, PZ0 + 8, SCREW_D, (0, 1)))
# Bloczki na wkrety BOKOW (wkrety widoczne tylko z boku, po 4 na bok jak na wzorze): przy przodzie i przy tyle,
# u dolu i u gory. Otwor wzdluz X z "daszkiem" w strone druku.
SSY = Y1 + 6.0                       # os wkretow bocznych przy przodzie (y 10); przy tyle y 150
SSZ = (9.0, 61.0)
def teardrop_x(x0, x1, y, z, d, up):
    r = d / 2
    c = cq.Workplane("YZ", origin=(x0, 0, 0)).center(y, z).circle(r).extrude(x1 - x0)
    sq = (cq.Workplane("YZ", origin=(x0, 0, 0)).center(y, z).rect(r*math.sqrt(2), r*math.sqrt(2)).extrude(x1 - x0)
          .rotate((0, y, z), (1, y, z), 45).translate((0, up*r*0.5, 0)))
    return c.union(sq)
def side_blocks(part, yb0, yb1, ys, up):
    for z in SSZ:
        zb0, zb1 = (PZ0, 14.0) if z < 30 else (56.0, PZ1)
        for xa, xb in ((XI - 0.2, XI + 8), (W - XI - 8, W - XI + 0.2)):
            part = part.union(box(xa, xb, yb0, yb1, zb0, zb1))
        part = part.cut(teardrop_x(XI - 1, XI + 9, ys, z, SCREW_D, up)).cut(teardrop_x(W - XI - 9, W - XI + 1, ys, z, SCREW_D, up))
    return part
front = side_blocks(front, Y1 - 0.01, Y1 + 12, SSY, 1)
# Polka pod przednia krawedz pokrywy
front = front.union(box(XI, W - XI, Y1 - 0.01, Y1 + 4, LZ0 - C - 2.0, LZ0 - C))
# ---------- TYL (plyta miedzy bokami, na spodzie, pod pokrywa)
back_blank = box(XI, W - XI, Y0, Y1, PZ0, PZ1)
for x in BACK_SCREW_X:
    back_blank = back_blank.union(box(x - 5, x + 5, Y1 - 0.01, Y1 + 8, PZ0, PZ0 + PANEL_BLK_H[x]))
    back_blank = back_blank.cut(teardrop_z(x, Y1 + 4, PZ0 - 1, PZ0 + 8, SCREW_D, (0, 1)))
back_blank = side_blocks(back_blank, Y1 - 0.01, Y1 + 12, SSY, 1)
# ---------- BOK 0.3 (lewy; prawy = lustro): pelna wysokosc, od tylu przodu do konca, 4 wkrety z fazowanym lbem.
# Pokrywa wchodzi wpustem w rowek u gory boku: przykrecony bok trzyma pokrywe, na pokrywie nie ma zadnych wkretow.
SX0 = REV                             # 0.5
side = box(SX0, T, Y1 + C, D, REV, LZ1)
TNG = 1.3                             # wysuniecie wpustu pokrywy poza krawedz plyty (x 4.2 -> 2.9)
gp = [(T + 1, LZ0 - C), (XI - TNG - C, LZ0 - C), (XI - TNG - C, LZ0 + 0.5 + C), (T + 1, LZ0 + 0.5 + C + (T + 1 - (XI - TNG - C)))]
groove = cq.Workplane("XZ", origin=(0, D + 1, 0)).polyline(gp).close().extrude(D + 2)
# 0.3b (Adam 24.12: klin za slaby) - bez rowka; pokrywa przykrecana z boku do bloczkow pod nia
SIDE_SCREW_Y = (40, 85, 130)            # 0.3: pierwszy dalej od przodu (listwy ekranow)
for y in SIDE_SCREW_Y:
    blk = box(T - 0.01, T + 11, y - 5, y + 5, Z0 + C, Z0 + 10)       # 0.3: szerszy, wkret dalej od krawedzi spodu
    side = side.union(blk).cut(teardrop_z(T + 6, y, Z0 - 1, Z0 + 8, SCREW_D, (1, 0)))
def csk_x(y, z):
    h = cq.Workplane("YZ", origin=(SX0 - 1, 0, 0)).center(y, z).circle(BOLT_D/2).extrude(T + 2)
    cone = cq.Solid.makeCone(CSK_D/2, BOLT_D/2 - 0.01, (CSK_D - BOLT_D)/2, cq.Vector(SX0, y, z), cq.Vector(1, 0, 0))
    return h.union(cq.Workplane().add(cone)).union(cq.Workplane("YZ", origin=(SX0 - 1, 0, 0)).center(y, z).circle(CSK_D/2).extrude(1.0))
SIDE_Y = (SSY, D - SSY)
for y in SIDE_Y:
    for z in SSZ:
        side = side.cut(csk_x(y, z))
LID_SCREW_Y, LSZ = (50.0, 110.0), 61.5   # 0.3b: wkrety pokrywy przez bok
for y in LID_SCREW_Y:
    side = side.cut(csk_x(y, LSZ))
side_r = mirror_x(side)
def chamfer_window(part, cx, cz, w, h, ch=2.0):
    hole = box(cx - w/2, cx + w/2, Y0 - 1, Y1 + 3, cz - h/2, cz + h/2)
    fr = (cq.Workplane("XZ", origin=(0, Y0 + ch, 0)).center(cx, cz).rect(w, h)
          .workplane(offset=ch + 0.01).rect(w + 2*ch + 0.02, h + 2*ch + 0.02).loft())
    return part.cut(hole).cut(fr)
# ---------- EKRANY IPS (0.3): Waveshare Pico-ResTouch-LCD-2.8, wymiary z modelu 3D producenta + pomiar Adama 23.12
# (plytka 52.1, szklo 49.7). Uklad lokalny plytki patrzac OD PRZODU: u od lewej krawedzi plytki, v od dolu.
# Karta SD u gory (jak na rysunku Waveshare), zlacza 2x20 po PRAWEJ patrzac od przodu.
PCB_L, PCB_H = 70.2, 52.2
GLASS_U, GLASS_V = (0.7, 69.9), (0.6, 50.6)        # szklo z dotykiem 69.2 x 50
AA_U, AA_V = (8.8, 67.1), (3.7, 47.5)              # obraz (z modelu), 57.6 x 43.2 wg opisu
HOLES_U, HOLES_V = (4.0, 66.2), (4.6, 47.6)        # otwory Ø2.5 (u gory fasolka 46.8-48.8)
STACK = 3.7                                        # od lica plytki do wierzchu szkla (model 3D)
STANDOFF = 17.2                                    # tulejka + dystans szesciokatny od tylu plytki (pomiar Adama)
SCR_CZ = 35.5                                      # srodek plytki w z (plytka z 9.4-61.6)
BOARD_X0 = (13.2, 91.4)                            # lewe krawedzie plytek (odstep 8 mm na wspolny slupek)
BZ0 = SCR_CZ - PCB_H/2
WIN_W, WIN_H = 62.0, 47.0
for bx in BOARD_X0:
    front = chamfer_window(front, bx + sum(AA_U)/2, BZ0 + sum(AA_V)/2, WIN_W, WIN_H)
# Odbiornik podczerwieni HX1838 na plytce ~19.1 x 15.3 (zdjecie Adama 23.12, papier mm): glowka lezy na plytce,
# patrzy w strone krotszego boku z 2 otworami (rozstaw 11.1, 2.1 od krawedzi), konczy sie ~2.4 mm przed krawedzia.
# Plytka lezy poziomo, elementami do gory, krawedzia z otworami dosunieta do przodu; przykrecona do bloczka pod nia.
# Otwor pod galka, z prawej (Adam 23.12).
IR_ON = False                                      # Adam 23.12: na razie bez pilota - bez otworu i uchwytu IR
IR_X, IR_D = 206.0, 5.5
IR_PCB_W, IR_PCB_L, IR_PCB_T = 15.3, 19.1, 1.6
IR_HEAD_Z = 2.8                                    # os glowki nad wierzchem plytki (zalozenie)
IR_PCB_Z1 = 11.2                                   # wierzch plytki
IR_Z = IR_PCB_Z1 + IR_HEAD_Z                       # 14.0
IR_HOLES = [(IR_X - 5.55, Y1 + 2.1), (IR_X + 5.55, Y1 + 2.1)]
if IR_ON:
  front = front.cut(cq.Workplane("XZ", origin=(0, Y1 + 1, 0)).center(IR_X, IR_Z).circle(IR_D/2).extrude(T + 2))
  front = front.cut(cq.Workplane("XZ", origin=(0, Y0 + 1.0, 0)).center(IR_X, IR_Z).circle(IR_D/2)
                  .workplane(offset=1.01).circle(IR_D/2 + 1.0).loft())          # faza od przodu (szersze pole widzenia)
ir_blk = box(IR_X - 9, IR_X + 9, Y1 - 0.01, Y1 + 8, PZ0, IR_PCB_Z1 - IR_PCB_T)
for hx, hy in IR_HOLES:
    ir_blk = ir_blk.cut(cq.Workplane("XY").workplane(offset=IR_PCB_Z1 - IR_PCB_T - 5).center(hx, hy).circle(0.9).extrude(6))
if IR_ON: front = front.union(ir_blk)
# Dioda sygnalizacyjna 3 mm (Adam 23.12, "wersja 2": sterowana przez radio z wolnego pinu), w miejscu dawnego IR.
# Wciskana od srodka: otwor Ø3.1 (wcisk), tulejka Ø7 x 1 mm od srodka; kolnierz diody Ø3.8 opiera sie o tulejke,
# czubek (ok. 5.3 mm nad kolnierzem) wystaje ~0.3 mm przed lico.
LED_ON = True
SLED_X, SLED_Z, SLED_D, SLED_SLEEVE = IR_X, IR_Z, 3.1, 1.0
if LED_ON:
    front = front.union(cq.Workplane("XZ", origin=(0, Y1 + SLED_SLEEVE, 0)).center(SLED_X, SLED_Z).circle(3.5).extrude(SLED_SLEEVE + 0.01))
    front = front.cut(cq.Workplane("XZ", origin=(0, Y1 + SLED_SLEEVE + 1, 0)).center(SLED_X, SLED_Z).circle(SLED_D/2).extrude(T + SLED_SLEEVE + 2))                         # wkrety M2 (otwory Ø1.8, gl. 5 mm)
ENC = [(193.0, 35.0)]                    # jedna galka halo
for ex, ez in ENC:
    ring = cq.Workplane("XZ", origin=(0, Y1 + 1, 0)).center(ex, ez).circle(16.0).circle(14.0).extrude(T + 2)
    for a in (45, 135):
        ring = ring.cut(cq.Workplane("XZ", origin=(0, Y1 + 1, 0)).center(ex, ez).rect(40, 2.4)
                        .extrude(T + 2).rotate((ex, 0, ez), (ex, 1, ez), a))
    front = front.cut(ring)
    front = front.cut(cq.Workplane("XZ", origin=(0, Y1 + 1, 0)).center(ex, ez).circle(16.0).circle(14.0)
                      .extrude(Y1 + 1 - (Y0 + 2.0)))   # za szprychami pelny pierscien na dyfuzor
    front = front.cut(cq.Workplane("XZ", origin=(0, Y1 + 1, 0)).center(ex, ez).circle(3.75).extrude(T + 2))

# ---------- MOCOWANIE EKRANOW (0.3): szklo zaslania otwory plytki, wiec plytke dociskaja OD TYLU listwy
# przykrecone do dystansow w rogach plytki (wkret M2.5) i do slupkow w przodzie (wkret 2.9 / M3 samogwint.).
GAP = 0.0                                          # szklo dolega do przodu
PCB_Y0 = Y1 + GAP + STACK                          # lico plytki
STRIP_Y0 = PCB_Y0 + 1.6 + STANDOFF                 # tu zaczyna sie listwa (koniec dystansow)
STRIP_T = 4.0
POST_R = 3.5
POSTS_X = (BOARD_X0[0] - 5.0, (BOARD_X0[0] + PCB_L + BOARD_X0[1]) / 2, BOARD_X0[1] + PCB_L + 5.0)
for px in POSTS_X:
    post = cq.Workplane("XZ", origin=(0, STRIP_Y0, 0)).center(px, SCR_CZ).circle(POST_R).extrude(STRIP_Y0 - Y1 + 0.01)
    hole = cq.Workplane("XZ", origin=(0, STRIP_Y0 + 1, 0)).center(px, SCR_CZ).circle(1.25).extrude(13)
    front = front.union(post).cut(hole)
# Ramka swiatloszczelna wokol szkla: scianka 1.2 mm, 0.3 mm luzu do szkla, wysokosc do 0.3 mm pod plytka
FR_T, FR_C = 1.2, 0.3
for bx in BOARD_X0:
    ox0, ox1 = bx + GLASS_U[0] - FR_C - FR_T, bx + GLASS_U[1] + FR_C + FR_T
    oz0, oz1 = BZ0 + GLASS_V[0] - FR_C - FR_T, BZ0 + GLASS_V[1] + FR_C + FR_T
    fr = box(ox0, ox1, Y1 - 0.01, PCB_Y0 - 0.3, oz0, oz1).cut(
         box(ox0 + FR_T, ox1 - FR_T, Y1 - 1, PCB_Y0, oz0 + FR_T, oz1 - FR_T))
    front = front.union(fr)
# Listwy dociskowe (osobne czesci, drukowane na plasko)
SV0, SV1 = BZ0 + 0.6, BZ0 + PCB_H - 0.6
def strip_holes(part, xs):
    for x in xs:
        for v in HOLES_V:
            part = part.cut(cq.Workplane("XZ", origin=(0, STRIP_Y0 + STRIP_T + 1, 0)).center(x, BZ0 + v).circle(1.45).extrude(STRIP_T + 2))
    return part
def post_hole(part, px):
    return part.cut(cq.Workplane("XZ", origin=(0, STRIP_Y0 + STRIP_T + 1, 0)).center(px, SCR_CZ).circle(1.7).extrude(STRIP_T + 2))
def side_strip():   # lewa listwa ekranu 1; prawa listwa ekranu 2 to ta sama czesc obrocona
    bx = BOARD_X0[0]
    st = box(bx + 0.5, bx + 7.5, STRIP_Y0, STRIP_Y0 + STRIP_T, SV0, SV1).edges("|Y").fillet(2)
    ear = box(POSTS_X[0] - 3.7, bx + 2, STRIP_Y0, STRIP_Y0 + STRIP_T, SCR_CZ - 5, SCR_CZ + 5).edges("|Y").fillet(2)
    return post_hole(strip_holes(st.union(ear), [bx + HOLES_U[0]]), POSTS_X[0])
def mid_strip():    # wspolna listwa miedzy ekranami
    x0, x1 = BOARD_X0[0] + PCB_L - 7.5, BOARD_X0[1] + 7.5
    st = box(x0, x1, STRIP_Y0, STRIP_Y0 + STRIP_T, SV0, SV1).edges("|Y").fillet(2)
    st = st.cut(box(x0 + 3, x1 - 3, STRIP_Y0 - 1, STRIP_Y0 + STRIP_T + 1, SV0 + 9, SCR_CZ - 7).edges("|Y").fillet(2))
    st = st.cut(box(x0 + 3, x1 - 3, STRIP_Y0 - 1, STRIP_Y0 + STRIP_T + 1, SCR_CZ + 7, SV1 - 9).edges("|Y").fillet(2))
    return post_hole(strip_holes(st, [BOARD_X0[0] + HOLES_U[1], BOARD_X0[1] + HOLES_U[0]]), POSTS_X[1])
strip_l = side_strip()
strip_r = strip_l.mirror("YZ", basePointVector=((POSTS_X[0] + POSTS_X[2]) / 2, 0, 0))   # dla podgladu (otwory sa symetryczne)
strip_m = mid_strip()
# Oznaczenia na wewnetrznej stronie przodu (czytelne od srodka, wypukle 0.4 mm)
FONT = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
INNER = cq.Plane(origin=(0, Y1 - 0.01, 0), xDir=(-1, 0, 0), normal=(0, 1, 0))   # u = -X, v = Z
def label(txt, x, z, size=3.0):
    return cq.Workplane(INNER).center(-x, z).text(txt, size, 0.41, fontPath=FONT, halign="center", valign="center")
def arrow(x, z, ang, L=3.4, w=1.2, hw=3.0, hl=1.8):
    a = math.radians(ang); ux, uz = math.cos(a), math.sin(a); px, pz = -uz, ux
    pts = [(-L/2, -w/2), (L/2 - hl, -w/2), (L/2 - hl, -hw/2), (L/2, 0), (L/2 - hl, hw/2), (L/2 - hl, w/2), (-L/2, w/2)]
    wp = [(-(x + t*ux + n*px), z + t*uz + n*pz) for t, n in pts]
    return cq.Workplane(INNER).polyline(wp).close().extrude(0.41)
MARK_Z = 6.3                              # pod plytka (u gory koliduje z pokrywa)
for bx in BOARD_X0:
    d = bx + 35.1 - 48
    front = front.union(arrow(36 + d, MARK_Z, 90)).union(label("SD", 44 + d, MARK_Z))
    front = front.union(label("ZŁĄCZA", 64 + d, MARK_Z)).union(arrow(78 + d, MARK_Z, 0))
# ---------- TYL
back = mirror_y(back_blank)
def rr(cx, cz, w, h, r):
    return (cq.Workplane("XZ", origin=(0, D - Y0 + 1, 0)).center(cx, cz).rect(w, h).extrude(T + 3).edges("|Y").fillet(r))
def cyl(cx, cz, d):
    return cq.Workplane("XZ", origin=(0, D - Y0 + 1, 0)).center(cx, cz).circle(d/2).extrude(T + 3)
# Gniazdo zasilania USB-C do montazu panelowego (Adam 18.12): kolnierz ~20 mm z 2 uszami na wkrety,
# korpus z przewodami przechodzi przez sciane od zewnatrz. Wymiary ze zdjecia -> otwory na wkrety jako fasolki.
PWR_X, PWR_Z = 104.0, 25.0     # 0.3 (Adam 25.12): gniazdo przesuniete w lewo (bylo 112.5), zeby WAGO zmiescily sie po obu stronach przed DAC         # v0.7: Adam 20.12 - na srodku tylu, blizej ESP
PWR_BODY = (9.4, 3.7)             # otwor na korpus: korpus 8.9 x 3.2 (suwmiarka Adama) + luz; kolnierz 19.8 x 6.4
PWR_SCR = (15.6, 16.6)            # rozstaw wkretow ~16.1 (zdjecie z gory), mala fasolka na tolerancje, wkret M2
back = back.cut(rr(PWR_X, PWR_Z, PWR_BODY[0], PWR_BODY[1], 1.6))
for sgn in (-1, 1):
    a, b = PWR_SCR[0]/2, PWR_SCR[1]/2
    back = back.cut(rr(PWR_X + sgn*(a + b)/2, PWR_Z, (b - a) + 2.2, 2.2, 1.05))
# DAC PCM5102 z podwojnym RCA (Adam 18.12, wymiary ze zdjecia na papierze mm): plytka 49 x 48.5,
# otwory montazowe 42.3 x 42.4 (2.8 od krawedzi ze zlaczami), RCA co 14.5, tulejka ~8.4.
DAC_CX = 175.0                    # v0.7: Adam 20.12 - DAC w prawo, tam gdzie bylo USB-C
DAC_W, DAC_L = 49.0, 48.5
DAC_Y1 = D - Y1 - 1.0             # krawedz plytki ze zlaczami (kolnierz RCA ~1 mm dalej, dotyka tylu od srodka)
DAC_HX, DAC_HY, DAC_HE = 42.3, 42.4, 2.8
DAC_PLATE, DAC_POST = 2.0, 5.0    # plytka podstawki, wysokosc slupkow
DAC_PCB_Z = Z0 + DAC_PLATE + DAC_POST          # spod plytki DAC
RCA_DZ = 6.5                      # srodek RCA nad gorna strona plytki DAC (zalozenie - do potwierdzenia)
RCA_Z = DAC_PCB_Z + 1.6 + RCA_DZ  # plytka 1.6 mm
RCA_PITCH, RCA_HOLE = 14.5, 10.0
for dx in (-RCA_PITCH/2, RCA_PITCH/2):
    back = back.cut(cyl(DAC_CX + dx, RCA_Z, RCA_HOLE))          # RCA L/P (bez jacka - DAC go nie ma)
for i in range(8):
    back = back.cut(rr(W/2 - 42 + i*12, 50, 4, 14, 1.9))     # wentylacja
# ---------- SPOD 0.3: plyta miedzy bokami, za przodem (z 0.5-4), przykrecana od dolu jak w 0.2
bottom = box(XI, W - XI, Y1 + C, D, REV, T)
def csk(x, y):
    h = cq.Workplane("XY").workplane(offset=-1).center(x, y).circle(BOLT_D/2).extrude(T + 2)
    cone = cq.Solid.makeCone(CSK_D/2, BOLT_D/2 - 0.01, (CSK_D - BOLT_D)/2, cq.Vector(x, y, 0), cq.Vector(0, 0, 1))
    return h.union(cq.Workplane().add(cone)).union(cq.Workplane("XY").workplane(offset=-1).center(x, y).circle(CSK_D/2).extrude(1.0))
for y in SIDE_SCREW_Y:
    bottom = bottom.cut(csk(T + 6, y)).cut(csk(W - T - 6, y))
for x in PANEL_SCREW_X:
    bottom = bottom.cut(csk(x, Y1 + 4))
for x in BACK_SCREW_X:
    bottom = bottom.cut(csk(x, D - Y1 - 4))
for x in (25, W - 25):                                  # wglebienia na gumowe nozki 10 mm
    for y in (20, D - 20):
        bottom = bottom.cut(cq.Workplane("XY").center(x, y).circle(5.2).extrude(REV + 1.0))
VENT_X0, VENT_P = 102.5, 8.5                            # v0.7: wentylacja miedzy ESP (do x 100) a DAC (od x 150.5)
for i in range(6):                                      # wentylacja
    bottom = bottom.cut(box(VENT_X0 + i*VENT_P, VENT_X0 + 4 + i*VENT_P, 40, 140, -1, T + 1).edges("|Z").fillet(1.9))
# ---------- POKRYWA 0.3: plyta miedzy bokami (wierzch rowno z bokami, z 69.5), boczne krawedzie maja wpust-klin,
# ktory wchodzi w rowki bokow. Przod pokrywy lezy na polce przodu, tyl na tylnej scianie; listwa od spodu za tylna
# sciana nie pozwala jej wysunac do tylu. Zadnych wkretow ani otworow w pokrywie.
lid = box(XI, W - XI, Y1 + C, D, LZ0, LZ1)
tp = [(XI + 0.01, LZ0), (XI - TNG, LZ0), (XI - TNG, LZ0 + 0.5), (XI + 0.01, LZ0 + 0.5 + TNG + 0.01)]
tongue = cq.Workplane("XZ", origin=(0, D, 0)).polyline(tp).close().extrude(D - Y1 - C)
# 0.3b: zamiast wpustu bloczki pod pokrywa, przykrecane przez boki (po 2 wkrety na bok, y 50 / 110, z 61.5)
for y in LID_SCREW_Y:
    lb = box(T, T + 9, y - 6, y + 6, LZ0 - 9.5, LZ0 + 0.01).edges("|X and <Z").chamfer(3)
    lb = lb.cut(cq.Workplane("YZ", origin=(T - 1, 0, 0)).center(y, LSZ).circle(SCREW_D/2).extrude(9))
    lid = lid.union(lb).union(mirror_x(lb))
LIP_W, LIP_H = 1.6, 3.0
lid = lid.union(box(20, W - 20, D - Y1 - C - LIP_W, D - Y1 - C, LZ0 - LIP_H, LZ0 + 0.01))
# ---------- DYFUZORY
# Dyfuzor = oprawka na zwykle niebieskie diody 3 mm (stale podswietlenie, bez WS2812).
# Diody wkladane od tylu w slepe otwory, swieca przez 0.5 mm mlecznego PETG w warge w szczelinie.
LED_R = 15.0
LED_ANG = (20, 70, 110, 250, 290, 340)  # omija szprychy; z lewej nic (za przodem jest plytka ekranu 2 do x=177.6)
def led_pos(ex, ez):
    return [(ex + LED_R*math.cos(math.radians(a)), ez + LED_R*math.sin(math.radians(a))) for a in LED_ANG]
def diffuser(ex, ez):
    fl = cq.Workplane("XZ", origin=(0, Y1 + 3.0, 0)).center(ex, ez).circle(19).circle(11).extrude(3.0)
    fl = fl.cut(box(-1e3, 1e3, -1e3, 1e3, 63.5, 1e3))     # jak w 0.1.cut(box(-1e3, 1e3, -1e3, 1e3, -1e3, PZ0 + 0.3))
    # okragly (Adam 23.12): nowe ekrany koncza sie na x 161.6, prawy slupek do x 170.1
    lip = cq.Workplane("XZ", origin=(0, Y1, 0)).center(ex, ez).circle(15.8).circle(14.2).extrude(Y1 - (Y0 + 2.0))
    d = fl.union(lip)
    for lx, lz in led_pos(ex, ez):
        d = d.cut(cq.Workplane("XZ", origin=(0, Y1 + 3.1, 0)).center(lx, lz).circle(1.6).extrude(2.6))
    return d
# ---------- PODSTAWKA DAC (osobna, przyklejana do spodu; najpierw DAC wsunac w otwory RCA, potem kleic)
def dac_holder():
    y0 = DAC_Y1 - DAC_L
    b = box(DAC_CX - DAC_W/2, DAC_CX + DAC_W/2, y0, DAC_Y1, Z0, Z0 + DAC_PLATE).edges("|Z").fillet(2)
    b = b.cut(box(DAC_CX - DAC_W/2 + 9, DAC_CX + DAC_W/2 - 9, y0 + 9, DAC_Y1 - 9, Z0 - 1, Z0 + 5).edges("|Z").fillet(3))
    for hx in (-DAC_HX/2, DAC_HX/2):
        for hy in (DAC_Y1 - DAC_HE, DAC_Y1 - DAC_HE - DAC_HY):
            x, y = DAC_CX + hx, hy
            post = cq.Workplane("XY").workplane(offset=Z0 + DAC_PLATE - 0.01).center(x, y).circle(3.0).extrude(DAC_POST + 0.01)
            b = b.union(post).cut(cq.Workplane("XY").workplane(offset=Z0 + 1.0).center(x, y).circle(1.25).extrude(DAC_PLATE + DAC_POST))
    t = (cq.Workplane("XY").workplane(offset=Z0 + DAC_PLATE - 0.01).center(DAC_CX, DAC_Y1 - 4.5)
         .text("RCA", 3.5, 0.6, fontPath=FONT, halign="center", valign="center"))
    return b.union(t)
# ---------- PODSTAWKA ESP (plytka ESP32-S3 na listwie z zaciskami, Adam 18.12, wymiary ze zdjecia na papierze mm)
# plytka ~71 x 81, otwory M3 rozstaw ~36.2 x 73.3 (po wydruku Adama), ~3.5 od krawedzi z USB-C i ~2.9 od przeciwnej; USB-C w strone tylu
ESP_CX, ESP_Y1 = T + 25.0 + 35.5, 120.0   # v0.7: Adam 20.12 - plytka 25 mm od lewej sciany, na srodku glebokosci (y 40-120)
ESP_W, ESP_L = 71.0, 81.0
ESP_POST = 12.0                   # v0.7: ESP wyzej niz DAC (spod plytki ESP z=18, DAC z=11)
ESP_HX, ESP_HY, ESP_HE = 36.2, 72.3, 3.5   # 19.12 Adam po 2 wydrukach: 74.6 -> 73.3 -> 72.3
def esp_holder():
    pw, y0 = ESP_HX + 8, ESP_Y1 - ESP_HE - ESP_HY - 4
    b = box(ESP_CX - pw/2, ESP_CX + pw/2, y0, ESP_Y1, Z0, Z0 + DAC_PLATE).edges("|Z").fillet(2)
    b = b.cut(box(ESP_CX - pw/2 + 8, ESP_CX + pw/2 - 8, y0 + 9, ESP_Y1 - 9, Z0 - 1, Z0 + 5).edges("|Z").fillet(3))
    for hx in (-ESP_HX/2, ESP_HX/2):
        for y in (ESP_Y1 - ESP_HE, ESP_Y1 - ESP_HE - ESP_HY):
            x = ESP_CX + hx
            post = cq.Workplane("XY").workplane(offset=Z0 + DAC_PLATE - 0.01).center(x, y).circle(3.2).extrude(ESP_POST + 0.01)
            b = b.union(post).cut(cq.Workplane("XY").workplane(offset=Z0 + 1.0).center(x, y).circle(1.25).extrude(DAC_PLATE + ESP_POST))
    t = (cq.Workplane("XY").workplane(offset=Z0 + DAC_PLATE - 0.01).center(ESP_CX, ESP_Y1 - 4.5)
         .text("USB", 3.5, 0.6, fontPath=FONT, halign="center", valign="center"))
    return b.union(t)
# ---------- UCHWYTY NA ZLACZKI WAGO 221-415 (Adam 24.12: jedna na +5 V, jedna na GND), po jednej z kazdej strony
# gniazda zasilania USB-C, w obudowie 0.2 wbudowane w tylna scianke od srodka.
# WAGO 221-415: 30 x 18.8 x 8.6 (karta katalogowa). Spodem do scianki, pionowo (30 mm w gore), dzwigniami do srodka
# obudowy, otworami na przewody NA ZEWNATRZ (od gniazda); od strony gniazda sa wkrety gniazda (x 104.5 i 120.5).
WAGO_L, WAGO_D, WAGO_H = 30.0, 18.8, 8.6
WG_C, WG_T, WG_WALL_H = 0.25, 1.6, 6.0
WG_Z0 = 6.0
WG_Y1 = D - Y1                                      # wewnetrzna strona tylu
# 0.3 (Adam 25.12): otwory na przewody DO GORY. WAGO lezy poziomo (30 mm wzdluz X), przewody wchodza od gory,
# dzwignie do srodka obudowy. Uchwyt otwarty od gory, scianki z lewej, prawej i od dolu.
# Po jednym z kazdej strony gniazda USB-C (Adam 25.12): lewy +5 V, prawy GND.
WG_IX, WG_IZ = WAGO_L + WG_C, WAGO_D + WG_C
WG_OW = WG_IX + 2*WG_T                                # 33.45
WG_XS = (PWR_X - 11.0 - WG_OW, PWR_X + 11.0)          # +5 V lewy x 59.55-93, GND prawy x 115-148.45 (DAC od 150.5)
def wago_holder(x0, _unused=None):
    oz1 = WG_Z0 + WG_T + WG_IZ
    b = box(x0, x0 + WG_OW, WG_Y1 - WG_T - WG_WALL_H, WG_Y1, WG_Z0, oz1)
    b = b.cut(box(x0 + WG_T, x0 + WG_T + WG_IX, WG_Y1 - WG_T - WG_WALL_H - 1, WG_Y1 - WG_T, WG_Z0 + WG_T, oz1 + 1))
    b = b.cut(box(x0 + WG_T + 5, x0 + WG_T + WG_IX - 5, WG_Y1 - WG_T - 1, WG_Y1 + 1, WG_Z0 + WG_T + 4, oz1 - 4).edges("|Y").fillet(2))
    return b
wago = wago_holder(WG_XS[0])
wago_2 = wago_holder(WG_XS[1])
back = back.union(wago).union(wago_2)               # 0.2: uchwyty wbudowane w tyl (Adam 24.12), nic nie trzeba kleic
parts = {"bok_lewy": side, "bok_prawy": side_r, "spod": bottom, "przod": front, "tyl": back,
         "pokrywa": lid, "dyfuzor": diffuser(*ENC[0]), "listwa_boczna": strip_l, "listwa_boczna_2": strip_r, "listwa_srodkowa": strip_m}
bottom = bottom.union(dac_holder()).union(esp_holder())   # v0.7: podstawki wbudowane w spod
parts["spod"] = bottom
if __name__ == "__main__":
    cols = {"bok_lewy": "burlywood", "bok_prawy": "burlywood", "spod": "gray40", "przod": "gray20",
            "tyl": "gray30", "pokrywa": "gray25", "dyfuzor": "white", "podstawka_dac": "orange", "podstawka_esp": "orange",
            "listwa_boczna": "orange", "listwa_boczna_2": "orange", "listwa_srodkowa": "orange", "uchwyt_wago": "orange", "uchwyt_wago_2": "orange"}
    asm = cq.Assembly(name="obudowa_0.3")
    for n, p in parts.items():
        asm.add(p, name=n, color=cq.Color(cols[n]))
    asm.save(os.path.join(OUT, "obudowa_0.3.step"))
    rot = {"bok_lewy": ((0,1,0), -90), "bok_prawy": ((0,1,0), 90), "spod": None, "przod": ((1,0,0), 90),
           "tyl": ((1,0,0), -90), "pokrywa": ((1,0,0), 180), "listwa_paska": ((1,0,0), 90), "dyfuzor": ((1,0,0), -90), "podstawka_dac": None, "podstawka_esp": None,
           "listwa_boczna": ((1,0,0), 90), "listwa_boczna_2": ((1,0,0), 90), "listwa_srodkowa": ((1,0,0), 90), "uchwyt_wago": ((1,0,0), 90), "uchwyt_wago_2": ((1,0,0), 90)}
    for n, p in parts.items():
        if n in ("listwa_boczna_2", "uchwyt_wago_2"): continue          # ta sama czesc co listwa_boczna (drukuj 2 szt.)
        q = p if rot[n] is None else p.rotate((0,0,0), rot[n][0], rot[n][1])
        bb = q.val().BoundingBox(); q = q.translate((-bb.xmin, -bb.ymin, -bb.zmin))
        cq.exporters.export(q, os.path.join(OUT, "stl", n + ".stl"), tolerance=0.05, angularTolerance=0.1)
        bb = q.val().BoundingBox()
        print(n, p.val().isValid(), len(p.solids().vals()), "bed %.1f x %.1f x %.1f" % (bb.xlen, bb.ylen, bb.zlen))
    # probki do wydruku testowego (fragmenty przodu, lezace licem na stole)
    for n, bb_ in (("probka_ekran", box(0, 92, -1, 40, 0, 70)),):
        q = front.intersect(bb_).rotate((0,0,0), (1,0,0), 90)
        b = q.val().BoundingBox(); q = q.translate((-b.xmin, -b.ymin, -b.zmin))
        cq.exporters.export(q, os.path.join(OUT, "stl", n + ".stl"), tolerance=0.05, angularTolerance=0.1)
        b = q.val().BoundingBox(); print(n, "bed %.1f x %.1f x %.1f" % (b.xlen, b.ylen, b.zlen))
    if IR_ON:
     q = front.intersect(box(IR_X - 12, IR_X + 12, -1, 20, 0, 24)).rotate((0,0,0), (1,0,0), 90)
     b = q.val().BoundingBox(); q = q.translate((-b.xmin, -b.ymin, -b.zmin))
     cq.exporters.export(q, os.path.join(OUT, "stl", "probka_ir.stl"), tolerance=0.05, angularTolerance=0.1)
     b = q.val().BoundingBox(); print("probka_ir", "bed %.1f x %.1f x %.1f" % (b.xlen, b.ylen, b.zlen))
    q = back.intersect(box(DAC_CX - 25, DAC_CX + 25, D - 10, D + 1, Z0, Z0 + 30)).rotate((0,0,0), (1,0,0), -90)
    b = q.val().BoundingBox(); q = q.translate((-b.xmin, -b.ymin, -b.zmin))
    cq.exporters.export(q, os.path.join(OUT, "stl", "probka_tyl_rca.stl"), tolerance=0.05, angularTolerance=0.1)
    b = q.val().BoundingBox(); print("probka_tyl_rca", "bed %.1f x %.1f x %.1f" % (b.xlen, b.ylen, b.zlen))
    q = back.intersect(box(PWR_X - 14, PWR_X + 14, D - 10, D + 1, PWR_Z - 8, PWR_Z + 8)).rotate((0,0,0), (1,0,0), -90)
    b = q.val().BoundingBox(); q = q.translate((-b.xmin, -b.ymin, -b.zmin))
    cq.exporters.export(q, os.path.join(OUT, "stl", "probka_tyl_usbc.stl"), tolerance=0.05, angularTolerance=0.1)
    print("RCA_Z", RCA_Z, "DAC_CX", DAC_CX, "RCA x", DAC_CX - RCA_PITCH/2, DAC_CX + RCA_PITCH/2)
    names = list(parts)
    for i in range(len(names)):
        for j in range(i+1, len(names)):
            try: v = parts[names[i]].intersect(parts[names[j]]).val().Volume()
            except Exception: v = 0
            if v > 0.01: print("KOLIZJA", names[i], names[j], round(v, 2))

# ---------- PROBKA DO SHAPR3D: przod + atrapy elektroniki (tylko do ogladania, nie do druku)
def dummies():
    d = {}
    # ekran IPS: plytka, szklo, zlacza 2x20 z tylu (do 9 mm), dystanse do listew, odbiornik IR
    for j, bx in enumerate(BOARD_X0):
        k = j + 1
        d["atrapa_plytka_%d" % k] = box(bx, bx + PCB_L, PCB_Y0, PCB_Y0 + 1.6, BZ0, BZ0 + PCB_H)
        d["atrapa_szklo_%d" % k] = box(bx + GLASS_U[0], bx + GLASS_U[1], Y1 + GAP, PCB_Y0, BZ0 + GLASS_V[0], BZ0 + GLASS_V[1])
        for u in (PCB_L - 12.2, PCB_L - 30.0):     # zlacza zenskie 2.5 mm szer., pelna wysokosc
            d["atrapa_zlacze_%d_%d" % (k, int(u))] = box(bx + u, bx + u + 2.5, PCB_Y0 + 1.6, PCB_Y0 + 1.6 + 9.0, BZ0 + 0.8, BZ0 + 52.1)
        d["atrapa_sd_%d" % k] = box(bx + PCB_L - 58.7, bx + PCB_L - 44.3, PCB_Y0 + 1.6, PCB_Y0 + 1.6 + 2.0, BZ0 + 35.8, BZ0 + 49.6)
        for u in HOLES_U:
            for v in HOLES_V:
                d["atrapa_dystans_%d_%d_%d" % (k, int(u), int(v))] = (cq.Workplane("XZ", origin=(0, STRIP_Y0 - 0.02, 0))
                    .center(bx + u, BZ0 + v).polygon(6, 5.8).extrude(STANDOFF - 0.04))
    if IR_ON: d["atrapa_ir_plytka"] = box(IR_X - IR_PCB_W/2, IR_X + IR_PCB_W/2, Y1 + 0.05, Y1 + IR_PCB_L, IR_PCB_Z1 - IR_PCB_T + 0.02, IR_PCB_Z1)
    if IR_ON: d["atrapa_ir_glowka"] = box(IR_X - 3.55, IR_X + 3.55, Y1 + 2.4, Y1 + 9.5, IR_PCB_Z1 + 0.02, IR_PCB_Z1 + 5.6)
    if IR_ON: d["atrapa_ir_piny"] = box(IR_X - 3.5, IR_X + 3.5, Y1 + IR_PCB_L, Y1 + IR_PCB_L + 6, IR_PCB_Z1 - 1, IR_PCB_Z1)
    # niebieskie diody 3 mm w oprawce, enkodery EC11 (12 x 12 x 6.5)
    for i, (ex, ez) in enumerate(ENC):
        for k, (lx, lz) in enumerate(led_pos(ex, ez)):
            d["atrapa_led_%d_%d" % (i+1, k+1)] = (cq.Workplane("XZ", origin=(0, Y1 + 9.0, 0)).center(lx, lz)
                                               .circle(1.5).extrude(9.0 - 0.5 - 0.05))
        d["atrapa_ec11_%d" % (i+1)] = box(ex - 6, ex + 6, Y1 + 0.3, Y1 + 6.8, ez - 6, ez + 6)  # korpus EC11
    return d
if __name__ == "__main__":
    dm = dummies()
    a2 = cq.Assembly(name="probka_przod_0.3")
    a2.add(front, name="przod", color=cq.Color("gray20"))
    a2.add(parts["dyfuzor"], name="dyfuzor", color=cq.Color(0.95, 0.95, 0.95, 0.6))
    colsd = {"atrapa_plytka_2_8_1": "firebrick", "atrapa_plytka_2_8_2": "firebrick", "atrapa_szklo_2_8_1": "steelblue",
             "atrapa_szklo_2_8_2": "steelblue", "atrapa_piny_2_8_1": "gray10", "atrapa_piny_2_8_2": "gray10",
             "atrapa_ec11_1": "gold", "atrapa_ec11_2": "gold"}
    for n, p in dm.items():
        a2.add(p, name=n, color=cq.Color(colsd.get(n, "blue")))
    a2.save(os.path.join(OUT, "probka_przod_0.3.step"))
    every = {"przod": front, "dyf": parts["dyfuzor"], "listwa_l": strip_l, "listwa_r": strip_r, "listwa_m": strip_m, **dm}
    ks = list(every)
    for i in range(len(ks)):
        for j in range(i+1, len(ks)):
            try: v = every[ks[i]].intersect(every[ks[j]]).val().Volume()
            except Exception: v = 0
            if v > 0.05: print("KOLIZJA_PROBKA", ks[i], ks[j], round(v, 2))
    print("probka ok")
