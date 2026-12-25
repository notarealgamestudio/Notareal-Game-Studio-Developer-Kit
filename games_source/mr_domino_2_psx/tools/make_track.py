#!/usr/bin/env python3
"""Stage course centre-lines (our own design data, traced over the original floor maps).
Writes src/tracks.h: TRACK_X/Z/A sampled every TRACK_STEP units round a rounded rectangle.
Stage 2 climbs: its Y profile (feet height along the course) is sampled from the stage's real floor
tiles and written as T2_Y, so the runner and the dominoes stay on the giant snack boxes' ramp.  Stage 3 climbs to the raised room floor.
Stages 4-6 (park, amusement park, town rooftop) were added on 25 Dec 2026 with their own loops, marked in the file."""
import math,os
STEP=32
def rounded_rect(x0,z0,x1,z1,r,start_x):
    # clockwise in screen terms: along bottom (+x), up the right side (-z), back along the top (-x), down the left (+z)
    pts=[]
    def line(ax,az,bx,bz):
        n=max(1,int(math.hypot(bx-ax,bz-az)));return [(ax+(bx-ax)*t/n,az+(bz-az)*t/n) for t in range(n)]
    def arc(cx,cz,a0,a1):
        n=max(1,int(abs(a1-a0)*r));return [(cx+r*math.cos(a0+(a1-a0)*t/n),cz+r*math.sin(a0+(a1-a0)*t/n)) for t in range(n)]
    pts+=line(start_x,z1,x1-r,z1);pts+=arc(x1-r,z1-r,math.pi/2,0)
    pts+=line(x1,z1-r,x1,z0+r);pts+=arc(x1-r,z0+r,0,-math.pi/2)
    pts+=line(x1-r,z0,x0+r,z0);pts+=arc(x0+r,z0+r,-math.pi/2,-math.pi)
    pts+=line(x0,z0+r,x0,z1-r);pts+=arc(x0+r,z1-r,-math.pi,-3*math.pi/2)
    pts+=line(x0+r,z1,start_x,z1)
    return pts
def resample(pts):
    out=[pts[0]];acc=0
    for (ax,az),(bx,bz) in zip(pts,pts[1:]+pts[:1]):
        d=math.hypot(bx-ax,bz-az);acc+=d
        while acc>=STEP:
            t=1-(acc-STEP)/d if d else 0;out.append((ax+(bx-ax)*t,az+(bz-az)*t));acc-=STEP
    return out
def emit(name,pts,Y=None):
    n=len(pts);X=[round(p[0]) for p in pts];Z=[round(p[1]) for p in pts]
    A=[round(math.atan2(Z[(i+1)%n]-Z[i-1],X[(i+1)%n]-X[i-1])*4096/(2*math.pi))&4095 for i in range(n)]
    X.append(X[0]);Z.append(Z[0]);A.append(A[0])
    out=('#define %s_NS %d\n#define %s_LEN %d\n'%(name,n,name,n*STEP)+
      'static const short %s_X[%d]={%s};\nstatic const short %s_Z[%d]={%s};\nstatic const short %s_A[%d]={%s};\n'%(
       name,n+1,','.join(map(str,X)),name,n+1,','.join(map(str,Z)),name,n+1,','.join(map(str,A))))
    if Y is not None:
        YY=list(Y)+[Y[0]]
        out+='static const short %s_Y[%d]={%s};\n'%(name,n+1,','.join(map(str,YY)))
    return out
def rotate_to(pts,tx,tz):
    k=min(range(len(pts)), key=lambda i:(pts[i][0]-tx)**2+(pts[i][1]-tz)**2)
    return pts[k:]+pts[:k]
# stage 2 height profile along the course (s, feet height): flat floor on the left aisle, then three ramps up
# the shelves, the top shelf, and the drop back to the aisle at the top-left corner
S2_Y=[(0,0),(2600,0),(3300,300),(6400,300),(7150,600),(8950,600),(9750,900),(15250,900),(16400,1200),
      (20200,1200),(20550,1050),(20800,1050),(21250,750),(21650,0),(22112,0)]
def height_at(knots,s):
    for (s0,y0),(s1,y1) in zip(knots,knots[1:]):
        if s<=s1:
            if s1==s0: return y0
            return round(y0+(y1-y0)*(s-s0)/(s1-s0))
    return knots[-1][1]
here=os.path.dirname(os.path.abspath(__file__))
s1=resample(rounded_rect(-1450,-2825,2100,2100,700,0))
s2=rotate_to(resample(rounded_rect(-2380,-3260,2480,3380,520,0)),-2330,-2600)
y2=[height_at(S2_Y,i*STEP) for i in range(len(s2))]
# stage 3 (grandpa's house): the outer ring round the house; the right side climbs the room's stairs to the raised
# floor (200 units) and comes down at the top stairs, back to the corridor floor
s3=rotate_to(resample(rounded_rect(-2450,-4300,1800,4250,700,0)),-2450,-3000)
S3_Y=[(0,0),(11550,0),(12060,200),(17060,200),(17470,0),(len(s3)*STEP,0)]
y3=[height_at(S3_Y,i*STEP) for i in range(len(s3))]
# ---- stages 4-6 (25 Dec 2026) ----
# stage 4 (Tripping in the Park): our own rounded-rectangle loop over the park's flat ground tiles.  The feet
# height profile T4_Y was sampled from the stage's real floor tiles (STAGE04/C04.TMD) along the loop; the small
# sunken strips of the tiles (negative values) are clamped to 0.
s4=resample(rounded_rect(-2800,600,2800,3600,700,0))
H4=[
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,
    15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,0,0,0,0,0,0,0,0,0,0,0,0,0,15,15,15,15,15,15,15,15,15,15,
    15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,
    15,15,15,15,15,15,15,15,0,0,0,0,0,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,
    15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,0,0,0,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,
    15,15,15,15,15,15,15,15,15,15,15,15,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,15,15,15,15,15,15,15,15,15,15,15,15,
    15,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,
    15,15,15,15,15,15,15,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
]
# stage 5 (Fun Park Massive): the loop follows the real walkways of the amusement park (centre line traced over
# STAGE05/C05.TMD, the middle walkway level: every 32-unit sample of the loop lies on real floor, 0-16 units of
# height change a sample).  WP5 are the loop's world (x,z) waypoints in order; H5 is the floor height at each sample.
WP5=[
    (-1980,1450),
    (-2084,1318),
    (-2213,1182),
    (-2235,1142),
    (-2248,1074),
    (-2249,276),
    (-2236,207),
    (-2189,105),
    (-2132,34),
    (-1887,-218),
    (-1865,-258),
    (-1852,-326),
    (-1847,-1798),
    (-1835,-1842),
    (-1798,-1899),
    (-1399,-2298),
    (-1342,-2335),
    (-1274,-2348),
    (-626,-2349),
    (-558,-2335),
    (-501,-2298),
    (18,-1787),
    (58,-1765),
    (126,-1752),
    (798,-1747),
    (842,-1735),
    (899,-1698),
    (1599,-1000),
    (1635,-942),
    (1648,-874),
    (1649,1374),
    (1635,1442),
    (1598,1499),
    (1482,1613),
    (1444,1632),
    (1406,1630),
    (1376,1607),
    (1359,1570),
    (1350,1475),
    (1349,-1074),
    (1335,-1142),
    (1298,-1199),
    (1100,-1399),
    (1043,-1436),
    (985,-1459),
    (962,-1487),
    (926,-1563),
    (881,-1613),
    (842,-1635),
    (774,-1648),
    (102,-1653),
    (58,-1665),
    (1,-1702),
    (-518,-2213),
    (-558,-2235),
    (-626,-2248),
    (-1274,-2249),
    (-1342,-2235),
    (-1399,-2198),
    (-1699,-1900),
    (-1735,-1842),
    (-1748,-1774),
    (-1753,-302),
    (-1765,-258),
    (-1802,-201),
    (-2113,118),
    (-2135,158),
    (-2148,226),
    (-2149,1074),
    (-2135,1143),
    (-2096,1201),
    (-1827,1477),
    (-1807,1512),
    (-1806,1527),
    (-1811,1539),
    (-1822,1546),
    (-1856,1547),
    (-1913,1517)
]
s5=resample(WP5)
H5=[
    450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,
    450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,
    450,452,460,468,476,484,492,501,517,533,549,565,581,597,613,629,645,661,677,693,704,712,720,728,736,744,750,750,750,750,750,750,750,750,750,750,750,750,750,750,
    750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,
    750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,
    750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,
    750,750,750,750,750,742,734,726,718,710,702,694,686,678,670,662,654,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,
    650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,
    650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,
    650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,650,657,665,673,681,689,
    697,705,713,721,729,737,745,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,
    750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,
    750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,
    750,750,750,750,750,750,750,750,750,750,750,750,750,750,750,742,734,726,718,710,702,687,671,655,639,623,607,591,575,559,543,527,511,498,490,482,474,466,458,450,
    450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,
    450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,450,
    450,450,450,450,450,450,450,450,450,450,450
]
# stage 6 (No One Can Stop Mr. Domino): the rooftop ring of the town (STAGE06/C06.TMD, the flat roof level at 1185
# over the streets; the loop keeps to the outer roof band, 0 -> 2500 in x and z).
s6=resample(rounded_rect(-2100,-2100,2100,2100,350,0))
H6=[1185]*len(s6)
open(os.path.join(here,'..','src','tracks.h'),'w').write('/* generated by tools/make_track.py */\n#define TRACK_STEP %d\n'%STEP+emit('T1',s1)+emit('T2',s2,y2)+emit('T3',s3,y3)+emit('T4',s4,H4)+emit('T5',s5,H5)+emit('T6',s6,H6))
print('stage1 loop',len(s1)*STEP,'units; stage2 loop',len(s2)*STEP,'units, start',[round(v) for v in s2[0]],
      '; stage3 loop',len(s3)*STEP,'units, start',[round(v) for v in s3[0]],
      '; stage4 loop',len(s4)*STEP,'units; stage5 loop',len(s5)*STEP,'units; stage6 loop',len(s6)*STEP,'units')
