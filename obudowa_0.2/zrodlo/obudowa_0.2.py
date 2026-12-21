# Obudowa Sparrow 0.2 (2026-12-21; z obudowy 0.1 = v0.7) - dwa ekrany 2.8" dotykowe obok siebie + jedna galka halo. 225 x 160 x 70.
# Zmiana: pokrywa nie jest wsuwana - pelna plyta lezy na bokach, przodzie i tyle (jak spod), bez widocznych wkretow.
# Pokrywa ma 4 slupki przy bokach, przykrecane od spodu (Adam 21.12 wybral wariant A).
# Mocowanie ekranow jak sprawdzone w v0.3 (slupki 76.1 x 44.4, okno 2 mm w lewo wzgledem szkla).
# Wszystkie czesci drukowane na plasko, licem zewnetrznym do stolu, bez podpor.
# Spod przykrecany od dolu do bokow, przodu i tylu; pokrywa przykrecana od dolu przez spod w jej slupki.
import cadquery as cq, math, os, sys
OUT = sys.argv[1]; os.makedirs(os.path.join(OUT, "stl"), exist_ok=True)
W, D, H, T = 225.0, 160.0, 70.0, 4.0     # v0.5: Adam 16.12 - szerokosc 225, wolne miejsce za galka (galka zostaje x 189)
C = 0.2            # luz
GD = 1.2           # glebokosc rowka w boku
TG = 2.0           # grubosc piora (pierwsze 2 mm plyty od lica, lezy na stole)
REC = 2.0          # cofniecie przodu, tylu i pokrywy wzgledem krawedzi bokow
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

Z0 = T                     # gorna powierzchnia spodu - na niej stoja boki, przod i tyl
Y0, Y1 = REC, REC + T      # przod: lico zewn. i wewn.
XI = T + C                 # krawedz plyty miedzy bokami
TIP = T - GD + C           # koniec piora
# obudowa 0.2: pokrywa = pelna plyta W x D na wierzchu (jak spod), boki/przod/tyl koncza sie pod nia
LZ1 = H                    # 70
LZ0 = H - T                # 66 - gorna krawedz bokow, spod pokrywy
# ---------- BOK (lewy; prawy = lustro)
side = box(0, T, 0, D, Z0, LZ0)
g = box(T - GD, T + 1, Y0 - C, Y0 + TG + C, Z0 - 1, LZ0 + 1)          # rowek na przod
side = side.cut(g).cut(mirror_y(g))
SIDE_SCREW_Y = (30, 80, 130)
for y in SIDE_SCREW_Y:
    blk = box(T - 0.01, T + 8, y - 5, y + 5, Z0, Z0 + 10)
    side = side.union(blk).cut(teardrop_z(T + 4, y, Z0 - 1, Z0 + 8, SCREW_D, (1, 0)))
side_r = mirror_x(side)
# ---------- PRZOD
PZ0, PZ1 = Z0 + C, LZ0 - C
front = box(XI, W - XI, Y0, Y1, PZ0, PZ1).union(box(TIP, W - TIP, Y0, Y0 + TG, PZ0, PZ1))
PANEL_SCREW_X = (25.0, 193.0)  # v0.5: lewy = niski bloczek pod ekranem 1 (plytka od z=10), prawy pod galka
PANEL_BLK_H = {25.0: 5.4, 193.0: 10.0, 210.0: 10.0}
BACK_SCREW_X = (25.0, 210.0)   # v0.7: prawy bloczek tylu przesuniety z 193 na 210 (miejsce na DAC)
back_blank = front
for x in BACK_SCREW_X:
    back_blank = back_blank.union(box(x - 5, x + 5, Y1 - 0.01, Y1 + 8, PZ0, PZ0 + PANEL_BLK_H[x]))
    back_blank = back_blank.cut(teardrop_z(x, Y1 + 4, PZ0 - 1, PZ0 + 8, SCREW_D, (0, 1)))
for x in PANEL_SCREW_X:
    front = front.union(box(x - 5, x + 5, Y1 - 0.01, Y1 + 8, PZ0, PZ0 + PANEL_BLK_H[x]))
    front = front.cut(teardrop_z(x, Y1 + 4, PZ0 - 1, PZ0 + 8, SCREW_D, (0, 1)))
def chamfer_window(part, cx, cz, w, h, ch=2.0):
    hole = box(cx - w/2, cx + w/2, Y0 - 1, Y1 + 3, cz - h/2, cz + h/2)
    fr = (cq.Workplane("XZ", origin=(0, Y0 + ch, 0)).center(cx, cz).rect(w, h)
          .workplane(offset=ch + 0.01).rect(w + 2*ch + 0.02, h + 2*ch + 0.02).loft())
    return part.cut(hole).cut(fr)
SCREENS = (45.9, 132.5)                  # srodki szkla: plytki 5.0-91.0 i 91.6-177.6 (na styk, 0.6 mm)
WIN_DX = -2.0                            # okno 2 mm w LEWO (patrzac od przodu) wzgledem szkla - Adam 16.12 po 2 probkach
for c in SCREENS:
    front = chamfer_window(front, c + WIN_DX, 35, 62, 47)      # ekran 2.8"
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

# ---------- MOCOWANIE EKRANOW
# Ekran 2.8" ILI9341 SPI V1.2 (czerwona plytka 86 x 50). v0.3: wymiary ZMIERZONE na zdjeciach Adama (2026-12-16):
# otwory Ø3.2, rozstaw 76.1 x 44.4, ~2.85 mm od krawedzi bez pinow, ~7.0 mm od krawedzi z pinami, ~2.8 od gory/dolu.
# Szklo z dotykiem 69.1 x 50 lezy na srodku MIEDZY otworami (nie na srodku plytki) -> plytka przesunieta o 2.05 mm.
# Piny (zlacze) po PRAWEJ patrzac od przodu radia (po lewej patrzac od srodka) - inaczej plytka nie miesci sie przy boku.
SCR_CZ = 35
PCB_L, PCB_H = 86.0, 50.0
HOLE_DX, HOLE_DZ = 76.1, 44.4
HOLE_EDGE = 2.85                         # od krawedzi bez pinow (lewej od przodu)
GLASS_L = 69.1
STACK = 4.4                              # od lica plytki do wierzchu szkla z dotykiem - v0.5b: zmierzone ze zdjec wydruku (bylo 5.5 -> szpara 1.6 mm)
GAP = 0.0                                # szklo dolega do przodu (Adam 16.12)
POST_Y1 = Y1 + GAP + STACK               # tu lezy plytka
POST_R = 3.0                             # slupek Ø6: ~0.5 mm luzu do konca szkla
SCR_HOLES = [(c + sx*HOLE_DX/2, SCR_CZ + sz*HOLE_DZ/2) for c in SCREENS for sx in (-1, 1) for sz in (-1, 1)]
for hx, hz in SCR_HOLES:
    post = cq.Workplane("XZ", origin=(0, POST_Y1, 0)).center(hx, hz).circle(POST_R).extrude(POST_Y1 - Y1 + 0.01)
    hole = (cq.Workplane("XZ", origin=(0, POST_Y1 + 1, 0)).center(hx, hz).circle(1.25)
            .extrude(POST_Y1 - Y1 - 1.0 + 1))  # okragly otwor Ø2.5 pod wkret 2.9 / M3 samogwintujacy, gl. 5 mm
    front = front.union(post).cut(hole)
# Ramka swiatloszczelna wokol szkla (Adam 16.12): scianka 1.2 mm, 0.3 mm luzu do szkla, wysokosc do 0.3 mm pod plytka
FR_T, FR_C = 1.2, 0.3
GLASS_H = 50.0
for c in SCREENS:
    ox0, ox1 = c - GLASS_L/2 - FR_C - FR_T, c + GLASS_L/2 + FR_C + FR_T
    oz0, oz1 = SCR_CZ - GLASS_H/2 - FR_C - FR_T, SCR_CZ + GLASS_H/2 + FR_C + FR_T
    fr = box(ox0, ox1, Y1 - 0.01, POST_Y1 - 0.3, oz0, oz1).cut(
         box(ox0 + FR_T, ox1 - FR_T, Y1 - 1, POST_Y1, oz0 + FR_T, oz1 - FR_T))
    front = front.union(fr)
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
MARK_Z = 6.3                              # pod oknem (u gory koliduje z pokrywa)
for c in SCREENS:
    d = c - 48
    front = front.union(arrow(36 + d, MARK_Z, 90)).union(label("GÓRA", 48 + d, MARK_Z))
    front = front.union(label("PINY", 68 + d, MARK_Z)).union(arrow(80 + d, MARK_Z, 0))
# ---------- TYL
back = mirror_y(back_blank)
def rr(cx, cz, w, h, r):
    return (cq.Workplane("XZ", origin=(0, D - Y0 + 1, 0)).center(cx, cz).rect(w, h).extrude(T + 3).edges("|Y").fillet(r))
def cyl(cx, cz, d):
    return cq.Workplane("XZ", origin=(0, D - Y0 + 1, 0)).center(cx, cz).circle(d/2).extrude(T + 3)
# Gniazdo zasilania USB-C do montazu panelowego (Adam 18.12): kolnierz ~20 mm z 2 uszami na wkrety,
# korpus z przewodami przechodzi przez sciane od zewnatrz. Wymiary ze zdjecia -> otwory na wkrety jako fasolki.
PWR_X, PWR_Z = W/2, 25.0         # v0.7: Adam 20.12 - na srodku tylu, blizej ESP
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
# ---------- SPOD (pelny obrys 200 x 160, przykrecany od dolu)
bottom = box(0, W, 0, D, 0, T)
def csk(x, y):
    h = cq.Workplane("XY").workplane(offset=-1).center(x, y).circle(BOLT_D/2).extrude(T + 2)
    cone = cq.Solid.makeCone(CSK_D/2, BOLT_D/2 - 0.01, (CSK_D - BOLT_D)/2, cq.Vector(x, y, 0), cq.Vector(0, 0, 1))
    return h.union(cq.Workplane().add(cone)).union(cq.Workplane("XY").workplane(offset=-1).center(x, y).circle(CSK_D/2).extrude(1.0))
for y in SIDE_SCREW_Y:
    bottom = bottom.cut(csk(T + 4, y)).cut(csk(W - T - 4, y))
for x in PANEL_SCREW_X:
    bottom = bottom.cut(csk(x, Y1 + 4))
for x in BACK_SCREW_X:
    bottom = bottom.cut(csk(x, D - Y1 - 4))
# obudowa 0.2: slupki pokrywy przy bokach (omijaja bloczki bokow y 30/80/130, ESP od x 29, DAC do x 199.5)
COL_Y = (55.0, 105.0)
COL_A = 10.0                                    # slupek 10 x 10
COL_X = (XI, W - XI - COL_A)                    # x poczatku slupka: 4.2 od lewej, lustrzanie z prawej
COL_HOLE_DEPTH = 15.0
COLS = [(x0 + COL_A/2, y) for x0 in COL_X for y in COL_Y]   # osie wkretow
for x, y in COLS:
    bottom = bottom.cut(csk(x, y))
for x in (25, W - 25):                                  # wglebienia na gumowe nozki 10 mm
    for y in (20, D - 20):
        bottom = bottom.cut(cq.Workplane("XY").center(x, y).circle(5.2).extrude(1.0))
VENT_X0, VENT_P = 102.5, 8.5                            # v0.7: wentylacja miedzy ESP (do x 100) a DAC (od x 150.5)
for i in range(6):                                      # wentylacja
    bottom = bottom.cut(box(VENT_X0 + i*VENT_P, VENT_X0 + 4 + i*VENT_P, 40, 140, -1, T + 1).edges("|Z").fillet(1.9))
# ---------- POKRYWA (obudowa 0.2): pelna plyta jak spod, od spodu kolnierz miedzy sciankami i 4 slupki do dna,
# przykrecana od dolu 4 wkretami przez spod (te same wkrety co boki). Na wierzchu zadnych otworow.
LIP_W, LIP_H = 1.6, 3.0                          # kolnierz: trzyma boki prosto i ustawia pokrywe
lid = box(0, W, 0, D, LZ0, LZ1)
lx0, lx1, ly0, ly1 = XI, W - XI, Y1 + C, D - Y1 - C
lip = box(lx0, lx1, ly0, ly1, LZ0 - LIP_H, LZ0 + 0.01).cut(box(lx0 + LIP_W, lx1 - LIP_W, ly0 + LIP_W, ly1 - LIP_W, LZ0 - LIP_H - 1, LZ0 + 1))
lid = lid.union(lip)
for x, y in COLS:
    col = box(x - COL_A/2, x + COL_A/2, y - COL_A/2, y + COL_A/2, Z0 + C, LZ0 + 0.01).edges("|Z").fillet(1.0)
    col = col.cut(cq.Workplane("XY").workplane(offset=Z0 + C - 1).center(x, y).circle(SCREW_D/2).extrude(COL_HOLE_DEPTH + 1))
    lid = lid.union(col)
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
    fl = fl.cut(box(-1e3, 178.2, -1e3, 1e3, -1e3, 1e3))   # nie wchodzi pod plytke ekranu 2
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
parts = {"bok_lewy": side, "bok_prawy": side_r, "spod": bottom, "przod": front, "tyl": back,
         "pokrywa": lid, "dyfuzor": diffuser(*ENC[0]), }
bottom = bottom.union(dac_holder()).union(esp_holder())   # v0.7: podstawki wbudowane w spod
parts["spod"] = bottom
if __name__ == "__main__":
    cols = {"bok_lewy": "burlywood", "bok_prawy": "burlywood", "spod": "gray40", "przod": "gray20",
            "tyl": "gray30", "pokrywa": "gray25", "dyfuzor": "white", "podstawka_dac": "orange", "podstawka_esp": "orange"}
    asm = cq.Assembly(name="obudowa_0.2")
    for n, p in parts.items():
        asm.add(p, name=n, color=cq.Color(cols[n]))
    asm.save(os.path.join(OUT, "obudowa_0.2.step"))
    rot = {"bok_lewy": ((0,1,0), -90), "bok_prawy": ((0,1,0), 90), "spod": None, "przod": ((1,0,0), 90),
           "tyl": ((1,0,0), -90), "pokrywa": ((1,0,0), 180), "listwa_paska": ((1,0,0), 90), "dyfuzor": ((1,0,0), -90), "podstawka_dac": None, "podstawka_esp": None}
    for n, p in parts.items():
        q = p if rot[n] is None else p.rotate((0,0,0), rot[n][0], rot[n][1])
        bb = q.val().BoundingBox(); q = q.translate((-bb.xmin, -bb.ymin, -bb.zmin))
        cq.exporters.export(q, os.path.join(OUT, "stl", n + ".stl"), tolerance=0.05, angularTolerance=0.1)
        bb = q.val().BoundingBox()
        print(n, p.val().isValid(), len(p.solids().vals()), "bed %.1f x %.1f x %.1f" % (bb.xlen, bb.ylen, bb.zlen))
    # probki do wydruku testowego (fragmenty przodu, lezace licem na stole)
    for n, bb_ in (("probka_ekran", box(0, 100, -1, 30, 0, 70)),):
        q = front.intersect(bb_).rotate((0,0,0), (1,0,0), 90)
        b = q.val().BoundingBox(); q = q.translate((-b.xmin, -b.ymin, -b.zmin))
        cq.exporters.export(q, os.path.join(OUT, "stl", n + ".stl"), tolerance=0.05, angularTolerance=0.1)
        b = q.val().BoundingBox(); print(n, "bed %.1f x %.1f x %.1f" % (b.xlen, b.ylen, b.zlen))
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
    # ekran 2.8": plytka + szklo z dotykiem (szklo 69.2 x 50 zalozone, obraz 57.6 x 43.2)
    for j, c in enumerate(SCREENS):
        x0 = c - HOLE_DX/2 - HOLE_EDGE
        pcb = box(x0, x0 + PCB_L, POST_Y1, POST_Y1 + 1.6, SCR_CZ - PCB_H/2, SCR_CZ + PCB_H/2)
        for hx, hz in SCR_HOLES:
            pcb = pcb.cut(cq.Workplane("XZ", origin=(0, POST_Y1 + 2, 0)).center(hx, hz).circle(1.6).extrude(3))
        d["atrapa_plytka_2_8_%d" % (j+1)] = pcb
        d["atrapa_szklo_2_8_%d" % (j+1)] = box(c - GLASS_L/2, c + GLASS_L/2, Y1 + GAP, POST_Y1, SCR_CZ - 25, SCR_CZ + 25)
        d["atrapa_piny_2_8_%d" % (j+1)] = box(x0 + PCB_L - 4.0, x0 + PCB_L - 1.5, POST_Y1 + 1.6, POST_Y1 + 12, SCR_CZ - 18, SCR_CZ + 18)
    # niebieskie diody 3 mm w oprawce, enkodery EC11 (12 x 12 x 6.5)
    for i, (ex, ez) in enumerate(ENC):
        for k, (lx, lz) in enumerate(led_pos(ex, ez)):
            d["atrapa_led_%d_%d" % (i+1, k+1)] = (cq.Workplane("XZ", origin=(0, Y1 + 9.0, 0)).center(lx, lz)
                                               .circle(1.5).extrude(9.0 - 0.5 - 0.05))
        d["atrapa_ec11_%d" % (i+1)] = box(ex - 6, ex + 6, Y1 + 0.3, Y1 + 6.8, ez - 6, ez + 6)  # korpus EC11
    return d
if __name__ == "__main__":
    dm = dummies()
    a2 = cq.Assembly(name="probka_przod_v0.5")
    a2.add(front, name="przod", color=cq.Color("gray20"))
    a2.add(parts["dyfuzor"], name="dyfuzor", color=cq.Color(0.95, 0.95, 0.95, 0.6))
    colsd = {"atrapa_plytka_2_8_1": "firebrick", "atrapa_plytka_2_8_2": "firebrick", "atrapa_szklo_2_8_1": "steelblue",
             "atrapa_szklo_2_8_2": "steelblue", "atrapa_piny_2_8_1": "gray10", "atrapa_piny_2_8_2": "gray10",
             "atrapa_ec11_1": "gold", "atrapa_ec11_2": "gold"}
    for n, p in dm.items():
        a2.add(p, name=n, color=cq.Color(colsd.get(n, "blue")))
    a2.save(os.path.join(OUT, "probka_przod_v0.5.step"))
    every = {"przod": front, "dyf": parts["dyfuzor"], **dm}
    ks = list(every)
    for i in range(len(ks)):
        for j in range(i+1, len(ks)):
            try: v = every[ks[i]].intersect(every[ks[j]]).val().Volume()
            except Exception: v = 0
            if v > 0.05: print("KOLIZJA_PROBKA", ks[i], ks[j], round(v, 2))
    print("probka ok")
