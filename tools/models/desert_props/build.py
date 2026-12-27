"""Static map decorations for the OpenD2K model pack."""
from pathlib import Path
import argparse

import numpy as np
from PIL import Image

from geometry import Mesh, far, rgb, rot, save_glb, unit
from bake import render

BONE, IVORY, ROOT, OXIDE = 'd8b381', 'f1daa2', '966442', '9c492b'
RUST, IRON, CHAR, DUST = 'b76736', '706359', '392e2b', 'bc8755'
STONE, BRASS, RIM, SAND = 'a5896e', 'bd955c', 'c5ad8b', 'd4a36a'
SET = {}


def prop(w, h):
    def register(func):
        SET[func.__name__] = ((w, h), func)
        return func
    return register


def spill(m, p, area, count=20, scale=.1, palette=(DUST, STONE, IRON, RUST), height=.48):
    """Fractured scree around an impact. Bias the larger fragments to the middle."""
    for _ in range(count):
        a, t = m.u(0, 6.28), m.u(.18, 1)
        x, y = p + np.array([np.cos(a), np.sin(a)])*area*t
        s = scale*m.u(.26, 1.3)*(1.2-.5*t)
        m.lump((x, y, .002), [s, s*m.u(.36, 1), s*height], m.rng.choice(palette), 9, (m.u(0, 180),))


def shard(m, p, size, angles, c=RUST):
    x, y, z = np.array(size)*.5
    poly = np.array([(-x, -y), (.6*x, -y*.82), (x, y*.7), (-x*.6, y)])
    pts = np.vstack([np.column_stack((poly, [d, d*.72, 1.5*d, d])) for d in (-z, z)])
    m.hull(pts @ rot(*angles).T+p, c)


def drift(m, x, y, length, width, yaw, color=DUST, height=.056):
    for i in range(3):
        v = rot(yaw) @ [m.u(-.2, .2)*length, width*m.u(-.45, .45), 0]
        m.lump(v+[x, y, -.014], (length*m.u(.36, .55), width*m.u(.45, .72), height*m.u(.8, 1.5)),
               rgb(color)*m.u(.92, 1.06), 24, (yaw+m.u(-8, 8),))


def arch(m, at, a, b, radial, up, r, color, start, end, sides=9):
    t = np.linspace(start, end, max(5, int((end-start)*6)))
    p = at+np.outer(np.cos(t)*a, radial)+np.outer(np.sin(t)*b, up)
    p += m.u(-.009, .009, p.shape)
    m.pipe(p, r*(.92+.19*np.sin(t)+m.u(-.11, .11, len(t))), color, sides, .8)
    return p


@prop(2, 2)
def carcass_ribbed(m):
    # The jaw remains empty. Fractured inner rows and the larger shell are separate structures.
    f = unit(np.array([.59, .81, 0.]))
    right, up = np.array([f[1], -f[0], 0]), np.array([0., 0., 1.])
    lead = np.array([.43, .393, .097])
    vertical = unit(up-f*.34)
    for k in range(4):
        center = lead-f*k*.08
        arch(m, center, .494-.016*k, .49-.018*k, right, vertical, .054 if k<2 else .036,
             (IVORY, ROOT, BONE, '825435')[k], -.30, 3.40)
        for t in np.linspace(-.11, 3.21, (20, 17, 15, 13)[k]):
            t += m.u(-.06, .06)
            ray = right*np.cos(t)+vertical*np.sin(t)
            p = center+ray*(.478-.018*k)
            z = m.u(.081, .181)*(1 if k==0 else .8)
            m.pipe([p, p-ray*z*.58-f*.012, p-ray*z-f*.074],
                   [.032, .019, .003], m.rng.choice([IVORY, BONE, 'e0c596']), 6)
    # Exposed half-rings trail away in a curve. Splinters alternate along the broken flank.
    spine = []
    for i in range(9):
        t = i/8
        center = lead-f*(.33+t*1.10)-right*(t*t*.22)
        center[2] = .068-t*.16
        side = rot(-19*t) @ right
        a, b = (.46-.20*t), (.50-.21*t)
        point = center+up*b
        spine.append(point)
        m.lump(point, (.069, .083, .064), BONE, 18)
        for j in (0, 1):
            stop = m.u(.13, 1.12) if (i+j*3)%4==2 else -.23
            arc = (stop, np.pi*.52) if j==0 else (np.pi*.49, np.pi-stop)
            arch(m, center, a, b, side, up, .046-.019*t, m.rng.choice([IVORY, BONE, 'c99a61']), *arc)
        if i%2==0:
            m.pipe([point, point-f*.084+up*.068, point-f*.113+up*.071], [.041, .024, .006], ROOT)
    m.pipe(spine, .046, ROOT)
    drift(m, .53, -.13, .86, .19, 53)
    drift(m, -.49, -.48, .85, .27, 38)
    spill(m, (.015, -.06), (.93, .85), 34, .095, (BONE, ROOT, DUST, RIM))
    for p in [(-.51, -.04, .023), (.17, .81, .02), (-.34, -.81, .011)]:
        m.pipe(np.array(p)+np.array([[-.10, -.08, 0], [.05, .02, .044], [.18, .05, 0]]),
               [.016, .036, .01], BONE)


@prop(2, 2)
def bones_bleached(m):
    for i in range(10):
        x = -.69+i*.137
        y = np.sin(i*.62)*.14+x*.52
        m.lump((x, y, .025), [.09, .106, .048], IVORY, 17)
        if i>6:
            continue
        for sign in (-1, 1):
            if (i+sign)%5==0:
                continue
            t = np.linspace(0, m.u(.7, 1.4), 7)
            arc = np.stack((x-.11*t+.24*t*t, y+sign*np.sin(t)*(.52-.018*i), .028+.025*np.sin(3*t)), 1)
            m.pipe(arc, np.linspace(.044, .009, len(arc)), m.rng.choice([IVORY, BONE]))
    m.lump((.64, .4, .005), (.22, .17, .077), BONE, 18)
    for s in (-1, 1):
        m.pipe([(.67, .4+s*.061, .041), (.83, .4+s*.15, .034), (.89, .41+s*.089, .014)],
               [.064, .035, .006], IVORY)
    spill(m, (0, 0), (.88, .85), 23, .102, (BONE, IVORY, ROOT), .33)


@prop(1, 2)
def spine_on_rock(m):
    for i in range(12):
        t = i/11
        x, y, z = .086*np.sin(4*t), .77-1.54*t, .052+.24*np.sin(3*t)
        m.lump((x, y, z), (.134, .096, .11), BONE, 22)
        m.pipe([(x, y, z), (x, y-.08, z+.15), (x-.028, y-.155, z+.211)], [.076, .044, .007], IVORY)
        for s in (-1, 1):
            m.pipe([(x, y, z), (x+.17*s, y-.06, z-.036), (x+.31*s, y-.12, .02)],
                   [.062, .047, .012], m.rng.choice([BONE, ROOT]))
    spill(m, (0, 0), (.44, .9), 32, .118)


@prop(4, 2)
def ruin_outpost(m):
    def broken(name, v):
        if name=='dish':
            pivot = (v.max((0, 1))+v.min((0, 1)))*.5
            v[:] = (v-pivot) @ rot(-32, -38, 21).T*1.63+pivot+[.342, -.34, .41]
    m.salvage('ATREIDES_OUTPOST', (-.245, -.198, .071), 1.78, (-7, 12, 4), 'c7945b',
              lambda n, x, y, z: (x+.5*y<.6) & ((z<.24+x*.19) | (n=='dish')), broken)
    m.pipe([(.21, -.23, .052), (.26, -.21, .29), (.395, -.29, .41)], [.075, .047, .032], IRON)
    m.pipe([(.26, -.21, .29), (.18, -.35, .373), (.13, -.54, .02)], .014, CHAR)
    for i in range(3):
        x = .46+i*.104
        m.pipe([(x,-.31,0), (x-.06,-.34,.32-i*.034), (x+.02,-.26,.36-i*.025)], .017, OXIDE)
    for i in range(2):
        m.pipe([(-.52, -.29, .21), (-.86, .17, .057), (-1.12, .206+i*.103, .034),
                (-1.32, .129+i*.16, .007)], .013, CHAR)
    for p in ((-.69, .44), (.76, -.186), (-1.26, -.28), (1.22, .29)):
        spill(m, p, (.61, .46), 21, .169 if abs(p[0])<1 else .102)
    drift(m, -.39, .475, 1.29, .31, 8)
    shard(m, (-1.06, -.32, .018), (.76, .27, .062), (-14, 7, -9), STONE)
    shard(m, (.84, -.32, .073), (.42, .51, .11), (27, -16, -24), IRON)


@prop(2, 1)
def dome_pods(m):
    for j in (-1, 1):
        m.salvage('ATREIDES_SILO', (j*.44, j*.04, -.005), .92, (j*17, j*22, 7), 'bb905d',
                  lambda n,x,y,z: (x*j < .37) & (z > -.22))
        drift(m, j*.54, .23, .81, .21, -19)
        spill(m, (j*.46, 0), (.48, .42), 16, .09)
    m.pipe([(-.77, .23, 0), (-.51, .31, .12), (.06, .32, .064), (.28, .23, .02)], .031, OXIDE)


@prop(2, 1)
def buried_ruin_sand(m):
    m.salvage('ATREIDES_WIND_TRAP', (-.349, -.018, .067), (1.245, 1.04, 1.58), (9, 20, -7), 'cba170',
              lambda n,x,y,z: (x<.418-.35*y) & (y<.39) & (n!='anemometer'))
    drift(m, -.14, .16, 1.03, .17, 11)
    drift(m, .225, -.04, .93, .19, -22)
    spill(m, (.1, 0), (.79, .41), 25, .088)
    shard(m, (.53, -.13, .024), (.34, .19, .035), (-18, 19, 7), BRASS)


@prop(3, 2)
def overgrown_ruin(m):
    m.salvage('ATREIDES_BARRACKS_damaged', (.22, -.076, .105), 1.96, (-11, 10, -5), 'a09574',
              lambda n,x,y,z: (n!='glow') & (z<.398-x*.18) & (x+.27*y<.8))
    m.salvage('ATREIDES_SILO', (-.91, -.33, -.05), .96, (17, 27, -11), 'afa17b')
    for p in [(-.77, -.16), (.56, .28), (.8, -.51), (-.26, .17)]:
        spill(m, p, (.65, .49), 19, .17)
        for _ in range(9):
            pt = np.array([*p, .015])+m.u(-.27, .27, 3)*[1, 1, 0]
            m.lump(pt, (.091, .102, m.u(.06, .192)), m.rng.choice(['686037','746930','847e43','514d31']), 16)


@prop(2, 3)
def ruin_wall_road(m):
    for s in (-1, 1):
        for j in (-1, 1):
            h = .002
            m.salvage('WALL', (s*.52, j*1.025, h), .89, (j*7, j*14, -8), 'b49b84',
                      lambda n,x,y,z: (n=='main') & (z < .122+x*j*.47))
            spill(m, (s*.52, j*1.01), (.48, .4), 19, .163 if s==1 else .091)
        m.box((s*.78, 0, -.021), (.162, 1.37, .061), IRON, (0, 0, .6))
    for y in np.linspace(-.38, .38, 4):
        shard(m, (m.u(-.17,.17), y, .004), (m.u(.8,1.2), .125, .021), (m.u(-4, 4),), STONE)


@prop(3, 3)
def bunker_door(m):
    for s in (-1, 1):
        m.salvage('ATREIDES_CONSTRUCTION_YARD', (s*.949, .391, -.037),
                  (1.06, 1.79, 2.45), (s*5, -s*10, 4), '967253',
                  lambda n,x,y,z: (n=='main') & (z<.4))
        m.box((s*.683, .275, .22), (.31, 1.77, .52), IRON, (0, s*7, -3), .25)
        for j in range(4):
            m.box((s*.68, -.42+j*.41, .47-j*.022), (.38, .31, .133), STONE, (0, s*16, -4))
        for j in range(3):
            m.pipe([(s*(.798+j*.086), .71, .06), (s*(.798+j*.086), .8, .36),
                    (s*(.798+j*.086), .49, .51)], .036, OXIDE)
        for j in range(4):
            m.box((s*.681, -.38+j*.419, .545-j*.02), (.225, .206, .036), IRON, (0, s*16, -4))
        m.box((s*.535, .22, .187), (.038, 1.48, .092), CHAR, (0, 0, -4))
        spill(m, (s*.971, .32), (.49, 1.16), 32, .18)
        drift(m, s*.883, 1.179, .98, .36, 5)
    for i in range(10):
        m.box((0, -.55+i*.177, .004), (.918, .157, .035), '584d43')
    for x in (-.442, .442):
        m.box((x, .246, .028), (.049, 1.783, .036), BRASS)


def shell(m, p, yaw, radius, length, tint=IRON, tilt=0):
    """Peeling pressure hull with exposed frames and a broken edge."""
    basis = rot(yaw, 0, tilt)
    right, along, vertical = basis.T
    for i, t in enumerate(np.linspace(-.5, .5, 6)):
        a = np.array(p)+along*length*t
        arch(m, a, radius, radius*.85, right, vertical, .026, BRASS if i in (0, 5) else CHAR,
             m.u(-.26, .05), np.pi-m.u(-.26, .06), 6)
    for i in range(10):
        theta = (i+.5)*np.pi/10
        ray = right*np.cos(theta)+vertical*.85*np.sin(theta)
        if i in (1, 3, 4):
            continue
        a = np.array(p)+ray*radius-along*length*m.u(0, .51)
        b = np.array(p)+ray*radius+along*length*.51
        d = (-right*np.sin(theta)+vertical*.85*np.cos(theta))*radius*.153
        m.hull([a-d, a+d, b+d, b-d, a-.012*ray, b-.012*ray], rgb(tint)*m.u(.75, 1.24))


@prop(1, 1)
def debris_metal_small(m):
    shard(m, (-.071, .037, .043), (.66, .35, .038), (-31, 8, 11), '82604c')
    shard(m, (.158, .173, .022), (.36, .12, .028), (15, 13, -9), RUST)
    for i in range(3):
        m.pipe([(-.23, .21-.07*i, .056), (.12, .016-.079*i, .094), (.26, -.225, .026)],
               [.014, .014, .009], (CHAR, BRASS, OXIDE)[i])
    spill(m, (0, 0), (.451, .454), 23, .088)


@prop(1, 1)
def tank_traps(m):
    for x in (-.225, .225):
        for y in (-.224, .224):
            angle = m.u(-16, 16)
            m.box((x,y,.013), (.329,.315,.067), '77614f', (angle,))
            m.hull([rot(angle) @ [i*s, j*s, h]+[x,y,0] for i in (-1,1) for j in (-1,1)
                    for h,s in ((.013,.143),(.241,.058))], '93877b')
            m.box((x,y,.239), (.118,.118,.023), '514039', (angle,))
            m.pipe([(x,y,.245),(x,y,.263)], .021, BRASS, 6)
    spill(m, (0,0), (.46,.46), 18, .066)


@prop(2, 1)
def buried_hull_rock(m):
    shell(m, (-.466, -.003, .002), 82, .318, .831, '967052', -14)
    for i in range(4):
        shard(m, (.28+i*.105, -.14+i*.07, .014), (.48, .212, .058), (18, 19-i*4, -15), (IRON,RUST,STONE,IRON)[i])
    spill(m, (0,0), (.93,.39), 41, .129)
    drift(m, -.47, .24, .93, .18, 6, '9f795a')


@prop(3, 1)
def wreck_crash_trail(m):
    for i in (-1, 1):
        for d in range(4):
            x = -.91+d*.645
            shard(m, (x, i*.226-.052*x, .013), (.91, m.u(.049,.118), .016), (-4,0,9), '8c5940')
            drift(m, x, i*.315-.051*x, .81, .08, -6, DUST, .036)
    for i in range(12):
        t = i/12
        shard(m, (-1.21+2.35*t,m.u(-.18,.18), .019),
              (.352-.18*t, .18-.10*t,.064), (m.u(-45, 28), m.u(-9, 28), 0), m.rng.choice([IRON,RUST,CHAR,BRASS]))
    shell(m, (-1.041,.04,.016), 57, .197, .465, RUST)
    spill(m, (-.36,0), (1.09,.39), 34, .077)


@prop(2, 2)
def wreck_hull_split(m):
    shell(m, (-.112, .48, .027), -66, .392, .73, 'a39382', -12)
    shell(m, (.424, -.412, .016), -11, .38, .715, RUST, 12)
    for i in range(3):
        m.pipe([(.311+i*.147,-.151,.155),(.13+i*.171,.03,.044),
                (-.24+i*.22,.31,.13)], .024, (OXIDE, CHAR, BRASS)[i])
    spill(m, (0,0), (.879,.879), 49, .113)
    drift(m,.24,.68,1.02,.17,-26)


@prop(2, 2)
def wreck_hull_burnt(m):
    shell(m, (.238,-.172,-.012), -36, .525, 1.147, '564339', 9)
    for i in range(7):
        shard(m, (m.u(-.27,.46),m.u(-.51,.49),m.u(.01,.13)),
              (.648,.24,.112), (m.u(0,180),m.u(-22,25),m.u(-22,25)), m.rng.choice([CHAR,IRON,OXIDE]))
    spill(m, (0,-.045), (.933,.871), 53, .151, (CHAR,IRON,OXIDE,CHAR))


@prop(2, 2)
def wreck_hull_debris(m):
    m.salvage('HARVESTER', (.421, .381, .004), 1.147, (-68, 23, -12), '7b4b37',
              lambda n,x,y,z: (y>.01) | (z<-.041))
    for k in range(3):
        m.pipe([(.47,.37,.14),(.01,.53+k*.057,.126),(-.31,.27+k*.081,.024),
                (-.74,.22+k*.046,.02)], .023, (CHAR,OXIDE,BRASS)[k])
    spill(m, (.13,.124), (.75,.82), 36,.135)


@prop(2, 2)
def wreck_aircraft_pale(m):
    def tear(n,v):
        tip = (v.mean(1)[:, 0]<-.327)
        v[tip] = (v[tip]+[.327,0,0]) @ rot(46,8,-9).T+[-.416,.344,.025]
    m.salvage('ORNITHOPTER', (.11,.072,.062), 1.69, (27, -6, -6), 'efe2bb',
              lambda n,x,y,z: (x>.16*y-.774) & (y<.405-x*.21) & (np.abs(x+.344)>.033), tear, .78)
    for i in range(3):
        m.pipe([(-.09,-.093+i*.064,.09),(-.288,-.119+i*.05,.095),(-.584,-.004+i*.068,.02)], .013, IRON)
    drift(m, .496, -.071, .79, .178, 52)
    spill(m, (-.066,.12), (.878,.77), 25,.117)
    shard(m, (.014,.629,.053), (.435,.177,.04), (17,-22,14), RIM)


@prop(2, 2)
def wreck_winged_burning(m):
    m.salvage('ORNITHOPTER', (.103,-.113,.095), 1.77, (-31,12,17), '764432',
              lambda n,x,y,z: (x>-.569+.71*y) & (y>-.55), soak=.75)
    for s in (-1,1):
        shard(m, (s*.481,-s*.276,.049), (.654,.162,.049), (-34,s*10,-17), BRASS)
    for _ in range(14):
        pt = np.array([.161,.336, .083])+m.u(-.19,.19,3)*[1,.9,.4]
        m.lump(pt,(.117,.089,.129),CHAR,11)
        m.lump(pt+[0,0,.086],(.055,.058,.086),m.rng.choice(['c94112','ff9c26','e96b14']),12)
    spill(m, (.152,.016), (.746,.813), 29,.117,(OXIDE,IRON,CHAR))


@prop(2, 2)
def wreck_ship_large(m):
    def shear(n,v):
        end = v.mean(1)[:,1]>.33
        v[end] = (v[end]-[0,.33,0]) @ rot(-23,-22,8).T+[.063,.369,-.019]
    m.salvage('CARRYALL', (.137,.11,.053), 1.615, (-31, -8, 15), 'b77548',
              lambda n,x,y,z: (x<.58+.33*y) & (y<.742), shear)
    drift(m,-.341,-.384,1.38,.26,46)
    spill(m, (0,0), (.94,.852), 48,.121)


@prop(3, 2)
def wreck_vehicle_dark(m):
    def throw(n, v):
        if n in ('turret','barrel'):
            v[:] = v @ rot(-31, -29, 11).T+[.342,.368,-.13]
    m.salvage('HARKONNEN_COMBAT_TANK', (.162,-.251,.113), 1.78, (78, 12, 6), '6d4939',
              lambda n,x,y,z: (x<.44) & (y<.716+.36*x), throw, .68)
    for i in range(5):
        x=-1.118+i*.135
        m.box((x,.21+.075*np.sin(i), .036), (.104,.236,.062), CHAR, (-22+i*5, -17,8))
    drift(m,.61,-.449,1.063,.23,-18)
    spill(m, (0,0), (1.36,.896), 53,.131,(CHAR,OXIDE,IRON,DUST))


@prop(3, 2)
def wreck_wheels_large(m):
    # Both loose tyres come from this same Quad, with the hub faces turned up.
    # Centres are close to ground level so the sand hides the buried half.
    loose = {
        'wheel_L1': ((-1.109, .461, .012), (-52, 73, 23)),
        'wheel_R0': ((1.165, -.182, .021), (43, -37, -38)),
    }
    span = 1.551
    m.salvage('QUAD', (-.044, -.198, .021), span, (73, -18, 8), 'bb8655',
              lambda n, x, y, z: (n not in loose) & (x > -.553+.29*y))

    def dislodge(name, v):
        center, angles = loose[name]
        axle = (v.max((0, 1))+v.min((0, 1)))*.5
        v[:] = (v-axle) @ rot(*angles).T+center

    m.salvage('QUAD', (0, 0, 0), span, (), 'bb8655',
              lambda n, x, y, z: n in loose, dislodge)
    # The exposed suspension hangs down in the empty front wheel well.
    m.pipe([(.21, .202, .157), (.313, .325, .095), (.398, .387, .079)],
           [.043, .048, .032], IRON, 8)
    m.pipe([(.376, .378, .075), (.428, .415, .069)], .061, OXIDE, 10)
    spill(m, (0, 0), (1.381, .911), 48, .162)
    drift(m, -.79, .648, 1.02, .183, -12)
    drift(m, 1.117, -.017, .52, .108, -26, height=.037)


@prop(5, 2)
def wreck_frigate_crashed(m):
    # The upper row is the exposed deck. A separate propulsion frame and the broken
    # prow spill onto the second row, with a driveable gap between them.
    def buckle(n, v):
        nose = v.mean(1)[:,1]<-1.08
        v[nose] = (v[nose]+[0,1.08,0]) @ rot(21,-12,9).T+[.08,-1.177,.062]
    m.salvage('CHOAM_FRIGATE', (-.377,-.34,-.012), (2.31,4.01,3.246), (83,-13,4), '996643',
              lambda n,x,y,z: (np.abs(y+1.05)>.053) & (x+.164*z<.502), buckle)
    for i in range(4):
        m.pipe([(-1.106,-.119+i*.08,.16),(-1.42,.022+i*.113,.046),(-1.71,.12+i*.117,.016)],
               .023, (OXIDE,CHAR,BRASS,IRON)[i])
    for p in [(-1.44,.415),(-.49,-.41),(1.51,.439)]:
        spill(m,p,(.939,.412),34,.137)
        drift(m,p[0]+.02,p[1]+.14,1.55,.195,-8)
    shell(m, (-1.59,.484,.038), 81, .326, 1.394, IRON,6)
    for i in range(4):
        shard(m, (1.38+i*.12,.239+i*.095,.093), (1.07-.138*i,.214,.063),
              (17-i*7, 15-i*2, 9), (CHAR,IRON,RIM,RUST)[i])


@prop(2, 2)
def wreck_in_rubble(m):
    for _ in range(24):
        pt = m.u(-.72,.72,3)*[1,1,.05]
        m.lump(pt, (.232,.213,m.u(.13,.41)), m.rng.choice([IRON,STONE,'775443']),14)
    m.salvage('CARRYALL', (0,.025,.161), 1.49,(23,48,-17), 'a65a37',
              lambda n,x,y,z: y<.38+.23*x)
    for _ in range(9):
        shard(m,m.u(-.417,.417,3)*[1,1,.17]+[0,0,.171],
              (.73,.146,.067),(m.u(-81,75),m.u(12,66),20),m.rng.choice([IRON,OXIDE,BRASS]))
    spill(m, (0,0), (.898,.924), 39,.168)


def crystals(m, h, count, spread):
    colors = ['9cbdc3','91b8cc','ccd8d4','6e98aa','bbc9cb']
    for i in range(count):
        x,y = m.u(-1,1,2)*spread
        z = h*m.u(.32,1.) if i else h
        if not i:
            x,y = 0,0
        radius = m.u(.108,.211)
        a = np.pi*np.arange(6)/3
        v = np.stack([np.cos(a)*radius,np.sin(a)*radius,a*0],1)
        base = np.array([x,y,-.021])
        cap = v*m.u(.43,.93)+[m.u(-.088,.088),m.u(-.058,.058),z]
        cap[:,2] += v[:,0]*min(h,.42)
        m.hull(np.vstack([v,cap])+base, m.rng.choice(colors))
        m.hull(np.vstack([cap,cap*.91+[0,0,.104*z]])+base,'e2ede6')
    spill(m, (0,0), spread, 15,.13, colors)


@prop(1, 1)
def ice_chunks(m):
    crystals(m,.09,8,(.337,.342))


@prop(1, 2)
def ice_pillar(m):
    crystals(m,1.031,11,(.301,.74))


@prop(1, 2)
def dead_tree(m):
    trunk = np.array([[.046,.34,0],[-.074,.211,.33],[.026,.092,.592],[-.067,.125,.811],
                      [-.021,-.08,1.114],[-.096,-.214,1.37]])
    m.pipe(trunk,[.164,.137,.098,.064,.043,.012],'735039',10)
    for i in range(9):
        angle = i*2.39
        d = np.array([np.cos(angle)*.404,np.sin(angle)*.693,0])
        m.pipe([trunk[0]+[0,0,.16],d*.44+[0,.24,.07],d+[0,.11,.001]], [.09,.059,.009],ROOT)
        k = i%4+1
        b = trunk[k]+d*.45+[0,0,.104]
        tip = b+d*.37+[0,0,m.u(.034,.371)]
        m.pipe([trunk[k], b, tip, tip+d*.16+[0,0,.15]], [.055,.043,.026,.004], '816046')
        m.pipe([b,b+d*.07+[0,0,.078],b-d*.16+[0,0,.217]], [.023,.021,.005],ROOT)
    spill(m, (0,.173), (.39,.718), 24,.093)


def build(name, packs, out, review):
    dims, model = SET[name]
    m = Mesh(packs, name)
    model(m)
    v, c = m.finish()
    # Keep the mouths of open lanes free of tall surfaces. Even at full size the
    # carcass leaves its south-west quadrant open. Three wall placements share a model.
    if name == 'carcass_ribbed':
        v[:, :, :2] = v[:, :, :2]*.94+[.106, -.087]
    if name == 'ruin_wall_road':
        v[:, :, 2] *= .40
    if name in ('wreck_wheels_large', 'wreck_hull_burnt'):
        lanes = [[1., .5], [-1., -.5]] if name == 'wreck_wheels_large' else [[-.5, .5]]
        for lane in lanes:
            distance = np.linalg.norm(v[:, :, :2]-lane, axis=2)
            v[:, :, 2] *= .26+.74*np.clip((distance-.45)/.15, 0, 1)
    if name == 'wreck_frigate_crashed':
        # The two unpainted corners of this irregular footprint stay clear.
        for lane in [[0., .5], [2., -.5]]:
            distance = np.linalg.norm(v[:, :, :2]-lane, axis=2)
            v[:, :, 2] *= .18+.82*np.clip((distance-.47)/.17, 0, 1)
    # Trim protruding pieces to the map cell group. A little apron remains for the sprite shadow.
    bounds = np.array(dims)*.5
    scale = min(1., np.min(bounds/np.max(abs(v[:, :, :2]), axis=(0, 1))))
    v *= scale
    step = .032
    low, lc = far(v, c, step)
    while len(low)>.56*len(v) and step<.105:
        step *= 1.22
        low, lc = far(v, c, step)
    save_glb(out / (name+'.glb'), v, c)
    save_glb(out / (name+'_lod1.glb'), low, lc)
    size = tuple(i+1 for i in dims)
    sprite = render(v, c, size, 192).resize(tuple(i*64 for i in size), Image.Resampling.LANCZOS)
    sprite.save(out / (name+'.png'))
    print(name, len(v), len(low), round(scale, 3), round(v[:, :, 2].max(), 3), flush=True)
    if review:
        np.savez(review / (name+'.npz'), v=v, c=c, low=low, lc=lc, dims=dims)
        for label, mesh, colors, tilt, yaw in (('near',v,c,54,-15), ('far',low,lc,54,-15),
                                                 ('top',v,c,0,0)):
            p = mesh @ (rot(0, 0, tilt) @ rot(yaw)).T
            size = max(np.ptp(p[:, :, :2], axis=(0, 1)) / [1.32, 1.0])*1.24
            center = ((p.max((0,1))+p.min((0,1)))/2) @ (rot(0, 0, tilt) @ rot(yaw))
            im = render(mesh, colors, (1.32*size, size), 390/size, tilt, yaw, center)
            im.save(review / f'{name}-{label}.png')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--packs', type=Path, required=True, help='Root of the OpenD2K art packs')
    parser.add_argument('--out', type=Path, required=True, help='Staging directory for models/props')
    parser.add_argument('--review', type=Path, help='Separate local review directory')
    parser.add_argument('--only', nargs='+', choices=sorted(SET))
    args = parser.parse_args()
    args.out.mkdir(exist_ok=True, parents=True)
    if args.review:
        args.review.mkdir(exist_ok=True, parents=True)
    for name in args.only or SET:
        build(name, args.packs, args.out, args.review)


if __name__ == '__main__':
    main()
