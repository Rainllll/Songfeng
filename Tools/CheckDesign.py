"""Sanity checks for both passes, the shared economy and data-driven waves. Python 3.10+."""
from __future__ import annotations
from pathlib import Path
import json
import math
import sys

ROOT = Path(__file__).resolve().parents[1] / "Content" / "Design"


def require(ok, message):
    if not ok:
        raise ValueError(message)


def label(obj, key="name"):
    require(isinstance(obj[key], str) and obj[key].strip(), f"empty string in {key}")
    return obj[key]


def numbers(obj, **limits):
    for key, (low, high, *flags) in limits.items():
        value = obj[key]
        types = (int,) if flags else (int, float)
        require(type(value) in types and low <= value <= high,
                f"{key}={value!r} outside {low}..{high}" + (" (integer)" if flags else ""))


def records(obj, key, count=0, minimum=1):
    result = obj[key]
    require(isinstance(result, list) and len(result) >= minimum and (not count or len(result) == count),
            f"{key} needs " + (f"exactly {count}" if count else f"at least {minimum}") + " entries")
    require(all(isinstance(row, dict) for row in result), f"{key} accepts objects only")
    return result


def points(data, key, count=None):
    values = data[key]
    require(isinstance(values, list) and len(values) >= 2, f"{key} must be an array of points")
    if count:
        require(len(values) == count, f"{key} expects {count} points")
    for i, row in enumerate(values):
        require(type(row) is list and len(row) == 2, f"{key}[{i}] must be [x,y]")
        require(all(type(x) in (int, float) and math.isfinite(x) for x in row), f"{key}[{i}] must be numeric")
        require(abs(row[0]) <= 1800 and abs(row[1]) <= 1000, f"{key}[{i}] is outside the board")
        if i:
            require(math.dist(row, values[i-1]) >= 20, f"{key}[{i}] is a duplicate")
    return values


def geometry(point, road, radius):
    # Compute the part of each line segment lying inside the tower's circle.
    distance, length = math.inf, 0.
    for a, b in zip(road, road[1:]):
        segment = math.dist(a, b)
        dx, dy = [(v-u) / segment for u, v in zip(a, b)]
        proj = (point[0]-a[0])*dx + (point[1]-a[1])*dy
        clipped = min(max(0., proj), segment)
        distance = min(distance, math.dist(point, (a[0]+dx*clipped,a[1]+dy*clipped)))
        radicand = radius**2 - math.dist(point, a)**2 + proj**2
        if radicand > 0:
            along = math.sqrt(radicand)
            length += max(0., min(segment,proj+along)-max(0.,proj-along))
    return distance, length


def validate(data):
    numbers(data, version=(1,9999,True), coins=(60,3000,True), hearts=(1,50,True),
            skillCooldown=(2,90), meteorRadius=(100,600), meteorDamage=(50,2000),
            chillSeconds=(.25,5), shatterBonus=(0,2))
    road = points(data, "road")
    south = points(data, "southRoad") if "southRoad" in data else []
    if south:
        require(south[-1] in road[1:-1] and south[0] != road[0], "south road must merge before the gate")
        require(all(p not in road for p in south[:-1]), "south path already merged")
    pads = points(data, "pads", 10)
    towers = records(data, "towers", 5)
    for t in towers:
        label(t)
        label(t, "role")
        numbers(t,cost=(10,500,True),up=(10,500,True),master=(10,500,True),
                damage=(1,400),reload=(.15,4),range=(150,900))
    require(min(t["cost"] for t in towers) <= data["coins"], "No affordable starting tower")
    for i,p in enumerate(pads):
        require(all(math.dist(p,q) >= 230 for q in pads[:i]), f"overlapping pad {i+1}")
        for t in towers:
            minimum, distance = geometry(p, road, t["range"])
            if south:
                alt, span = geometry(p, south, t["range"])
                minimum, distance = min(minimum, alt), distance + span
            require(minimum >= 183, f"pad {i+1} intrudes on the road")
            require(distance > 0, f"nothing in range of {t['name']} on pad {i+1}")
    enemies = records(data, "enemies", 4)
    for e in enemies:
        label(e)
        numbers(e,health=(1,20000),speed=(35,580),armor=(0,.95),gold=(0,200,True),loss=(1,50,True))
    require(enemies[3]["loss"] >= data["hearts"], "boss warning disagrees with gate damage")
    waves = records(data, "waves", 5)
    units = ""
    potential = data["coins"]
    for i, wave in enumerate(waves):
        label(wave,"title")
        label(wave,"tip")
        army=label(wave,"units")
        require(len(army) <= 80 and set(army) <= set("0123"), f"invalid army in wave {i+1}")
        entries = wave.get("entries", "")
        if south:
            require(isinstance(entries, str) and len(entries) == len(army) and set(entries) == set("NS"),
                    f"wave {i+1} needs one N/S per unit and both bridges")
        else:
            require(not entries, f"unexpected bridge markers in wave {i+1}")
        require(army.count("3") == int(i == 4), "exactly one giant belongs in wave 5")
        numbers(wave,gap=(.25,3),scale=(.2,10),bonus=(0,500,True))
        units += army
        potential += sum(enemies[int(k)]["gold"] for k in army) + wave["bonus"]
    require(set(units) == set("0123"), "unused enemy type")
    if south:
        path = south + road[road.index(south[-1])+1:]
        print(f"FROST_DESIGN south={sum(math.dist(a,b) for a,b in zip(path,path[1:]))/100:.1f}m")
    print(f"PINE_DESIGN PASS waves={len(waves)} units={len(units)} pads={len(pads)}"
          f" road={sum(math.dist(a,b) for a,b in zip(road,road[1:]))/100:.1f}m"
          f" available_gold={potential}")


if __name__ == "__main__":
    try:
        source = ROOT / "Pass.json"
        base = json.loads(source.read_text(encoding="utf-8-sig"))
        for source in (list(map(Path, sys.argv[1:])) or [source, ROOT / "Frostford.json"]):
            spec = json.loads(source.read_text(encoding="utf-8-sig"))
            if "southRoad" in spec or source.name == "Frostford.json":
                require(set(spec) == {"version","coins","hearts","road","southRoad","pads","waves"},
                        "missing chapter data or unexpected override of shared settings")
                require(spec["version"] != base["version"], "checkpoints require a distinct chapter version")
                spec = base | spec
            validate(spec)
    except (KeyError, ValueError, TypeError, OSError) as exc:
        raise SystemExit(f"PINE_DESIGN FAIL {source} — {exc}")
