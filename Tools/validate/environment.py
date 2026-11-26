"""Static environment checks on factory_layout.recipe() (docs/06 acceptance, docs/09 static checks).

- Floating props: every prop must be connected to the ground (hall slab or yard) through a chain of
  touching/overlapping bounds. Movers are checked in their rest pose (t=0), where they sit at their pivot.
- Z-fighting: two same-facing box faces on the same plane whose areas overlap.
- Duplicates: identical geometry emitted twice.
- Signs: every text sign must sit on the face of a prop.

Pure Python (no Unreal). Usage: python Tools/validate/environment.py  -> exit 1 on any finding.
"""
import math
import os
import sys
from collections import defaultdict

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
from factory_layout import MOTIONS, recipe  # noqa: E402

CONTACT_CM = 1.0      # gaps up to this count as touching (a weld, a bolt, a bracket we do not model)
PLANE_CM = 0.05       # same-facing faces closer than this share a depth-buffer plane
OVERLAP_CM2 = 1.0     # ignore face overlaps smaller than this
SIGN_CM = 3.0         # a sign's text may float this far in front of its board
GROUND = {"hall_slab", "yard", "verge", "grounds", "out_land"}
UNSUPPORTED_BY_DESIGN = {"Rain"}   # rain streaks are particles


def axes(rotation):
    """World-space unit axes of a UE FRotator(pitch, yaw, roll), as FRotationMatrix builds them."""
    pitch, yaw, roll = (math.radians(a) for a in rotation)
    sp, cp, sy, cy, sr, cr = math.sin(pitch), math.cos(pitch), math.sin(yaw), math.cos(yaw), math.sin(roll), math.cos(roll)
    return ((cp * cy, cp * sy, sp),
            (sr * sp * cy - cr * sy, sr * sp * sy + cr * cy, -sr * cp),
            (-(cr * sp * cy + sr * sy), cy * sr - cr * sp * sy, cr * cp))


class Prop:
    def __init__(self, index, name, material, mesh, motion, pos, size, rotation):
        self.index, self.name, self.material, self.mesh, self.motion = index, name, material, mesh, motion
        pivot = MOTIONS[motion][0] if motion else (0, 0, 0)
        self.centre = tuple(p + q for p, q in zip(pos, pivot))
        self.half = tuple(s / 2 for s in size)
        self.rotation = rotation
        frame = axes(rotation)
        extent = tuple(sum(abs(frame[i][j]) * self.half[i] for i in range(3)) for j in range(3))
        self.lo = tuple(c - e for c, e in zip(self.centre, extent))
        self.hi = tuple(c + e for c, e in zip(self.centre, extent))
        # Flat faces only exist on unrotated (or quarter-turn yaw) cubes; cylinder caps on unrotated cylinders.
        quarter = all(abs(a) < 1e-6 for a in (rotation[0], rotation[2])) and abs(rotation[1] % 90) < 1e-6
        self.flat_axes = (0, 1, 2) if mesh == "Cube" and quarter else (2,) if mesh == "Cylinder" and quarter else ()

    def label(self):
        c = ", ".join(f"{v:.0f}" for v in self.centre)
        return f"{self.name} ({self.material}{', ' + self.motion if self.motion else ''}) at ({c})"


def build(batches):
    props = []
    for (name, material, mesh, motion), items in batches.items():
        for pos, size, rotation in items:
            props.append(Prop(len(props), name, material, mesh, motion, pos, size, rotation))
    return props


def load():
    batches, signs, _ = recipe()
    return build(batches), signs


def touching(a, b, gap):
    return all(a.lo[k] - gap <= b.hi[k] and b.lo[k] - gap <= a.hi[k] for k in range(3))


def floating(props):
    order = sorted(props, key=lambda p: p.lo[0])
    parent = list(range(len(props)))

    def find(i):
        while parent[i] != i:
            parent[i] = parent[parent[i]]
            i = parent[i]
        return i
    # Sweep along x: only props whose x ranges meet can touch.
    active = []
    for p in order:
        active = [q for q in active if q.hi[0] + CONTACT_CM >= p.lo[0]]
        for q in active:
            if touching(p, q, CONTACT_CM):
                parent[find(p.index)] = find(q.index)
        active.append(p)
    grounded = {find(p.index) for p in props if p.name in GROUND}
    groups = defaultdict(list)
    for p in props:
        if find(p.index) not in grounded and p.motion not in UNSUPPORTED_BY_DESIGN:
            groups[find(p.index)].append(p)
    findings = []
    for members in groups.values():
        lowest = min(members, key=lambda p: p.lo[2])
        names = sorted({p.name for p in members})
        findings.append(f"floating: {len(members)} prop(s) [{', '.join(names)}], lowest {lowest.label()} "
                        f"bottom z={lowest.lo[2]:.1f}")
    return findings


def buried(props, point, a, b):
    """True when a point just outside a shared face lies inside a third solid (the face cannot be seen)."""
    return any(p is not a and p is not b and all(p.lo[k] < point[k] < p.hi[k] for k in range(3)) for p in props)


def z_fighting(props):
    # Bucket faces by (axis, facing, plane); compare only faces in the same or adjacent plane bucket.
    # Same-material pairs shade identically, so they cannot flicker; faces pressed into a solid are hidden.
    faces = defaultdict(list)
    for p in props:
        for axis in p.flat_axes:
            for facing in (-1, 1):
                plane = p.centre[axis] + facing * (p.hi[axis] - p.centre[axis])
                faces[axis, facing, round(plane / PLANE_CM)].append((plane, p))
    findings, seen = [], set()
    for (axis, facing, key), here in faces.items():
        candidates = here + faces.get((axis, facing, key + 1), [])
        u, v = [k for k in range(3) if k != axis]
        for i, (plane_a, a) in enumerate(here):
            for plane_b, b in candidates[i + 1:]:
                if a is b or a.material == b.material or abs(plane_a - plane_b) >= PLANE_CM or (a.index, b.index) in seen:
                    continue
                du = min(a.hi[u], b.hi[u]) - max(a.lo[u], b.lo[u])
                dv = min(a.hi[v], b.hi[v]) - max(a.lo[v], b.lo[v])
                if du > 0 and dv > 0 and du * dv >= OVERLAP_CM2:
                    probe = [0.0, 0.0, 0.0]
                    probe[axis] = plane_a + facing * 0.5
                    probe[u] = (min(a.hi[u], b.hi[u]) + max(a.lo[u], b.lo[u])) / 2
                    probe[v] = (min(a.hi[v], b.hi[v]) + max(a.lo[v], b.lo[v])) / 2
                    if buried(props, probe, a, b):
                        continue
                    seen.add((a.index, b.index))
                    side = "-+"[facing > 0] + "xyz"[axis]
                    findings.append(f"z-fighting: {a.label()} and {b.label()} share the {side} face "
                                    f"plane {plane_a:.2f} over {du * dv:.0f} cm2")
    return findings


def duplicates(props):
    seen, findings = {}, []
    for p in props:
        key = (p.mesh, p.motion, tuple(round(v, 3) for v in p.centre + p.half + tuple(p.rotation)))
        if key in seen:
            findings.append(f"duplicate: {p.label()} repeats {seen[key].label()}")
        else:
            seen[key] = p
    return findings


def unmounted_signs(props, signs):
    findings = []
    for text, pos, _, _ in signs:
        if not any(all(p.lo[k] - SIGN_CM <= pos[k] <= p.hi[k] + SIGN_CM for k in range(3)) for p in props):
            findings.append(f"sign: '{text}' at {pos} is not on any prop")
    return findings


def check(props, signs):
    return floating(props) + z_fighting(props) + duplicates(props) + unmounted_signs(props, signs)


def self_test():
    """Each check must catch a planted fault, so a clean report means something."""
    ground = {("hall_slab", "concrete", "Cube", ""): [((0, 0, -134), (2000, 2000, 18), (0, 0, 0))]}
    cases = {
        "floating": {("crate", "wood", "Cube", ""): [((0, 0, 50), (40, 40, 40), (0, 0, 0))]},
        "z-fighting": {("plate", "steel", "Cube", ""): [((0, 0, -120), (100, 100, 10), (0, 0, 0))],
                       ("decal", "hazard", "Cube", ""): [((20, 0, -120), (60, 60, 10), (0, 0, 0))]},
        "duplicate": {("crate", "wood", "Cube", ""): [((0, 0, -105), (40, 40, 40), (0, 0, 0))] * 2},
    }
    failures = []
    for kind, extra in cases.items():
        found = check(build({**ground, **extra}), [])
        if not any(line.startswith(kind) for line in found):
            failures.append(kind)
    if not check(build(ground), [("LOST", (0, 0, 400), -90, 10)]):
        failures.append("sign")
    if check(build(ground), []):
        failures.append("clean ground reported a finding")
    return failures


def main():
    broken = self_test()
    if broken:
        print(f"ROBOCELL_ENV_VALIDATE pass=0 self_test_failed={','.join(broken)}")
        return 1
    props, signs = load()
    findings = check(props, signs)
    for line in findings:
        print(line)
    print(f"ROBOCELL_ENV_VALIDATE pass={int(not findings)} props={len(props)} signs={len(signs)} findings={len(findings)}")
    return 1 if findings else 0


if __name__ == "__main__":
    sys.exit(main())
