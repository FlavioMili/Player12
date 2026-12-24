#!/usr/bin/env python3
"""Bakes the spectators of the 3D match view: posed, dressed people seen from
three sides, as a sheet of small pictures without colours of their own.

Input: the CC0 assets of MakeHuman (www.makehumancommunity.org):
  base.obj, data/targets and data/rigs of the "makehuman" repository, and the
  unpacked "makehuman_system_assets" pack (clothes, hair, skins, eyes).
Output: assets/models/crowd_parts.png and crowd_shape.png, read by
  src/gui/render/gpu/crowd_pass.cpp.

A picture of the sheet is TILE pixels for WIDE x TALL metres; the seat is
BELOW metres above its lower edge. Columns: people, then sides; rows: poses.
  crowd_parts: R top, G skin, B hair or hat, A anything at all (the rest of
               it is trousers and shoes)
  crowd_shape: R, G normal (to the right, up), B shade, A scarf

usage: build_match_crowd.py BASE.OBJ TARGETS_DIR RIG_DIR PACK_DIR OUT_DIR
Needs numpy and Pillow.
"""
import json
import sys
from multiprocessing import Pool
from pathlib import Path

import numpy as np
from PIL import Image

from makehuman_mesh import Fitted, add_target, read_obj

BASE, TARGETS, RIG, PACK, OUT = (Path(value) for value in sys.argv[1:6])

TILE = (96, 128)
TALL = 2.12
WIDE = TALL * TILE[0] / TILE[1]
BELOW = 0.35
FINE = 3  # each pixel is this many squared
SIDES = [0.0, 35.0, 70.0]  # degrees the viewer stands off to the right
LOOK_DOWN = np.tan(np.radians(12.0))
SPACING = 0.0040  # metres between the points a surface is made of
SEAT = 0.47
WORKERS = 3

TOP, SKIN, HAIR, TROUSERS, SCARF = range(5)

# race share, age, sex, build, clothes, hair, long sleeves, hat
PEOPLE = [
    ("caucasian", "young", "male", "average", "male_casualsuit04", "short02", False, False),
    ("african", "young", "male", "average", "male_casualsuit01", "afro01", True, False),
    ("caucasian", "old", "male", "max", "male_casualsuit06", "short04", True, False),
    ("caucasian", "young", "male", "max", "male_casualsuit04", "short01", True, True),
    ("caucasian", "young", "female", "average", "female_casualsuit01", "long01", True, False),
    ("african", "young", "female", "average", "female_casualsuit01", "bob01", False, False),
    ("asian", "young", "male", "average", "male_casualsuit06", "short03", True, False),
    ("caucasian", "young", "female", "average", "female_casualsuit01", "ponytail01", True, True),
]

# Directions of the limbs (his right, ahead, up), right side first; a single
# one is mirrored. "lean" and "nod" are degrees forward.
SIT = {"thigh": (0.16, 0.97, 0.02), "shin": (0.02, 0.05, -1.0), "seated": True}
STAND = {"thigh": (0.07, 0.04, -1.0), "shin": (0.02, -0.06, -1.0), "seated": False}
POSES = [
    dict(SIT, lean=4, nod=-5, arm=(0.26, 0.24, -0.93), hand=(-0.22, 0.95, -0.12)),
    dict(SIT, lean=34, nod=-30, arm=(0.20, 0.66, -0.72), hand=(-0.52, 0.80, 0.22)),
    dict(SIT, lean=0, nod=-3, arm=(0.30, 0.36, -0.88), hand=(-0.93, 0.33, 0.14)),
    dict(STAND, lean=3, nod=-3, arm=(0.20, 0.08, -0.97), hand=(-0.18, 0.52, -0.83)),
    dict(STAND, lean=2, nod=-4, arm=(0.36, 0.40, -0.84), hand=(-0.06, 0.78, 0.62)),
    dict(STAND, lean=5, nod=-6, arm=(0.26, 0.46, -0.84), hand=(-0.44, 0.72, 0.54)),
    dict(STAND, lean=-3, nod=-6, arm=(0.60, 0.14, 0.78), hand=(0.18, 0.10, 0.98)),
    dict(STAND, lean=-1, nod=-4, arm=(0.70, 0.22, 0.68), hand=(0.12, 0.10, 0.98), scarf=True),
    dict(STAND, lean=2, nod=-2, arm=[(0.50, 0.25, 0.83), (0.30, 0.10, -0.95)],
         hand=[(-0.10, 0.25, 0.96), (-0.25, 0.80, 0.50)]),
    dict(SIT, lean=9, nod=12, arm=(0.62, 0.42, 0.66), hand=(-0.80, -0.36, 0.44)),
]


def to_game(points):
    return np.stack([-points[:, 0], points[:, 2], points[:, 1]], axis=1) * 0.1


def turning(axis, degrees):
    axis = np.asarray(axis, float) / np.linalg.norm(axis)
    angle = np.radians(degrees)
    k = np.array([[0, -axis[2], axis[1]], [axis[2], 0, -axis[0]], [-axis[1], axis[0], 0]])
    return np.eye(3) + np.sin(angle) * k + (1 - np.cos(angle)) * k @ k


def turning_onto(start, end):
    start, end = start / np.linalg.norm(start), end / np.linalg.norm(end)
    axis = np.cross(start, end)
    sine = np.linalg.norm(axis)
    if sine < 1e-6:
        return np.eye(3)
    return turning(axis, np.degrees(np.arctan2(sine, start @ end)))


class Rig:
    def __init__(self, count):
        skeleton = json.loads((RIG / "default.mhskel").read_text())
        table = json.loads((RIG / "default_weights.mhw").read_text())["weights"]
        self.names, bones = [], skeleton["bones"]
        while len(self.names) < len(bones):  # parents first
            self.names += [n for n, b in bones.items()
                           if n not in self.names and (b["parent"] is None or b["parent"] in self.names)]
        self.parent = {n: bones[n]["parent"] for n in self.names}
        self.joints = {n: (skeleton["joints"][bones[n]["head"]], skeleton["joints"][bones[n]["tail"]])
                       for n in self.names}
        self.weights = np.zeros((count, len(self.names)), np.float32)
        for index, name in enumerate(self.names):
            for vertex, weight in table.get(name, []):
                self.weights[vertex, index] = weight
        self.weights /= np.maximum(self.weights.sum(axis=1, keepdims=True), 1e-6)

    def posed(self, body, pose):
        """Turn and shift of every bone, and a point's place in the pose."""
        at = {n: (body[head].mean(axis=0), body[tail].mean(axis=0)) for n, (head, tail) in self.joints.items()}

        def towards(name, until, value, side):
            if isinstance(value, list):
                value = value[0 if side == "R" else 1]
            wanted = np.array(value, float) * ([1, 1, 1] if side == "R" else [-1, 1, 1])
            return at[until][0] - at[name][0], wanted

        aims, turns = {}, {"spine05": turning([-1, 0, 0], pose["lean"]), "neck01": turning([-1, 0, 0], pose["nod"])}
        for side in "LR":
            aims["upperarm01." + side] = towards("upperarm01." + side, "lowerarm01." + side, pose["arm"], side)
            aims["lowerarm01." + side] = towards("lowerarm01." + side, "wrist." + side, pose["hand"], side)
            aims["upperleg01." + side] = towards("upperleg01." + side, "lowerleg01." + side, pose["thigh"], side)
            aims["lowerleg01." + side] = towards("lowerleg01." + side, "foot." + side, pose["shin"], side)
            aims["foot." + side] = (np.array([0.0, 1.0, 0.0]), np.array([0.25 if side == "R" else -0.25, 1.0, 0.0]))
            lift = pose["arm"][0 if side == "R" else 1] if isinstance(pose["arm"], list) else pose["arm"]
            if lift[2] > 0:  # the shoulder rises with the arm
                turns["clavicle." + side] = turning([0, -1 if side == "R" else 1, 0], 24 * lift[2])
        rotation, shift = {}, {}
        for name in self.names:
            up = self.parent[name]
            whole = rotation[up] if up else np.eye(3)
            head = at[name][0]
            place = whole @ head + shift[up] if up else head
            if name in turns:
                whole = turns[name] @ whole
            if name in aims:
                along, wanted = aims[name]
                whole = turning_onto(whole @ along, wanted) @ whole
            rotation[name], shift[name] = whole, place - whole @ head
        return (np.stack([rotation[n] for n in self.names]), np.stack([shift[n] for n in self.names]),
                {n: rotation[n] @ at[n][0] + shift[n] for n in self.names})


def skinned(points, weights, rotation, shift):
    turned = np.einsum("vb,bij->vij", weights, rotation)
    return np.einsum("vij,vj->vi", turned, points) + weights @ shift


def grey(path, size=1024):
    image = Image.open(path).convert("RGBA").resize((size, size), Image.BOX)
    pixels = np.asarray(image).astype(np.float32) / 255.0
    return pixels[:, :, :3] @ np.array([0.30, 0.59, 0.11], np.float32), pixels[:, :, 3]


def picture_of(directory, ending="diffuse.png"):
    return next(iter(sorted(directory.glob("*" + ending))), None)


class Person:
    def __init__(self, spec, rig, base, body_uv, body_faces):
        race, age, sex, build, suit, hair, sleeves, hat = spec
        body = base.copy()
        add_target(body, TARGETS, f"macrodetails/{race}-{sex}-{age}", 1.0)
        add_target(body, TARGETS, f"macrodetails/universal-{sex}-{age}-averagemuscle-{build}weight", 0.8 if build == "max" else 1.0)
        self.body = to_game(body)
        self.weights = rig.weights
        used = np.unique([c[0] for f in body_faces for c in f])
        self.floor = self.body[used, 2].min()
        self.top = self.body[used, 2].max()
        tall = self.top - self.floor
        clothes = Fitted(PACK / "clothes" / suit)
        self.layers = []

        hidden = np.zeros(len(base), bool)
        hidden[clothes.hides] = True
        faces = [f for f in body_faces if not all(hidden[c[0]] for c in f)]
        bone = np.array(rig.names)[rig.weights.argmax(axis=1)]
        arm = np.array([n.startswith(("lowerarm", "upperarm", "shoulder01")) for n in bone])
        head_top = self.top - 0.105
        skull = np.array([n in ("head", "neck03") or "temporalis" in n or "oculi" in n for n in bone])
        skull &= self.body[:, 2] > head_top - 0.02
        first = np.array([f[0][0] for f in faces])
        kind = np.full(len(faces), SKIN)
        if sleeves:
            kind[arm[first]] = TOP
        # A smooth bodyless garment: the skin itself, a little further out.
        puff = np.zeros(len(base))
        if sleeves:
            puff[arm] = 0.010
        place = self.body + self.outward(self.body, body_faces) * puff[:, None]
        light, _ = grey(picture_of(PACK / "skins" / f"{'young' if age == 'young' else 'old'}_{race}_{sex}", ".png"))
        self.layers.append((place, rig.weights, faces, body_uv, kind, self.even(light), None, False))
        if hat:
            over = self.body + self.outward(self.body, body_faces) * 0.017
            cap = [f for f in body_faces if all(skull[c[0]] for c in f)
                   and np.mean([self.body[c[0], 2] for c in f]) > head_top + 0.030]
            self.layers.append((over, rig.weights, cap, body_uv, np.full(len(cap), HAIR), None, None, False))

        def fitted(garment):
            place = to_game(garment.on(body))
            weights = np.einsum("ij,ijk->ik", garment.weights, rig.weights[garment.near])
            return place, weights / np.maximum(weights.sum(axis=1, keepdims=True), 1e-6)

        place, weights = fitted(clothes)
        kind = self.top_or_trousers(clothes.faces, place, self.floor + tall * 0.53)
        directory = PACK / "clothes" / suit
        light, alpha = grey(picture_of(directory))
        # Of a top only its folds: no print or club badge of someone else.
        folds = picture_of(directory, "ao.png")
        folds = grey(folds)[0] if folds else np.ones_like(light)
        self.layers.append((place, weights, clothes.faces, clothes.uvs, kind,
                            (0.35 + 0.65 * folds, self.even(light) * folds), None, False))
        shoes = Fitted(PACK / "clothes" / "shoes01")
        place, weights = fitted(shoes)
        self.layers.append((place, weights, shoes.faces, shoes.uvs, np.full(len(shoes.faces), TROUSERS), None, None, False))
        if not (hat and hair.startswith("short")):
            locks = Fitted(PACK / "hair" / hair)
            place, weights = fitted(locks)
            directory = PACK / "hair" / hair
            light, alpha = grey(picture_of(directory))
            self.layers.append((place, weights, locks.faces, locks.uvs, np.full(len(locks.faces), HAIR),
                                self.even(light, alpha), alpha, hat))
        eyes = Fitted(PACK / "eyes" / "low-poly")
        place, weights = fitted(eyes)
        self.layers.append((place, weights, eyes.faces, eyes.uvs, np.full(len(eyes.faces), HAIR), None, None, False))
        self.head_top = head_top

    @staticmethod
    def even(light, alpha=None):
        seen = light[alpha > 0.5] if alpha is not None else light[light > 0.12]
        return np.clip(light / max(np.median(seen), 0.05), 0.25, 1.6)

    @staticmethod
    def outward(points, faces):
        corner = np.array([[c[0] for c in f] for f in faces])
        flat = np.cross(points[corner[:, 1]] - points[corner[:, 0]], points[corner[:, 2]] - points[corner[:, 0]])
        out = np.zeros_like(points)
        for i in range(3):
            np.add.at(out, corner[:, i], flat)
        return out / np.maximum(np.linalg.norm(out, axis=1, keepdims=True), 1e-9)

    @staticmethod
    def top_or_trousers(faces, place, waist):
        """Pieces of cloth sewn apart are told apart by how high they hang."""
        corner = np.array([[c[0] for c in f] for f in faces])
        piece = np.arange(len(place))
        while True:
            lowest = piece[corner].min(axis=1)
            before = piece.copy()
            for i in range(3):
                np.minimum.at(piece, corner[:, i], lowest)
            piece = piece[piece]
            if (piece == before).all():
                break
        height = np.zeros(len(place))
        for one in np.unique(piece):
            hangs = place[piece == one, 2]
            # One piece from the shoulders to the shins changes at the waist.
            whole = hangs.max() > waist * 1.25 and hangs.min() < waist * 0.6
            height[piece == one] = hangs if whole else hangs.mean()
        return np.where(height[corner[:, 0]] > waist, TOP, TROUSERS)


def scarf_faces(left, right):
    """A scarf held up between two hands, hanging a little in the middle."""
    steps = 24
    t = np.linspace(-0.12, 1.12, steps)
    line = left + (right - left) * t[:, None]
    line[:, 2] -= 0.09 * (1 - (2 * t - 1) ** 2).clip(0) - 0.02
    points = np.concatenate([line + [0, 0.02, 0.085], line + [0, 0.03, -0.085]])
    faces = [((i, i), (i + 1, i + 1), (i + steps, i + steps)) for i in range(steps - 1)]
    faces += [((i + 1, i + 1), (i + steps + 1, i + steps + 1), (i + steps, i + steps)) for i in range(steps - 1)]
    return points, faces


def neck_scarf(centre, size):
    """Wound round the neck, both ends hanging down in front."""
    around, over = 20, 8
    a, b = np.meshgrid(np.linspace(0, 2 * np.pi, around), np.linspace(0, 2 * np.pi, over), indexing="ij")
    ring = np.stack([(0.082 + 0.030 * np.cos(b)) * np.sin(a), (0.085 + 0.030 * np.cos(b)) * np.cos(a) + 0.012,
                     0.036 * np.sin(b) - 0.030 * np.cos(a)], axis=-1).reshape(-1, 3)
    faces = []
    for i in range(around - 1):
        for j in range(over - 1):
            p = [i * over + j, (i + 1) * over + j, (i + 1) * over + j + 1, i * over + j + 1]
            faces += [((p[0],) * 2, (p[1],) * 2, (p[2],) * 2), ((p[0],) * 2, (p[2],) * 2, (p[3],) * 2)]
    points = [ring]
    for x in (0.045, -0.050):
        first = sum(len(p) for p in points)
        rows = 8
        t = np.linspace(0, 1, rows)
        middle = np.stack([x * (1 + 0.5 * t), 0.122 + 0.030 * np.sin(t * 2.6), -0.03 - 0.33 * t], axis=1)
        points += [middle - [0.038, 0, 0], middle + [0.038, 0, 0]]
        for i in range(rows - 1):
            p = [first + i, first + i + 1, first + rows + i + 1, first + rows + i]
            faces += [((p[0],) * 2, (p[1],) * 2, (p[2],) * 2), ((p[0],) * 2, (p[2],) * 2, (p[3],) * 2)]
    return np.concatenate(points) * size + centre, faces


def surface(points, faces, uvs, kind, light, alpha, seed):
    """Points spread evenly over the triangles, with what is painted there."""
    corner = np.array([[c[0] for c in f] for f in faces])
    a, b, c = (points[corner[:, i]] for i in range(3))
    flat = np.cross(b - a, c - a)
    area = np.linalg.norm(flat, axis=1) / 2
    normal = np.zeros_like(points)
    for i in range(3):
        np.add.at(normal, corner[:, i], flat)
    many = np.maximum(np.ceil(area / SPACING ** 2 * 1.6), 1).astype(int)
    of = np.repeat(np.arange(len(faces)), many)
    nth = np.arange(len(of)) - np.repeat(np.cumsum(many) - many, many)
    # An even sequence over each triangle.
    u, v = (0.5 + nth * 0.7548776662) % 1.0, (0.5 + nth * 0.5698402910) % 1.0
    over = u + v > 1
    u[over], v[over] = 1 - u[over], 1 - v[over]
    share = np.stack([1 - u - v, u, v], axis=1)
    spots = np.einsum("ij,ijk->ik", share, points[corner[of]])
    out = np.einsum("ij,ijk->ik", share, normal[corner[of]])
    out /= np.maximum(np.linalg.norm(out, axis=1, keepdims=True), 1e-9)
    shade = np.ones(len(of), np.float32)
    keep = np.ones(len(of), bool)
    if light is not None:
        coords = np.array([[c[1] for c in f] for f in faces])
        uv = np.einsum("ij,ijk->ik", share, uvs[coords[of]])
        size = (light[0] if isinstance(light, tuple) else light).shape[0]
        col = np.clip((uv[:, 0] % 1.0) * size, 0, size - 1).astype(int)
        row = np.clip((1.0 - uv[:, 1] % 1.0) * size, 0, size - 1).astype(int)
        if isinstance(light, tuple):
            shade = np.where(kind[of] == TOP, light[0][row, col], light[1][row, col])
        else:
            shade = light[row, col]
        if alpha is not None:
            keep = alpha[row, col] > 0.4
    return spots[keep], out[keep], kind[of][keep], shade[keep]


def openness(spots, out):
    """How much of the sky each point sees past the others."""
    cell = 0.014
    seen, whole = np.zeros(len(spots)), np.zeros(len(spots))
    for index in range(22):
        up = (index + 0.5) / 22
        angle = index * 2.399963
        flat = np.sqrt(1 - up * up)
        way = np.array([flat * np.cos(angle), flat * np.sin(angle), up])
        side = np.cross(way, [0.3, 0.5, 0.1])
        side /= np.linalg.norm(side)
        other = np.cross(way, side)
        x = ((spots @ side + 2.0) / cell).astype(int)
        y = ((spots @ other + 2.0) / cell).astype(int)
        depth = spots @ way
        nearest = np.full(int(4.0 / cell + 2) ** 2, -9.0)
        key = x * int(4.0 / cell + 2) + y
        np.maximum.at(nearest, key, depth)
        facing = np.abs(out @ way) * 0.6 + 0.4
        seen += facing * (depth > nearest[key] - 0.030)
        whole += facing
    return seen / whole


def picture(spots, out, kind, shade, side):
    """What a viewer SIDES[side] degrees to the right sees, still enlarged."""
    angle = np.radians(side)
    towards = np.array([np.sin(angle), np.cos(angle), 0.0])
    right = np.array([-np.cos(angle), np.sin(angle), 0.0])
    width, height = TILE[0] * FINE, TILE[1] * FINE
    step = TALL / height
    depth = spots @ towards
    x = np.floor((spots @ right + WIDE / 2) / step).astype(int)
    y = np.floor((TALL - BELOW - spots[:, 2] + depth * LOOK_DOWN) / step).astype(int)
    inside = (x >= 0) & (x < width) & (y >= 0) & (y < height)
    chosen = np.where(inside)[0]
    key = y[chosen] * width + x[chosen]
    order = np.lexsort((depth[chosen], key))
    last = np.append(key[order][1:] != key[order][:-1], True)
    winner, at = chosen[order[last]], key[order[last]]
    layers = np.zeros((width * height, 9), np.float32)  # five parts, cover, normal, shade
    facing = out[winner]
    turned = np.where((facing @ (towards + [0, 0, LOOK_DOWN]))[:, None] < 0, -facing, facing)
    layers[at, kind[winner]] = 1.0
    layers[at, 5] = 1.0
    layers[at, 6] = turned @ right
    layers[at, 7] = turned[:, 2]
    layers[at, 8] = shade[winner]
    layers = layers.reshape(height, width, 9)
    # Pinholes between points take what lies around them.
    hole = layers[:, :, 5] == 0
    around = sum(np.roll(layers, s, (0, 1)) for s in ((0, 1), (0, -1), (1, 0), (-1, 0)))
    count = around[:, :, 5]
    fill = hole & (count >= 3)
    layers[fill] = around[fill] / count[fill][:, None]
    small = layers.reshape(TILE[1], FINE, TILE[0], FINE, 9).mean(axis=(1, 3))
    cover = small[:, :, 5:6]
    shape = np.concatenate([small[:, :, 6:9], cover], axis=2)
    # Normal and shade go on past the outline, so that edges stay clean.
    grown = shape.copy()
    for _ in range(12):
        grown = grown + 0.25 * sum(np.roll(grown, s, (0, 1)) for s in ((0, 1), (0, -1), (1, 0), (-1, 0))) * 0.2
    flat = np.where(cover > 0.02, shape[:, :, :3] / np.maximum(cover, 1e-6),
                    grown[:, :, :3] / np.maximum(grown[:, :, 3:4], 1e-6))
    flat = np.where(grown[:, :, 3:4] > 1e-5, flat, [0.0, 0.3, 0.6])
    parts = np.concatenate([small[:, :, [TOP, SKIN, HAIR]], cover], axis=2)
    look = np.concatenate([flat[:, :, :2] * 0.5 + 0.5, np.clip(flat[:, :, 2:3] / 1.5, 0, 1), small[:, :, SCARF:SCARF + 1]], axis=2)
    return parts, look


def bake(who):
    base, body_uv, body_faces = read_obj(BASE, "body")
    rig = Rig(len(base))
    person = Person(PEOPLE[who], rig, base, body_uv, body_faces)
    tiles = []
    for number, pose in enumerate(POSES):
        rotation, shift, joints = rig.posed(person.body, pose)
        hips = (joints["upperleg01.L"] + joints["upperleg01.R"]) / 2
        if pose["seated"]:
            origin = hips - [0, 0, 0.095]
        else:
            feet = min(joints["foot.L"][2], joints["foot.R"][2]) - 0.075
            origin = np.array([hips[0], hips[1] - 0.05, feet + SEAT])
        gathered = []
        for index, (points, weights, faces, uvs, kind, light, alpha, under_hat) in enumerate(person.layers):
            if under_hat:  # long hair below the hat only
                faces = [f for f in faces if np.mean([points[c[0], 2] for c in f]) < person.head_top + 0.02]
                kind = kind[:len(faces)]
            gathered.append(surface(skinned(points, weights, rotation, shift) - origin, faces, uvs, kind, light, alpha, index))
        extra = []
        if pose.get("scarf"):
            reach = {s: joints["wrist." + s] - origin + [0, 0.03, 0.07] for s in "LR"}
            extra.append(scarf_faces(reach["L"], reach["R"]))
        elif who % 2 == 0:
            extra.append(neck_scarf(joints["neck01"] - origin + [0, 0.012, 0.035], 1.0))
        for points, faces in extra:
            gathered.append(surface(points, faces, None, np.full(len(faces), SCARF), None, None, 99))
        spots, out, kind, shade = (np.concatenate([g[i] for g in gathered]) for i in range(4))
        shade = shade * (0.16 + 0.84 * openness(spots, out))
        tiles.append([picture(spots, out, kind, shade, side) for side in SIDES])
    print("person", who, flush=True)
    return tiles


def main():
    with Pool(WORKERS) as pool:
        people = pool.map(bake, range(len(PEOPLE)), chunksize=1)
    size = (len(POSES) * TILE[1], len(PEOPLE) * len(SIDES) * TILE[0], 4)
    sheets = np.zeros(size), np.zeros(size)
    for who, poses in enumerate(people):
        for row, sides in enumerate(poses):
            for side, tiles in enumerate(sides):
                left = (who * len(SIDES) + side) * TILE[0]
                for sheet, tile in zip(sheets, tiles):
                    sheet[row * TILE[1]:(row + 1) * TILE[1], left:left + TILE[0]] = tile
    OUT.mkdir(parents=True, exist_ok=True)
    for name, sheet in zip(("crowd_parts.png", "crowd_shape.png"), sheets):
        Image.fromarray((np.clip(sheet, 0, 1) * 255 + 0.5).astype(np.uint8), "RGBA").save(OUT / name, optimize=True)


if __name__ == "__main__":
    main()
