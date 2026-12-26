import sys; sys.argv=["x","/tmp/o3/out"]; sys.path.insert(0,"/tmp/o3")
import obudowa_0_3 as m, cadquery as cq
box=m.box; Y0,Y1=35,65   # wycinek 30 mm z bloczkiem y 50 wzdluz glebokosci
side=m.side.intersect(box(-1,20,Y0,Y1,50,71))          # gorne 19.5 mm boku
lid=m.parts["pokrywa"].intersect(box(-1,45,Y0,Y1,50,71))  # 40 mm pokrywy od lewej
print("kolizja", side.intersect(lid).val().Volume() if side.intersect(lid).solids().vals() else 0)
D="/mnt/project-files/obudowa_0.3/stl/"
# druk: bok licem zewn. do stolu, pokrywa wierzchem do stolu
for n,p,rot in (("probka_gora_bok",side,((0,1,0),-90)),("probka_gora_pokrywa",lid,((1,0,0),180))):
    q=p.rotate((0,0,0),rot[0],rot[1]); bb=q.val().BoundingBox(); q=q.translate((-bb.xmin,-bb.ymin,-bb.zmin))
    cq.exporters.export(q,D+n+".stl",tolerance=0.03,angularTolerance=0.1); bb=q.val().BoundingBox()
    print(n,"%.1f x %.1f x %.1f"%(bb.xlen,bb.ylen,bb.zlen))
