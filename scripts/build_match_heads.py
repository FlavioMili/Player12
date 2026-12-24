#!/usr/bin/env python3
"""Bakes the footballers' heads of the 3D match view.

Input: the CC0 assets of MakeHuman (www.makehumancommunity.org):
  base.obj and data/targets of the "makehuman" repository, and the unpacked
  "makehuman_system_assets" pack (skins, hair, eyebrows, eyelashes).
Output: assets/models/heads.bin, heads_skin.png and heads_hair.png, read by
  src/gui/render/gpu/head_model.cpp.

usage: build_match_heads.py BASE.OBJ TARGETS_DIR PACK_DIR OUT_DIR
Needs numpy and Pillow.
"""
import struct
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter

BASE, TARGETS, PACK, OUT = (Path(value) for value in sys.argv[1:5])

# Bind pose of the match figures (metres; +X his right, +Y ahead, +Z up).
HEAD_CENTRE = np.array([0.0, 0.0, 1.69])
HEAD_HEIGHT = 0.224
NECK_CUT = 1.440  # just inside the collar
UNIT = 1.0 / 100000.0  # metres per stored step

SKINS = [
    "skins/young_caucasian_male/young_lightskinned_male_diffuse.png",
    "skins/young_african_male/young_darkskinned_male_diffuse.png",
    "skins/young_asian_male/young_lightskinned_male_diffuse3.png",
]
SCALP_FROM = 1  # this photo shows the hairline best
SKIN_BOX = (0.634, 0.170, 1.0, 0.862)  # u0, top, u1, bottom of the head
SKIN_TILE = (560, 1056)
HAIRS = ["short01", "short02", "short04", "afro01"]
BROWS = ["eyebrow012", "eyebrow001", "eyebrow008", "eyebrow004"]
LASHES = "eyelashes01"
HAIR_TILE = 512
PLAIN_SKIN = (0.10, 0.50)  # unpainted skin colour in a skin tile
# Kinds of surface, told apart by head.frag.
SKIN, INSIDE, TEETH, EYE, CARD = range(5)

# race (0 light, 1 dark, 2 asian) and how each man differs from the average.
PEOPLE = [
    (0, {"head/head-rectangular": 0.25, "chin/chin-prominent-incr": 0.5, "nose/nose-hump-incr": 0.5, "eyebrows/eyebrows-trans-down": 0.4}),
    (0, {"head/head-oval": 0.7, "nose/nose-scale-vert-incr": 0.4, "cheek/l-cheek-bones-incr": 0.5, "cheek/r-cheek-bones-incr": 0.5}),
    (0, {"head/head-square": 0.35, "chin/chin-width-incr": 0.5, "nose/nose-width2-incr": 0.4, "head/head-age-incr": 0.35}),
    (0, {"head/head-triangular": 0.25, "nose/nose-point-up": 0.4, "mouth/mouth-scale-horiz-incr": 0.4}),
    (0, {"head/head-diamond": 0.3, "nose/nose-scale-depth-incr": 0.6, "chin/chin-cleft-incr": 0.6, "head/head-fat-decr": 0.5}),
    (1, {"head/head-oval": 0.4, "nose/nose-width1-decr": 0.3, "chin/chin-prominent-incr": 0.4}),
    (1, {"head/head-square": 0.3, "chin/chin-width-incr": 0.5, "nose/nose-flaring-incr": 0.4, "head/head-age-incr": 0.25}),
    (1, {"head/head-diamond": 0.3, "cheek/l-cheek-bones-incr": 0.6, "cheek/r-cheek-bones-incr": 0.6, "head/head-fat-decr": 0.5}),
    (1, {"head/head-rectangular": 0.25, "nose/nose-scale-depth-incr": 0.4, "forehead/forehead-nubian-incr": 0.3}),
    (2, {"head/head-oval": 0.4, "chin/chin-prominent-incr": 0.3}),
    (2, {"head/head-square": 0.3, "nose/nose-scale-depth-incr": 0.5, "chin/chin-width-incr": 0.3}),
    (2, {"head/head-rectangular": 0.2, "caucasian": 0.5, "nose/nose-hump-incr": 0.4}),
]
RACES = ["caucasian", "african", "asian"]
UNITS = "expression/units/caucasian/"
EXPRESSIONS = [
    {"eye-left-closure": 1.0, "eye-right-closure": 1.0},
    {"mouth-open": 0.26, "mouth-part-later": 0.20},
    {"mouth-corner-puller": 0.9, "mouth-part-later": 0.5, "mouth-retraction": 0.35, "eye-left-slit": 0.30, "eye-right-slit": 0.30, "mouth-open": 0.10},
    {"mouth-depression": 0.8, "eyebrows-left-inner-up": 0.9, "eyebrows-right-inner-up": 0.9, "mouth-compression": 0.3},
]


def read_obj(path, group=None):
    points, uvs, faces, current = [], [], [], None
    for line in path.read_text(errors="replace").splitlines():
        word = line.split()
        if not word:
            continue
        if word[0] == "v":
            points.append([float(v) for v in word[1:4]])
        elif word[0] == "vt":
            uvs.append([float(v) for v in word[1:3]])
        elif word[0] == "g":
            current = word[1] if len(word) > 1 else None
        elif word[0] == "f" and (group is None or current == group):
            corner = [tuple(int(i) - 1 for i in c.split("/")[:2]) for c in word[1:]]
            faces += [(corner[0], corner[i], corner[i + 1]) for i in range(1, len(corner) - 1)]
    return np.array(points), np.array(uvs), faces


def add_target(points, name, weight):
    path = TARGETS / (name + ".target")
    if not path.exists():
        raise SystemExit(f"missing target {path}")
    for line in path.read_text(errors="replace").splitlines():
        word = line.split()
        if len(word) == 4 and not line.startswith("#"):
            points[int(word[0])] += weight * np.array([float(v) for v in word[1:]])


class Fitted:
    """A MakeHuman garment (hair, brow, lash) that follows the body mesh."""

    def __init__(self, folder):
        directory = PACK / folder
        proxy = next(directory.glob("*.mhclo"))
        self.scales, rows, reading = {}, [], False
        for line in proxy.read_text(errors="replace").splitlines():
            word = line.split()
            if not word or word[0].startswith("#"):
                continue
            if word[0] in ("x_scale", "y_scale", "z_scale"):
                self.scales[word[0][0]] = (int(word[1]), int(word[2]), float(word[3]))
            elif word[0] == "verts":
                reading = True
            elif reading and word[0].lstrip("-").isdigit():
                if len(word) == 1:
                    rows.append([int(word[0])] * 3 + [1.0, 0.0, 0.0, 0.0, 0.0, 0.0])
                else:
                    rows.append([int(v) for v in word[:3]] + [float(v) for v in word[3:9]])
            elif word[0] == "delete_verts":
                reading = False
        rows = np.array(rows)
        self.near = rows[:, :3].astype(int)
        self.weights, self.offsets = rows[:, 3:6], rows[:, 6:9]
        _, self.uvs, self.faces = read_obj(next(directory.glob("*.obj")))

    def on(self, body):
        size = np.ones(3)
        for axis, name in enumerate("xyz"):
            if name in self.scales:
                a, b, apart = self.scales[name]
                size[axis] = abs(body[a, axis] - body[b, axis]) / apart
        return np.einsum("ij,ijk->ik", self.weights, body[self.near]) + self.offsets * size


def to_game(points):
    return np.stack([-points[:, 0], points[:, 2], points[:, 1]], axis=1)


class Part:
    """Triangles over split (position, uv) corners of one source mesh."""

    def __init__(self, faces, uvs):
        table, self.triangles = {}, []
        for face in faces:
            self.triangles.append([table.setdefault(corner, len(table)) for corner in face])
        corners = list(table)
        self.source = np.array([c[0] for c in corners])
        self.uv = np.array([uvs[c[1]] for c in corners])
        self.triangles = np.array(self.triangles)
        self.welded = np.array([[c[0] for c in face] for face in faces])


def normals_of(points, triangles):
    a, b, c = (points[triangles[:, i]] for i in range(3))
    flat = np.cross(b - a, c - a)
    out = np.zeros_like(points)
    for i in range(3):
        np.add.at(out, triangles[:, i], flat)
    return out / np.maximum(np.linalg.norm(out, axis=1, keepdims=True), 1e-12)


def smooth(low, high, value):
    t = np.clip((value - low) / (high - low), 0.0, 1.0)
    return t * t * (3.0 - 2.0 * t)


def into_collar(points):
    """Draws the lower neck and shoulders in until they fit the shirt."""
    out = points.copy()
    height = points[:, 2]
    out[:, 1] += 0.036 * (1.0 - smooth(1.505, 1.600, height))
    # The room there is: a slim neck below, no limit from the jaw up.
    across = 0.055 + 0.010 * smooth(1.570, 1.620, height)
    along = 0.056 + 0.054 * smooth(1.530, 1.620, height)
    reach = np.maximum(np.hypot(out[:, 0] / across, (out[:, 1] + 0.004) / along), 1e-6)
    free = 0.85
    held = free + (1.0 - free) * np.tanh((reach - free) / (1.0 - free))
    pull = np.where(reach > free, held / reach, 1.0)
    pull = pull + (1.0 - pull) * smooth(1.600, 1.625, height)
    out[:, 0] *= pull
    out[:, 1] = (out[:, 1] + 0.004) * pull - 0.004
    return out


def grid(rows, columns):
    return np.array([t for r in range(rows - 1) for c in range(columns - 1)
                     for t in ((r * columns + c, r * columns + c + 1, (r + 1) * columns + c),
                               (r * columns + c + 1, (r + 1) * columns + c + 1, (r + 1) * columns + c))])


def facing_front(points, triangles):
    """The triangles wound so that they are seen from ahead (+Y)."""
    a, b, c = (points[triangles[:, i]] for i in range(3))
    away = np.cross(b - a, c - a)[:, 1] < 0
    out = triangles.copy()
    out[away] = out[away][:, [0, 2, 1]]
    return out


def main():
    base, base_uv, body_faces = read_obj(BASE, "body")

    def person(race, changes):
        points = base.copy()
        share = changes.get("caucasian", 0.0)
        add_target(points, f"macrodetails/{RACES[race]}-male-young", 1.0 - share)
        if share:
            add_target(points, "macrodetails/caucasian-male-young", share)
        add_target(points, "macrodetails/universal-male-young-averagemuscle-averageweight", 1.0)
        for name, weight in changes.items():
            if name != "caucasian":
                add_target(points, name, weight)
        return points

    people = [person(race, changes) for race, changes in PEOPLE]
    hairs = [Fitted("hair/" + name) for name in HAIRS]
    brows = [Fitted("eyebrows/" + name) for name in BROWS]
    lashes = Fitted("eyelashes/" + LASHES)
    eye = Fitted("eyes/low-poly")

    # Everyone is brought to one size, eyes and skull in one place.
    used = np.unique(np.array([[c[0] for c in f] for f in body_faces]))
    places = []
    for points in people:
        body = to_game(points)
        eyes = to_game(eye.on(points))
        eye_height = (eyes[:, 2].max() + eyes[:, 2].min()) / 2
        top = body[used, 2].max()
        # The chin: lowest point of the front of the face near the middle.
        front = body[used]
        middle = front[(np.abs(front[:, 0]) < 0.05) & (front[:, 2] > eye_height - 1.6) & (front[:, 2] < eye_height)]
        low = middle[middle[:, 1] > np.percentile(middle[:, 1], 40)]
        chin_line = eye_height - (top - eye_height) * 0.98
        scale = HEAD_HEIGHT / (top - chin_line)
        head = front[front[:, 2] > chin_line + 0.4 * (top - chin_line)]
        middle_y = (head[:, 1].max() + head[:, 1].min()) / 2
        places.append((scale, np.array([0.0, middle_y, eye_height])))
    target = HEAD_CENTRE + np.array([0.0, 0.006, 0.002])

    def placed(points, who):
        scale, origin = places[who]
        return into_collar((points - origin) * scale + target)

    # Head and neck of the body mesh.
    average = np.mean([placed(to_game(p), i) for i, p in enumerate(people)], axis=0)
    head_faces = [f for f in body_faces
                  if all(average[c[0], 2] > NECK_CUT and abs(average[c[0], 0]) < 0.12 for c in f)]
    skin = Part(head_faces, base_uv)

    parts = [("skin", skin, None, 0),
             (LASHES, Part(lashes.faces, lashes.uvs), lashes, len(HAIRS) + len(BROWS))]
    for index, brow in enumerate(brows):
        parts.append((BROWS[index], Part(brow.faces, brow.uvs), brow, len(HAIRS) + index))
    for index, hair in enumerate(hairs):
        parts.append((HAIRS[index], Part(hair.faces, hair.uvs), hair, index))
    tiles = len(HAIRS) + len(BROWS) + 1

    def positions(points, who):
        out, normals = [], []
        for _, part, fitted, _ in parts:
            mesh = to_game(points if fitted is None else fitted.on(points))
            mesh = placed(mesh, who)
            faces = part.welded
            normal = normals_of(mesh, faces)
            out.append(mesh[part.source])
            normals.append(normal[part.source])
        return np.concatenate(out), np.concatenate(normals)

    shapes = [positions(points, who) for who, points in enumerate(people)]

    # Expressions as offsets from one average man.
    deltas = []
    for units in EXPRESSIONS:
        moved = people[0].copy()
        for name, weight in units.items():
            add_target(moved, UNITS + name, weight)
        deltas.append(positions(moved, 0)[0] - shapes[0][0])

    # Where things are on a face: found on the skin picture.
    u0, v0, u1, v1 = SKIN_BOX
    count = len(skin.source)
    skin_uv = (np.stack([skin.uv[:, 0], 1.0 - skin.uv[:, 1]], axis=1) - [u0, v0]) / [u1 - u0, v1 - v0]
    average_skin = np.mean([shape[0][:count] for shape in shapes], axis=0)

    def mark(u, v):
        return np.argsort((skin_uv[:, 0] - u) ** 2 * 0.28 + (skin_uv[:, 1] - v) ** 2)[:4]

    mouth, nose, ear = mark(0.755, 0.50), mark(0.68, 0.50), mark(0.58, 0.30)

    # Beard: from the sideburns along the jaw, and round the mouth.
    x, y, z = np.abs(average_skin[:, 0]), average_skin[:, 1], average_skin[:, 2]
    mouth_z, nose_z = average_skin[mouth, 2].mean(), average_skin[nose, 2].mean()
    cheek_line = mouth_z + 0.010 + 0.030 * smooth(0.038, 0.068, x)
    jaw = (1.0 - smooth(cheek_line - 0.004, cheek_line + 0.007, z)) * smooth(1.578, 1.592, z)
    jaw *= smooth(-0.022, -0.004, y)
    lip_hair = (1.0 - smooth(0.030, 0.042, x)) * (1.0 - smooth(nose_z - 0.007, nose_z - 0.001, z)) * smooth(0.05, 0.07, y)
    beard = np.maximum(jaw, lip_hair * smooth(1.578, 1.592, z))

    outside = (skin_uv < 0.0).any(axis=1) | (skin_uv > 1.0).any(axis=1)
    # Off the picture lie the lower neck and the cavities; those are patches of
    # their own, which stay up in the head and off its sides.
    inside_mouth = np.zeros(count, dtype=bool)
    patch = np.arange(count)
    hidden = skin.triangles[outside[skin.triangles].all(axis=1)]
    while True:
        lowest = patch.copy()
        for corner in range(3):
            np.minimum.at(lowest, hidden[:, corner], patch[hidden].min(axis=1))
        if (lowest == patch).all():
            break
        patch = lowest
    for one in np.unique(patch[outside]):
        members = outside & (patch == one)
        if z[members].min() > 1.555 and x[members].max() < 0.05:
            inside_mouth |= members
    skin_uv[outside] = PLAIN_SKIN
    follows_head = smooth(1.505, 1.575, average_skin[:, 2])

    uv = [skin_uv]
    info = [np.stack([np.where(inside_mouth, INSIDE, SKIN), beard * 255, follows_head * 255, np.zeros(count)], axis=1)]
    for _, part, _, tile in parts[1:]:
        flipped = np.stack([part.uv[:, 0], 1.0 - part.uv[:, 1]], axis=1)
        box = HAIR_BOXES[tile]
        within = (flipped - box[:2]) / (np.array(box[2:]) - box[:2])
        edge = 2.0 / HAIR_TILE  # tiles never bleed into each other
        uv.append(np.stack([(tile + np.clip(within[:, 0], edge, 1 - edge)) / tiles, np.clip(within[:, 1], edge, 1 - edge)], axis=1))
        info.append(np.tile([CARD, 0, 255, tile], (len(part.source), 1)))
    triangles = [part.triangles for _, part, _, _ in parts]
    names = [name for name, _, _, _ in parts]

    # Teeth and eyeballs are simple enough to be made here.
    def teeth_of(points):
        across = np.linspace(-1.0, 1.0, 15)
        at = points[mouth].mean(axis=0)
        rows = [np.stack([0.0215 * np.sin(across * 1.35) / np.sin(1.35),
                          at[1] - 0.0125 - 0.019 * across ** 2 - 0.0012 * r,
                          np.full(15, at[2] + 0.0105 - 0.0092 * r) + 0.0012 * across ** 2], axis=1) for r in (0, 1)]
        normal = np.stack([across * 0.7, np.ones(15), np.zeros(15)], axis=1)
        return np.concatenate(rows), np.tile(normal / np.linalg.norm(normal, axis=1, keepdims=True), (2, 1))

    EYE_ROWS, EYE_COLUMNS = 11, 17
    tall, wide = np.meshgrid(np.linspace(-1.25, 1.25, EYE_ROWS), np.linspace(-1.35, 1.35, EYE_COLUMNS), indexing="ij")
    ball_out = np.stack([np.sin(wide) * np.cos(tall), np.cos(wide) * np.cos(tall), np.sin(tall)], axis=-1).reshape(-1, 3)

    made = []
    for who, points in enumerate(people):
        spots, outs = teeth_of(shapes[who][0][:count])
        ball = placed(to_game(eye.on(points)), who)
        for side in (1.0, -1.0):
            half = ball[ball[:, 0] * side > 0]
            centre = (half.max(axis=0) + half.min(axis=0)) / 2
            radius = (half[:, 2].max() - half[:, 2].min()) / 2
            centre[1] = half[:, 1].max() - radius - 0.0008  # behind the lids
            spots = np.concatenate([spots, centre + ball_out * radius * 0.985])
            outs = np.concatenate([outs, ball_out])
        made.append((spots, outs))
    triangles.append(facing_front(made[0][0], grid(2, 15)))
    names.append("teeth")
    uv.append(np.stack([np.tile(np.linspace(0, 1, 15), 2), np.repeat([0.0, 1.0], 15)], axis=1))
    info.append(np.tile([TEETH, 0, 255, 0], (30, 1)))
    for side in range(2):
        first = 30 + side * len(ball_out)
        triangles.append(facing_front(ball_out, grid(EYE_ROWS, EYE_COLUMNS)))
        names.append(f"eye{side}")
        uv.append(np.zeros((len(ball_out), 2)))
        info.append(np.tile([EYE, 0, 255, side], (len(ball_out), 1)))
    shapes = [(np.concatenate([p, more]), np.concatenate([n, turned])) for (p, n), (more, turned) in zip(shapes, made)]
    deltas = [np.concatenate([d, np.zeros((len(made[0][0]), 3))]) for d in deltas]
    uv = np.concatenate(uv)
    info = np.round(np.concatenate(info)).astype(np.uint8)
    neutral = np.mean([shape[0] for shape in shapes], axis=0)

    # Solid parts first, then lashes, brows and hair, each with its own range.
    starts = np.cumsum([0] + [int(t.max()) + 1 for t in triangles])
    total = len(uv)
    assert starts[-1] == total
    order = ["skin", "teeth", "eye0", "eye1", LASHES] + BROWS + HAIRS
    chunks = {name: (t + starts[i]).reshape(-1) for i, (name, t) in enumerate(zip(names, triangles))}
    solid = np.concatenate([chunks[name] for name in order[:4]])
    groups = [solid] + [chunks[name] for name in order[4:]]
    ranges, first = [], 0
    for group in groups:
        ranges.append((first, len(group)))
        first += len(group)
    indices = np.concatenate(groups)
    print({name: len(chunk) // 3 for name, chunk in chunks.items()})
    count = total

    OUT.mkdir(parents=True, exist_ok=True)
    with open(OUT / "heads.bin", "wb") as out:
        out.write(b"FMHD")
        out.write(struct.pack("<8I", 1, len(people), count, len(indices), len(EXPRESSIONS), len(HAIRS), len(BROWS), tiles))
        for first, size in ranges:
            out.write(struct.pack("<2I", first, size))
        for race, _ in PEOPLE:
            out.write(struct.pack("<I", race))
        out.write(np.array(SKIN_MEANS, dtype="<f4").tobytes())
        out.write(uv.astype("<f4").tobytes())
        out.write(info.tobytes())
        for points, normal in shapes:
            out.write(packed(points - HEAD_CENTRE, normal))
        for delta in deltas:
            out.write(packed(delta, np.tile([0.0, 0.0, 1.0], (count, 1))))
        out.write(indices.astype("<u2").tobytes())
    print("vertices", count, "bytes", (OUT / "heads.bin").stat().st_size)
    if len(sys.argv) > 5:  # everything in one file, to look at the result
        np.savez(sys.argv[5], neutral=neutral, uv=uv, ranges=np.array(ranges), tri=indices, shapes=np.array([s[0] for s in shapes]), deltas=np.array(deltas))


def packed(points, normals):
    """Eight bytes a vertex: x, y, z in UNIT, then the normal (octahedral)."""
    flat = normals / np.maximum(np.abs(normals).sum(axis=1, keepdims=True), 1e-9)
    folded = (1.0 - np.abs(flat[:, [1, 0]])) * np.where(flat[:, :2] >= 0, 1.0, -1.0)
    octa = np.where(flat[:, 2:3] < 0, folded, flat[:, :2])
    out = np.zeros(len(points), dtype=[("p", "<i2", 3), ("n", "i1", 2)])
    out["p"] = np.round(points / UNIT).clip(-32767, 32767)
    out["n"] = np.round(octa * 127)
    return out.tobytes()


def opaque_box(image):
    """The part of a cut-out picture with something on it, in 0..1."""
    alpha = np.asarray(image)[:, :, 3] > 24
    alpha[int(alpha.shape[0] * 0.965):, :] = False
    rows, columns = np.where(alpha.any(axis=1))[0], np.where(alpha.any(axis=0))[0]
    height, width = alpha.shape
    return [columns[0] / width, rows[0] / height, (columns[-1] + 1) / width, (rows[-1] + 1) / height]


def bake_textures():
    OUT.mkdir(parents=True, exist_ok=True)
    u0, v0, u1, v1 = SKIN_BOX

    def head_of(path):
        image = Image.open(PACK / path).convert("RGB")
        w, h = image.size
        return image.crop((int(u0 * w), int(v0 * h), int(u1 * w), int(v1 * h))).resize(SKIN_TILE, Image.LANCZOS)

    sheet = Image.new("RGBA", (SKIN_TILE[0] * len(SKINS), SKIN_TILE[1]))
    dark = np.asarray(head_of(SKINS[SCALP_FROM]).convert("L").filter(ImageFilter.GaussianBlur(5))).astype(float)
    scalp = np.clip((52.0 - dark) / 26.0, 0, 1)
    # Eyes, nostrils and mouth are dark too, but no hair grows there.
    scalp[:, int(SKIN_TILE[0] * 0.80):] = 0.0
    for index, path in enumerate(SKINS):
        tile = head_of(path)
        # Plain skin over the hands and lettering beside the head.
        width, height = SKIN_TILE
        plain = tile.getpixel((int(PLAIN_SKIN[0] * width), int(PLAIN_SKIN[1] * height)))
        for box in ((0, int(height * 0.87), int(width * 0.36), height), (int(width * 0.925), int(height * 0.78), width, height),
                    (0, 0, int(width * 0.34), int(height * 0.022)), (0, 0, int(width * 0.20), int(height * 0.115))):
            tile.paste(plain, box)
        face = np.asarray(tile).astype(float)[int(height * 0.32):int(height * 0.68), int(width * 0.40):int(width * 0.84)] / 255.0
        SKIN_MEANS.append((np.where(face <= 0.04045, face / 12.92, ((face + 0.055) / 1.055) ** 2.4)).reshape(-1, 3).mean(axis=0))
        tile.putalpha(Image.fromarray((scalp * 255).astype(np.uint8)))
        sheet.paste(tile, (index * SKIN_TILE[0], 0))
    sheet.save(OUT / "heads_skin.png", optimize=True)

    strips = []
    for folder in [f"hair/{n}" for n in HAIRS] + [f"eyebrows/{n}" for n in BROWS] + [f"eyelashes/{LASHES}"]:
        names = list((PACK / folder).glob("*diffuse.png")) or [p for p in (PACK / folder).glob("*.png") if "normal" not in p.name]
        image = Image.open(names[0]).convert("RGBA")
        box = opaque_box(image)
        HAIR_BOXES.append(box)
        w, h = image.size
        crop = image.crop((int(box[0] * w), int(box[1] * h), int(box[2] * w), int(box[3] * h)))
        pixels = np.asarray(crop).astype(float)
        alpha = pixels[:, :, 3] / 255.0
        light = pixels[:, :, :3] @ [0.30, 0.59, 0.11]
        inside = light[alpha > 0.5]
        # Strands only: the colour comes from the player.
        low, high = np.percentile(inside, [2, 98])
        light = np.clip((light - low) / max(high - low, 12.0), 0, 1)
        light = np.where(alpha > 0.02, light, light[alpha > 0.5].mean())
        both = Image.merge("LA", (Image.fromarray((light * 255).astype(np.uint8)), Image.fromarray((alpha * 255).astype(np.uint8))))
        strips.append(both.resize((HAIR_TILE, HAIR_TILE), Image.LANCZOS))
    sheet = Image.new("LA", (HAIR_TILE * len(strips), HAIR_TILE))
    for index, strip in enumerate(strips):
        sheet.paste(strip, (index * HAIR_TILE, 0))
    sheet.save(OUT / "heads_hair.png", optimize=True)


HAIR_BOXES, SKIN_MEANS = [], []
bake_textures()
main()
