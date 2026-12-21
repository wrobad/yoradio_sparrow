# Galka v0.3 "halo" (2026-12-16): swiatlo wychodzi ZZA galki, od tylu.
# Galka Ø36 zaslania szczeline swietlna Ø28-32 w przodzie. Od spodu ma pusta komore (do r=16.5),
# do ktorej swieca diody; swiatlo odbija sie i wychodzi szczelina SZCZ miedzy galka a przodem -> poswiata wokol galki.
import cadquery as cq, math, os, sys
OUT = sys.argv[1]; os.makedirs(os.path.join(OUT, "stl"), exist_ok=True)
D_K, H_K = 36.0, 16.0          # galka Ø36 (wieksza niz szczelina Ø32)
RIM = 1.6                      # grubosc scianki kolnierza
CAV = 7.0                      # glebokosc komory od spodu
SLV_R = 6.0                    # tuleja na walek
SH_D, SH_DEPTH = 6.0, 12.0      # walek enkodera Adama: okragly Ø5.9-6.0, naciety (sprezynuje) -> wcisk, bez wkreta (19.12)
# Z=0 = wierzch galki (na stole), Z=H_K = spod (strona przodu radia)
k = cq.Workplane("XY").circle(D_K/2).extrude(H_K)
k = k.faces("<Z").edges().chamfer(1.5)
for i in range(48):            # karbowanie pionowe
    a = 2*math.pi*i/48
    k = k.cut(cq.Workplane("XY").center((D_K/2+0.3)*math.cos(a), (D_K/2+0.3)*math.sin(a))
              .circle(0.9).extrude(H_K - 3.5).translate((0, 0, 1.6)))
k = k.cut(cq.Workplane("XY").center(0, D_K/2 - 7).rect(1.6, 9).extrude(0.8))   # znacznik
# komora od spodu: stozkowa (sciana rozszerza sie ku dolowi 45 st.), zeby swiatlo odbijalo sie na zewnatrz
r_top = D_K/2 - RIM - CAV*0.6
cav = (cq.Workplane("XY").workplane(offset=H_K - CAV).circle(r_top)
       .workplane(offset=CAV + 0.01).circle(D_K/2 - RIM).loft())
k = k.cut(cav).union(cq.Workplane("XY").workplane(offset=H_K - CAV - 0.01).circle(SLV_R).extrude(CAV + 0.01))
hole = cq.Workplane("XY").workplane(offset=H_K - SH_DEPTH).circle(SH_D/2).extrude(SH_DEPTH + 0.1)
k = k.cut(hole)
k = k.cut(cq.Workplane("XY").workplane(offset=H_K - 0.6).circle(SH_D/2 + 0.6).extrude(0.7))
v = k.val(); print("valid", v.isValid(), "solids", len(k.solids().vals()), "vol %.0f" % v.Volume())
cq.exporters.export(k, os.path.join(OUT, "stl", "galka.stl"), tolerance=0.03, angularTolerance=0.1)
cq.exporters.export(k, os.path.join(OUT, "galka.step"))
