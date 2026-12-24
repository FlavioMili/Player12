"""Reads the CC0 meshes of MakeHuman for the scripts that bake match models."""
import numpy as np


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


def add_target(points, targets, name, weight):
    path = targets / (name + ".target")
    if not path.exists():
        raise SystemExit(f"missing target {path}")
    for line in path.read_text(errors="replace").splitlines():
        word = line.split()
        if len(word) == 4 and not line.startswith("#"):
            points[int(word[0])] += weight * np.array([float(v) for v in word[1:]])


class Fitted:
    """A MakeHuman garment (clothes, hair, brow, lash) that follows the body."""

    def __init__(self, directory):
        proxy = next(directory.glob("*.mhclo"))
        self.scales, rows, reading = {}, [], None
        self.hides = []  # body vertices that lie under it
        for line in proxy.read_text(errors="replace").splitlines():
            word = line.split()
            if not word or word[0].startswith("#"):
                continue
            if word[0] in ("x_scale", "y_scale", "z_scale"):
                self.scales[word[0][0]] = (int(word[1]), int(word[2]), float(word[3]))
            elif word[0] in ("verts", "delete_verts"):
                reading = word[0]
            elif reading == "verts" and word[0].lstrip("-").isdigit():
                if len(word) == 1:
                    rows.append([int(word[0])] * 3 + [1.0, 0.0, 0.0, 0.0, 0.0, 0.0])
                else:
                    rows.append([int(v) for v in word[:3]] + [float(v) for v in word[3:9]])
            elif reading == "delete_verts" and word[0].isdigit():
                numbers = line.replace("-", " - ").split()
                at = 0
                while at < len(numbers):
                    first = last = int(numbers[at])
                    if at + 2 < len(numbers) and numbers[at + 1] == "-":
                        last = int(numbers[at + 2])
                        at += 2
                    self.hides += range(first, last + 1)
                    at += 1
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
