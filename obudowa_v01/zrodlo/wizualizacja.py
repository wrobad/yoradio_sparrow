import numpy as np, trimesh, glob, os, sys, math
from numba import njit
from PIL import Image, ImageDraw, ImageFont
A = "/tmp/o3/asm"; F = "/usr/share/fonts/truetype/dejavu/"
KX, KZ = 193.0, 35.0
FIELD = (9.0, 171.0, 6.0, 64.0)
SILVER, BLACK = (150, 152, 156), (16, 16, 18)
col = {"bok_lewy": (40,40,44), "bok_prawy": (40,40,44), "spod": (36,36,40), "tyl": (40,40,44),
       "pokrywa": (46,46,50), "galka": (165,167,170), "dyfuzor": (140,170,255), "atrapa_szklo_1": (8,10,18), "atrapa_szklo_2": (8,10,18),
       "listwa_boczna": (200,120,40), "listwa_boczna_2": (200,120,40), "listwa_srodkowa": (200,120,40), "atrapa_plytka_1": (30,60,40), "atrapa_plytka_2": (30,60,40)}
def load(explode=0.0):
    ms = []
    off = {"pokrywa": (0, 0, 60), "bok_lewy": (-60, 0, 0), "bok_prawy": (60, 0, 0), "przod": (0, -70, 0), "spod": (0, 0, -40),
           "tyl": (0, 50, 0), "galka": (0, -110, 0), "dyfuzor": (0, -40, 0)}
    for f in sorted(glob.glob(A + "/*.stl")):
        n = os.path.basename(f)[:-4]
        if explode and n.startswith("atrapa"): continue
        m0 = trimesh.load(f); ms.append([n, m0, face_colors(n, m0)])
    k = trimesh.load("/tmp/o3/out/stl/galka.stl"); v = k.vertices
    g = trimesh.Trimesh(np.c_[v[:,0] + KX, -18.5 + v[:,2], v[:,1] + KZ], k.faces[:, ::-1], process=False); ms.append(["galka", g, face_colors("galka", g)])
    if explode:
        for e in ms:
            o = off.get(e[0], (0, 0, 0)); e[1] = e[1].copy(); e[1].apply_translation(np.array(o) * explode)
    return ms
def face_colors(n, m):
    c = m.triangles_center; N = len(c)
    if n == "przod":
        out = np.tile(np.array(SILVER, float), (N, 1))
        inf = (c[:,0] > FIELD[0]-0.01) & (c[:,0] < FIELD[1]+0.01) & (c[:,2] > FIELD[2]-0.01) & (c[:,2] < FIELD[3]+0.01) & (c[:,1] < 6)
        out[inf] = BLACK
        out[c[:,1] > 0.7] = (60, 60, 64)
        out[(c[:,1] < 0.65) & ~inf] = SILVER
        return out
    return np.tile(np.array(col.get(n, (90,90,90)), float), (N, 1))
@njit(cache=True)
def raster(P, Zc, Cf, ids, W, H, img, zb, idb, persp):
    for t in range(P.shape[0]):
        x0,y0 = P[t,0,0],P[t,0,1]; x1,y1 = P[t,1,0],P[t,1,1]; x2,y2 = P[t,2,0],P[t,2,1]
        area = (x1-x0)*(y2-y0)-(x2-x0)*(y1-y0)
        if abs(area) < 1e-9: continue
        xmin = max(int(min(x0,x1,x2)),0); xmax = min(int(max(x0,x1,x2))+1, W-1)
        ymin = max(int(min(y0,y1,y2)),0); ymax = min(int(max(y0,y1,y2))+1, H-1)
        for py in range(ymin, ymax+1):
            for px in range(xmin, xmax+1):
                fx = px+0.5; fy = py+0.5
                w0 = ((x1-fx)*(y2-fy)-(x2-fx)*(y1-fy))/area
                w1 = ((x2-fx)*(y0-fy)-(x0-fx)*(y2-fy))/area
                w2 = 1.0-w0-w1
                if w0 < 0 or w1 < 0 or w2 < 0: continue
                z = 1.0/(w0/Zc[t,0]+w1/Zc[t,1]+w2/Zc[t,2]) if persp else w0*Zc[t,0]+w1*Zc[t,1]+w2*Zc[t,2]
                if z < zb[py,px]:
                    zb[py,px] = z; img[py,px,0] = Cf[t,0]; img[py,px,1] = Cf[t,1]; img[py,px,2] = Cf[t,2]; idb[py,px] = ids[t]
def look(eye, tgt):
    f = tgt - eye; f /= np.linalg.norm(f); up = np.array([0,0,1.0])
    r = np.cross(f, up); r /= np.linalg.norm(r); u = np.cross(r, f)
    return r, u, f
def render(ms, eye, tgt, W=1800, H=1100, fov=26, ortho=None, ss=2, bg=(236,237,240), screens=True):
    W2, H2 = W*ss, H*ss
    eye = np.array(eye, float); tgt = np.array(tgt, float); r, u, f = look(eye, tgt)
    L1 = -f + 0.7*u - 0.45*r; L1 /= np.linalg.norm(L1); L2 = -0.3*f + 0.8*r + 0.2*u; L2 /= np.linalg.norm(L2)
    Ps, Zs, Cs, Is = [], [], [], []; names = []
    for i, (n, m, base) in enumerate(ms):
        v = m.vertices - eye; cx, cy, cz = v@r, v@u, v@f
        if ortho: sx = cx/ortho*W2/2 + W2/2; sy = -cy/ortho*W2/2 + H2/2
        else:
            fl = W2/2/math.tan(math.radians(fov)/2); sx = cx/cz*fl + W2/2; sy = -cy/cz*fl + H2/2
        P = np.stack([sx, sy], 1)[m.faces]; Z = cz[m.faces]
        nrm = m.face_normals
        d1 = np.clip(nrm@L1, 0, 1); d2 = np.clip(nrm@L2, 0, 1)
        vd = -(m.triangles_center - eye); vd /= np.linalg.norm(vd, axis=1)[:,None]
        h = L1 + vd; h /= np.linalg.norm(h, axis=1)[:,None]; spec = np.clip((nrm*h).sum(1), 0, 1)**40
        shade = 0.32 + 0.55*d1 + 0.22*d2
        c = base*shade[:,None] + 255*0.25*spec[:,None]*(1 if n in ("przod", "galka") else 0.5)
        if n == "dyfuzor": c = np.tile(np.array([150, 185, 255.]), (len(c), 1))
        Ps.append(P); Zs.append(Z); Cs.append(np.clip(c, 0, 255)); Is.append(np.full(len(P), i)); names.append(n)
    P = np.concatenate(Ps).astype(np.float64); Z = np.concatenate(Zs).astype(np.float64); C = np.concatenate(Cs).astype(np.uint8); I = np.concatenate(Is).astype(np.int32)
    img = np.empty((H2, W2, 3), np.uint8); img[:] = bg; zb = np.full((H2, W2), 1e18); idb = np.full((H2, W2), -1, np.int32)
    raster(P, Z, C, I, W2, H2, img, zb, idb, ortho is None)
    # krawedzie (kontur) z bufora id i glebokosci
    e = np.zeros((H2, W2), bool)
    e[1:,:] |= idb[1:,:] != idb[:-1,:]; e[:,1:] |= idb[:,1:] != idb[:,:-1]
    zz = np.where(zb > 1e17, 1e5, zb); e[1:,:] |= np.abs(zz[1:,:]-zz[:-1,:]) > 4; e[:,1:] |= np.abs(zz[:,1:]-zz[:,:-1]) > 4
    img[e] = (img[e]*0.45).astype(np.uint8)
    if screens:
        # obrazy na ekranach: piksele szkla -> wspolrzedne swiata z bufora glebokosci
        for k, gname in enumerate(("atrapa_szklo_1", "atrapa_szklo_2")):
            if gname not in names: continue
            gi = names.index(gname); mask = idb == gi
            ys, xs = np.nonzero(mask)
            if len(xs) == 0: continue
            if ortho: cx = (xs+0.5-W2/2)/(W2/2)*ortho; cy = -(ys+0.5-H2/2)/(W2/2)*ortho; pts = eye + np.outer(cx, r) + np.outer(cy, u) + np.outer(zb[ys,xs], f)
            else:
                fl = W2/2/math.tan(math.radians(fov)/2); dz = zb[ys, xs]
                cx = (xs+0.5-W2/2)/fl*dz; cy = -(ys+0.5-H2/2)/fl*dz; pts = eye + np.outer(cx, r) + np.outer(cy, u) + np.outer(dz, f)
            ui = screen_ui(k+1); bx = (13.2, 91.4)[k]
            uu = (pts[:,0] - (bx + 8.8)) / 58.3; vv = (pts[:,2] - (9.4 + 3.7)) / 43.8
            ok = (uu >= 0) & (uu < 1) & (vv >= 0) & (vv < 1) & (pts[:,1] < 4.6)
            px = (uu[ok]*ui.shape[1]).astype(int); py = ((1-vv[ok])*ui.shape[0]).astype(int)
            img[ys[ok], xs[ok]] = ui[py, px]
    return Image.fromarray(img).resize((W, H), Image.LANCZOS)
def screen_ui(kind):
    W, H = 640, 480; im = Image.new("RGB", (W, H), (6, 10, 22)); d = ImageDraw.Draw(im)
    fb = lambda s: ImageFont.truetype(F + "DejaVuSans-Bold.ttf", s); fr = lambda s: ImageFont.truetype(F + "DejaVuSans.ttf", s)
    if kind == 1:
        for y in range(H): d.line([(0, y), (W, y)], fill=(8, 14 + y//24, 34 + y//10))
        d.text((20, 16), "Radio 357", font=fb(30), fill=(230, 236, 255)); d.text((W-20, 18), "22:59", font=fb(28), fill=(150, 200, 255), anchor="ra")
        d.text((W//2, 190), "22:59", font=fb(150), fill=(235, 240, 255), anchor="mm")
        d.text((W//2, 300), "czwartek, 24 grudnia", font=fr(30), fill=(150, 175, 230), anchor="mm")
        d.text((24, 360), "Teraz gra:", font=fr(24), fill=(110, 140, 210)); d.text((24, 392), "Kolędy na żywo", font=fb(32), fill=(225, 232, 255))
        d.rectangle([24, 446, W-24, 456], fill=(30, 45, 90)); d.rectangle([24, 446, 24 + int((W-48)*0.62), 456], fill=(70, 160, 255))
    else:
        d.text((18, 14), "STEREO LEVEL", font=fb(26), fill=(200, 215, 255)); d.text((W-18, 14), "VOL 62", font=fb(26), fill=(120, 200, 255), anchor="ra")
        for j, (lab, val) in enumerate((("L", 0.78), ("R", 0.72))):
            y0 = 110 + j*130; d.text((24, y0 + 22), lab, font=fb(36), fill=(220, 230, 255))
            for s in range(36):
                x = 80 + s*15; on = s/36 < val; c = (40, 210, 230) if s < 27 else (240, 200, 60) if s < 32 else (240, 80, 70)
                d.rectangle([x, y0, x + 10, y0 + 70], fill=c if on else (20, 32, 50))
        d.text((24, 380), "Radio 357", font=fb(30), fill=(225, 232, 255)); d.text((24, 420), "MP3 128 kb/s  48 kHz  STEREO", font=fr(24), fill=(120, 160, 220))
    return np.array(im)
if __name__ == "__main__":
    out = sys.argv[1]; os.makedirs(out, exist_ok=True)
    ms = load()
    render(ms, (-190, -420, 230), (112, 75, 30), fov=30).save(out + "/widok_3-4_lewo.png")
    render(ms, (460, -380, 200), (112, 75, 30), fov=30).save(out + "/widok_3-4_prawo.png")
    render(ms, (112.5, -2000, 35), (112.5, 0, 35), W=1800, H=700, ortho=125).save(out + "/widok_przod.png")
    render(ms, (-2000, 80, 35), (0, 80, 35), W=1800, H=800, ortho=100, screens=False).save(out + "/widok_bok.png")
    render(ms, (112.5, 2000, 35), (112.5, 160, 35), W=1800, H=700, ortho=125, screens=False).save(out + "/widok_tyl.png")
    render(load(1.0), (-260, -420, 330), (112, 80, 30), fov=36, screens=False).save(out + "/rozlozona.png")
    print("ok")
