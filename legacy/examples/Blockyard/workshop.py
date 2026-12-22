"""Rebuild the physical workshop, its obstacle course, and synthesized tool sounds."""

import json
import math
import random
import struct
import wave
from pathlib import Path

home = Path(__file__).parent
rng = random.Random(387)
colors = {
    "dark": "#233652",
    "dock": "#627988",
    "tile": "#7d929f",
    "light": "#dce9ed",
    "post": "#406582",
    "yellow": "#ffb81e",
    "orange": "#fb5726",
    "ocean": "#319bd1",
    "ground": "#6cba75",
    "grass": "#38ad79",
    "green": "#288761",
    "green2": "#71cf8c",
    "forest": "#2d7366",
    "wood": "#9d6050",
    "window": "#146299",
    "teal": "#14bbbe",
    "deep": "#1e4d77",
    "coral": "#ff6155",
    "snow": "#f1fff8",
    "mount": "#80bbbc",
    "violet": "#8160d9",
    "ink": "#1c2b43",
    "bulb": "#fffadd",
    "mist": "#b6ddd6",
}
game = {
    "format": 1,
    "title": "해온 블럭",
    "assets": {},
    "entities": {},
    "world": {
        "spawn": [-6.2, 0, 4.9],
        "look": [-12, -32],
        "gravity": 19,
        "radius": 0.54,
        "height": 2.74,
        "eye": 2.3,
        "sun": [-0.56, 0.79, 0.35],
        "sunlight": "#fff1d2",
        "ambient": "#d1e8ff",
        "fill": 0.65,
        "energy": 2.1,
        "zenith": "#3291e8",
        "horizon": "#c6ecff",
        "mist": "#a2d9f3",
        "clouds": 0.44,
        "fog": 0.0027,
        "far": 455,
        "exposure": 0.80,
        "shadows": True,
        "contrast": 1.05,
        "saturation": 1.13,
        "bloom": 0.113,
    },
    "hud": {"objective": "해온 블럭 제작소"},
    "materials": {k: {"color": v, "roughness": 0.61} for k, v in colors.items()},
    "blocks": {
        "parts": [], "wires": [], "extent": 264, "castle": True, "sunlight": 1,
        "waterCenter": [0, 0.87, 79], "waterSize": [78, 124], "testHill": [72, 9, 0],
    },
}
game["materials"]["bulb"].update(glow=1.6)
objects = game["entities"]
objects["foundation"] = {
    "kind": "box",
    "mat": "dock",
    "at": [0, -0.305, 0],
    "size": [532, 0.6, 532],
    "body": "static",
}


def batch(c, x, y, z, w, h, d, rx=0, ry=0, rz=0, kind="box", shadow=True):
    key = f"{kind}_{c}_{int(shadow)}"
    mesh = {"kind": kind, "size": [1, 1, 1]}
    if kind == "column":
        mesh.update(sides=10, tip=0.20)
    data = objects.setdefault(
        key,
        {"kind": "batch", "mat": c, "mesh": mesh, "shadow": shadow, "instances": []},
    )
    data["instances"].append([round(a, 4) for a in (x, y, z, rx, ry, rz, w, h, d)])


def stripe(x, z, w, d, m="yellow", rot=0):
    batch(m, x, 0.012, z, w, 0.012, d, ry=rot, shadow=False)


def part(key, kind, x, y, z, **kw):
    game["blocks"]["parts"].append(dict(id=key, kind=kind, at=[x, y, z], **kw))


def link(a, b):
    game["blocks"]["wires"].append({"a": a, "b": b})


# Service yard. The paint and tile seams are flush with the concrete.
for x in range(-48, 49, 4):
    for z in range(-48, 49, 4):
        batch(
            "tile" if abs(x) <= 16 and abs(z) <= 12 else "dock",
            x,
            -0.019,
            z,
            3.964,
            0.048,
            3.964,
            shadow=False,
        )
for x in [-17, 17]:
    stripe(x, 0, 0.16, 28, "light")
for z in [-14, 14]:
    stripe(0, z, 34, 0.16, "light")
for x in [-4, 4]:
    stripe(x, 0, 0.12, 12)
    stripe(x, -31, 0.2, 34, "yellow")
    stripe(x, 31, 0.2, 34, "yellow")
for z in range(-45, 47, 5):
    if abs(z) > 12:
        stripe(0, z, 0.16, 2.2, "light")
for s in [-1, 1]:
    for x in range(-44, 48, 7):
        if abs(x) < 16:
            continue
        stripe(x, s * 7, 6.92, 0.16, "light")
        stripe(x, 0, 3, 0.2, "yellow")
    for z in [-6, 6]:
        for i in range(13):
            stripe(-3.4 + i * 0.56, z, 0.27, 0.72, "yellow", 38)
    for x in [-3, 3]:
        stripe(x, s * 4.2, 1.8, 0.13, "light")
for i in range(2):
    for s in [-1, 1]:
        stripe(0.46 * s, -8.4 - i * 1.56, 0.44, 1.55, "light", -s * 48)
for s in [-1, 1]:
    for z in range(-14, 15, 2):
        stripe(s * 15, z, 0.34, 0.34, "post")
# A four-wheel workshop buggy, independently detachable bodywork and a working loom.
part("chassis", "wheels", 0, 0, 0, paint=0)
part("helm", "control", 0, 1.5, -1, paint=1)
part("pack", "battery", 1, 1.5, 1, charge=78)
part("drive", "engine", -1, 1.5, 1)
part("nose", "beam", 0, 1.5, -2.5, paint=1)
part("tail", "beam", 0, 1.5, 2.5, paint=0)

for a, b in [("helm", "pack"), ("pack", "drive"), ("drive", "chassis")]:
    link(a, b)
# Static charging bench, plus removable fuel can and loose engineering kit.
part("panel", "solar", 8, 0, -3)
part("cell", "battery", 7, 0, 0, charge=13)
part("genset", "generator", 10, 0, 0)
part("can", "fuel", 11.5, 0, 2.5)
part("spare", "fuel", 10, 0, 2.5)
link("cell", "panel")
link("cell", "genset")
part("kit", "wheels", 22, 0, 6)
part("spareSeat", "control", 17, 0, 7)
part("spareMotor", "engine", 17, 0, 4)
part("spareCell", "battery", 17, 0, 1)
# A raised track assembled from loose deck blocks. The blue chassis starts in this lane.
for j in range(7):
    part(f"track{j}", "deck", 22, 0, -4 - 2 * j, paint=4 if j % 2 else 1)
# A shared seat and cell drive a wired motor. The blades attach to the shaft mechanically.
part("airframe", "skids", -21, 0, 7, paint=1)
part("pilot", "control", -21, 1.15, 5, paint=3)
part("rotor", "motor", -21, 1.15, 7, paint=5)
part("liftCell", "battery", -21, 1.15, 9, charge=88)
part("blades", "propeller", -21, 4.4, 7, paint=1)
link("pilot", "liftCell")
link("liftCell", "rotor")
for sign in [-1, 1]:
    stripe(-21 + sign * 5, 7, 0.18, 10, "light")
    stripe(-21, 7 + sign * 5, 10, 0.18, "light")
    stripe(-21 + sign * 2.9, 7, 0.58, 6.4, "yellow")
stripe(-21, 7, 6, 0.56, "yellow")
# Two studs on two independent supports at the ends of the same deck.
part("launch", "boat", -11, 0.41, 22, yaw=-90, paint=3)
part("captain", "control", -10, 1.61, 22, yaw=-90, paint=4)
part("marineCell", "battery", -12, 1.61, 22, yaw=-90, charge=85)
link("captain", "marineCell")
link("marineCell", "launch")
for sign in [-1, 1]:
    batch("dock", 39.24 * sign, 0.41, 79, 0.48, 0.86, 124.8)
    batch("dock", 0, 0.41, 79 + 62.24 * sign, 78.12, 0.86, 0.48)
    for i in range(-38, 39, 2):
        batch("light" if i % 4 else "orange", i, 0.85, 79 + 62.24 * sign, 1.98, 0.08, 0.48)
part("foot", "deck", -10, 0, -3, paint=3)
part("postA", "post", -12.5, 0.6, -3.5)
part("postB", "post", -7.5, 0.6, -3.5)
part("span", "deck", -10, 2.85, -3, paint=1)
part("testMass", "weight", -9, 0, 2)
part("testMass2", "weight", -12, 0, 2)
part("beamRack", "plate", -7, 0, -8, paint=3)
part("greenA", "brick", -8, 0.42, -8, paint=2)
part("greenB", "brick", -6, 0.42, -8, paint=1)
part("arm", "beam", -6, 1.17, -7.5, paint=0)
for i in range(3):
    for k in range(3):
        part(f"stock{i}_{k}", "brick", 6 + i * 2.55, k * 0.75, 6, paint=(i + k * 2) % 7)
for j in range(8):
    for i in range(3):
        part(f"barrier{j}_{i}", "brick", j * 2 - 7, 0.75 * i, -25, paint=[3, 1, 0][i])
# Two identical 8-wheel rigs. The right motor is fitted but unplugged in the hill lane.
for name, x, paint in [("hill", 72, 1), ("flat", 114, 2)]:
    for sign, side in [(-1, "L"), (1, "R")]:
        part(name+side, "wheels", x+sign*3, 0, 67, paint=paint)
        part(name+"Drive"+side, "engine", x+sign*4, 1.5, 68, paint=0 if sign < 0 else 3)
        link(name+"Pack", name+side)
        if sign < 0 or name == "flat":
            link(name+side, name+"Drive"+side)
    part(name+"Bridge", "deck", x, 1.5, 66, paint=4)
    part(name+"Bed", "deck", x, 1.5, 68, paint=paint)
    part(name+"Seat", "control", x, 2.1, 66)
    part(name+"Pack", "battery", x, 2.1, 68, charge=85)
    link(name+"Seat", name+"Pack")
    for side in [-1, 1]:
        part(name+"Ballast"+("L" if side < 0 else "R"), "weight", x+side*9, 0, 69)
    for z in range(-155, 156, 5):
        if name == "hill" and abs(z) <= 50:
            continue
        stripe(x,z,.18,2.5)
        for side in [-1,1]:
            stripe(x+side*7.65,z,.12,5,"light")
            stripe(x+side*8.25,z,.46,4.96,"orange" if z%10 else "light")
    for z in (55, -55, 85, -85):
        for i in range(16):
            stripe(x+i-7.5,z,1,.78,"light" if i%2 else "ink")
            stripe(x+i-7.5,z+.78,1,.78,"ink" if i%2 else "light")
    for z in range(-135, 136, 15):
        for sign in (-1,1):
            if z==75:
                continue
            batch("post", x+sign*10, .72, z, .28, 1.44, .28)
            batch("yellow" if name=="hill" else "teal", x+sign*10, 1.36, z, .34, .36, .34)
# The cargo helicopter needs both motors to lift the 70-unit frame.
part("cargoBase", "skids", -72, 0, 0, paint=5)
part("cargoPilot", "control", -72, 1.15, -2, paint=2)
part("cargoCell", "battery", -72, 1.15, 2, charge=95)
link("cargoPilot","cargoCell")
for sign, side in [(-1,"L"),(1,"R")]:
    part("wing"+side,"deck",-72+3*sign,1.15,0,paint=1)
    part("rotor"+side,"motor",-72+5*sign,1.75,0)
    part("blade"+side,"propeller",-72+5*sign,5,0)
    link("cargoCell","rotor"+side)
    stripe(-72, sign*7, 23, .26, "light")
    stripe(-72+11.5*sign,0,.26,14,"light")
part("cargo","weight",-72,1.75,0)
# Both outboards contribute independently. The centre decks join the hulls.
for sign, side in [(-1,"L"),(1,"R")]:
    part("pontoon"+side,"boat",-27+3*sign,.37,23,yaw=180,paint=2)
    link("ferryCell","pontoon"+side)
part("ferryBow","deck",-27,1.57,24,paint=4)
part("ferryAft","deck",-27,1.57,22,paint=3)
part("ferrySeat","control",-27,2.17,24,yaw=180)
part("ferryCell","battery",-27,2.17,22,charge=90,yaw=180)
link("ferryCell","ferrySeat")
# The western field is an open construction pad with a full-scale braking straight.
for x in (-132,-96,-60):
    for z in range(-140,141,10):
        stripe(x,z,.16,3.5,"light")
        for sign in (-1,1):
            stripe(x+sign*11,z,.14,10,"yellow")
            stripe(x+sign*10,z,2,.18,"light")
for x in range(-150,151,6):
    for sign in (-1,1):
        stripe(x,sign*149,3,.18,"light")
for sign in (-1,1):
    for z in range(22,140,5):
        stripe(40*sign,z,.5,4.8,"orange" if z%2 else "light")
for x in range(39,60,4):
    stripe(x,61,2,.24)
for x in range(-150,151,10):
    if abs(x) > 48:
        stripe(x,100,.11,88,"post")
# A painted pit gantry and a pair of service gantries at the track entrance.
gantryStart = {k: len(v.get("instances", [])) for k, v in objects.items()}
for x in [-6, 6]:
    for z in [-16, -18]:
        batch("deep", x, 4.4, z, 0.68, 8.8, 0.68)
        batch("yellow", x, 1.9, z, 0.8, 3.8, 0.79)
        for y in [0.6, 1.5, 2.4, 3.3]:
            batch("dark", x, y, z, 0.82, 0.41, 0.83)
        batch("light", x, 7.1, z, 1.08, 0.37, 1.08)
        batch("orange", x, 8.85, z, 1.02, 1.09, 1.02)
    for k in range(4):
        batch("post", x, 4.55 + k * 0.85, -17, 0.29, 0.14, 2.2)
for z in [-16, -18]:
    batch("orange", 0, 8.28, z, 13, 0.42, 0.84)
    batch("deep", 0, 9.92, z, 13, 0.26, 0.7)
    for j in range(12):
        batch("orange", j - 5.5, 9.15, z, 0.16, 1.91, 0.29, rz=32 * (-1) ** j)
batch("ink", 0, 9.02, -15.49, 10.26, 2, 0.22)
for k in range(9):
    batch("bulb" if k % 3 else "teal", -4 + k, 7.92, -15.48, 0.55, 0.19, 0.24)
letters = {
    "B": ["110", "101", "110", "101", "110"],
    "L": ["100", "100", "100", "100", "111"],
    "O": ["111", "101", "101", "101", "111"],
    "C": ["111", "100", "100", "100", "111"],
    "K": ["101", "101", "110", "101", "101"],
    "S": ["111", "100", "111", "001", "111"],
}
for j, ch in enumerate("BLOCKS"):
    for row, bits in enumerate(letters[ch]):
        for col, b in enumerate(bits):
            if b == "1":
                batch(
                    "yellow" if j == 0 else "snow",
                    (j * 4 + col - 11) * 0.30,
                    9.02 + (2 - row) * 0.286,
                    -15.34,
                    0.294,
                    0.278,
                    0.17,
                )
for k, v in objects.items():
    for row in v.get("instances", [])[gantryStart.get(k, 0) :]:
        row[1] = round(row[1] * 0.78, 4)
        row[4] = round(row[4] * 0.78, 4)
for x in [-99, -88, 89, 100, 111]:
    z = -184
    batch("deep", x, 4, z, 10.9, 8, 9)
    batch("light", x, 8.33, z, 11.03, 0.69, 9.29)
    batch("orange", x, 6.7, z + 4.6, 11, 0.47, 0.14)
    for i in range(8):
        batch("window", x - 4.6 + i * 1.31, 5.55, z + 4.6, 1.2, 1.5, 0.11)
    for j in range(9):
        batch("post", x, 0.25 + 0.48 * j, z + 4.6, 8, 0.43, 0.18)
for s in [-1, 1]:
    for i in range(-40, 41):
        c = "light" if i % 2 else "orange"
        if s > 0 or abs(i) > 3:
            batch(c, i * 4, 0.5, 161 * s, 3.98, 1, 0.64)
        batch(c, 161 * s, 0.5, i * 4, 0.64, 1, 3.98)
    for x in [165 * s]:
        for j in range(4):
            for i in range(1 + (j % 3)):
                z = 19 + j * 4
                batch(
                    ["post", "orange", "teal", "yellow"][(j + i) % 4],
                    x,
                    1.52 + i * 3.1,
                    z,
                    9,
                    3,
                    3.8,
                )
                for n in range(12):
                    batch(
                        "deep",
                        x - 4.22 + n * 0.77,
                        1.5 + i * 3.1,
                        z - 1.92,
                        0.078,
                        2.87,
                        0.1,
                    )
    for z in [-44, -26, -12, 12, 28, 44]:
        x = 44 * s
        batch("dark", x, 5.2, z, 0.27, 10.4, 0.27)
        batch("dark", x - 1.4 * s, 10.34, z, 3, 0.24, 0.24)
        batch("bulb", x - 2.8 * s, 10.19, z, 1.76, 0.15, 0.8)
for i in range(68):
    a = i * math.tau / 68
    x, z = math.cos(a) * rng.uniform(303, 358), math.sin(a) * rng.uniform(303, 358)
    height = rng.uniform(11, 36)
    batch("mount", x, height * 0.17 - 3, z, 44, height * 1.5, 44, kind="column")
    if i % 3 == 0:
        batch("mist", x, height * 0.798 - 3, z, 16, height * 0.28, 16, kind="column")
for i in range(137):
    a = i * math.tau / 137
    r = rng.uniform(172, 211) / max(abs(math.cos(a)), abs(math.sin(a)))
    x, z = math.cos(a) * r, math.sin(a) * r
    h = rng.uniform(3, 10)
    if abs(x) < 54 and z < -155:
        continue
    batch("wood", x, h * 0.3, z, 0.52, h * 0.65, 0.52)
    for j in range(3):
        batch(
            ["forest", "green", "grass"][j],
            x,
            h * (0.44 + j * 0.2),
            z,
            h * (0.59 - j * 0.08),
            h * 0.54,
            h * (0.59 - j * 0.08),
            kind="column",
        )
# The north road crosses the old perimeter and continues through the gate.
for z in range(-50, -247, -4):
    stripe(0, z, 12, 3.97, "tile" if (z + 50) % 8 else "dock")
    for side in (-1, 1):
        stripe(side * 6.2, z, .26, 3.97, "yellow")
        if z > -140 and z % 16 == -50 % 16:
            batch("dark", side * 7, 1.25, z, .28, 2.5, .28)
            batch("bulb", side * 7, 2.65, z, .54, .52, .54)
for z in (-192, -212, -232):
    for side in (-1, 1):
        stripe(side * 22.75, z, 32.5, 5, "post")
for x in (-33, 33):
    stripe(x, -212, 5, 65, "post")
batch("ground", 0, -0.6, 0, 780, 0.8, 780, shadow=False)
for name, tone, decay in [
    ("click", 864, 30),
    ("crack", 112, 8),
    ("hammer", 411, 15),
    ("deny", 197, 19),
    ("shot", 135, 18), ("blast", 69, 9), ("reload", 620, 40),
]:
    with wave.open(str(home / "assets" / (name + ".wav")), "wb") as sound:
        sound.setparams((1, 2, 22050, 0, "NONE", ""))

        def ping(i, name=name, tone=tone, decay=decay):
            t = i / 22050
            if name in ("shot", "blast", "reload"):
                if name == "reload":
                    t = t if t < .17 else t - .17
                noise = rng.uniform(-1, 1) * math.exp(-t * (8 if name == "blast" else 28))
                return int(15000 * math.exp(-decay * t) *
                           (.58 * math.sin(tone * t * 6.283 * (1 + math.exp(-t * 40))) + noise))
            n = (
                rng.uniform(-1, 1)
                * (0.84 if name == "crack" else 0.33)
                * math.exp(-t * 36)
            )
            return int(
                13200
                * math.exp(-decay * t)
                * (
                    0.69 * math.sin(tone * t * 6.283)
                    + n
                    + 0.27 * math.sin(tone * t * 14)
                )
            )

        sound.writeframes(b"".join(struct.pack("<h", ping(i)) for i in range(11025)))
    game["assets"][name] = "assets/" + name + ".wav"
(home / "project.json").write_text(
    json.dumps(game, ensure_ascii=False, separators=(",", ":")), encoding="utf8"
)
