"""Turns a drawing on the character into structured JSON the agent can match against the closet.

The app sends each stroke's color and its points, measured against the character's box on
screen: x 0..1 left to right, y 0..1 head to feet (values outside = outside the character).
From that this module works out, without any AI:

* which body regions each stroke covers (head, torso, upper arm, forearm, hips, thigh, ...),
* what garment the strokes describe (top, bottom, headwear, shoes, gloves),
* its colors, and a pattern: several straight, parallel strokes of one color = stripes,
  several dots = dotted,
* sleeve length (none = tank top, short, three-quarter, long) from how far down the arm
  the top's strokes go, leg length (shorts, capri, long) and rise (low, mid, high) from the
  bottom's strokes.

The body map assumes a T-pose seen from the front (Reset Camera gives that view).
"""

from __future__ import annotations

import math
from collections import defaultdict
from typing import Literal

from pydantic import BaseModel, Field

# ---- Input --------------------------------------------------------------------------------

class SketchStrokeIn(BaseModel):
    color: str = Field(description="hex color, e.g. #30A46C")
    color_name: str | None = Field(default=None, description="the palette name, e.g. green")
    # [x, y] measured against the character's box (see the module docstring)
    points: list[tuple[float, float]] = Field(min_length=1, max_length=2000)


# ---- Output (what the agent reads) ------------------------------------------------------------

class Box(BaseModel):
    x: float
    y: float
    width: float
    height: float


class SketchStroke(BaseModel):
    color: str
    regions: list[str] = Field(description="body regions touched, most covered first")
    box: Box
    shape: Literal["dot", "line", "curve", "scribble"]
    direction: Literal["horizontal", "vertical", "diagonal", "none"]


class SketchGarment(BaseModel):
    category: Literal["Tops", "Bottoms", "Hats", "Shoes", "Accessories"]
    main_color: str
    colors: list[str] = Field(description="every color used on it, most ink first")
    pattern: Literal["solid", "striped", "dotted"]
    pattern_color: str | None
    pattern_direction: Literal["horizontal", "vertical", "diagonal"] | None
    sleeve_length: Literal["none", "short", "three_quarter", "long"] | None = Field(
        description="tops only; none = sleeveless / tank top")
    leg_length: Literal["shorts", "capri", "long"] | None = Field(description="bottoms only")
    rise: Literal["low", "mid", "high"] | None = Field(description="bottoms only: where the waistband sits")
    regions: list[str]
    box: Box


class SketchDescription(BaseModel):
    garments: list[SketchGarment]
    strokes: list[SketchStroke]
    summary: str


# ---- Colors -------------------------------------------------------------------------------

PALETTE = {
    "red": "#E5484D", "orange": "#F2994A", "yellow": "#F5D90A", "green": "#30A46C",
    "light blue": "#7CC4FA", "blue": "#3E63DD", "purple": "#8E4EC6", "pink": "#E93D82",
    "brown": "#8B5A2B", "black": "#111111", "white": "#F5F5F5", "gray": "#8B8D98",
}


def _rgb(hex_color: str) -> tuple[int, int, int]:
    value = hex_color.lstrip("#")[-6:]
    try:
        return int(value[0:2], 16), int(value[2:4], 16), int(value[4:6], 16)
    except ValueError:
        return 128, 128, 128


def color_name(stroke: SketchStrokeIn) -> str:
    if stroke.color_name:
        return stroke.color_name.strip().lower()
    r, g, b = _rgb(stroke.color)
    return min(PALETTE, key=lambda name: sum((a - c) ** 2 for a, c in zip((r, g, b), _rgb(PALETTE[name]))))


# ---- Body map (T-pose, front view) --------------------------------------------------------------

HEAD_BOTTOM = 0.16
TORSO_HALF_WIDTH = 0.09
ARM_BAND_BOTTOM = 0.42
ELBOW = 0.27
WRIST = 0.43
WAIST = 0.44
HIPS_BOTTOM = 0.52
KNEE = 0.74
ANKLE = 0.93


def region(x: float, y: float) -> str:
    side = abs(x - 0.5)
    if y < -0.02 or x < -0.05 or x > 1.05 or y > 1.05:
        return "above_head" if y < -0.02 and side < 0.2 else "outside"
    if y < HEAD_BOTTOM:
        return "head"
    if side > TORSO_HALF_WIDTH and y < ARM_BAND_BOTTOM:
        if side < ELBOW:
            return "upper_arm"
        return "forearm" if side < WRIST else "hand"
    if y < WAIST:
        return "torso"
    if y < HIPS_BOTTOM:
        return "hips"
    if y < KNEE:
        return "thigh"
    return "lower_leg" if y < ANKLE else "foot"


GARMENT_OF_REGION = {
    "torso": "Tops", "upper_arm": "Tops", "forearm": "Tops",
    "hips": "Bottoms", "thigh": "Bottoms", "lower_leg": "Bottoms",
    "head": "Hats", "above_head": "Hats",
    "foot": "Shoes", "hand": "Accessories",
}


# ---- Stroke shape ---------------------------------------------------------------------------

def _box(points: list[tuple[float, float]]) -> Box:
    xs, ys = [p[0] for p in points], [p[1] for p in points]
    return Box(x=round(min(xs), 3), y=round(min(ys), 3),
               width=round(max(xs) - min(xs), 3), height=round(max(ys) - min(ys), 3))


def _length(points: list[tuple[float, float]]) -> float:
    return sum(math.dist(a, b) for a, b in zip(points, points[1:]))


def _shape(points) -> tuple[str, str, float]:
    """(shape, direction, angle in degrees 0..180)."""
    length = _length(points)
    if length < 0.03:
        return "dot", "none", 0.0
    straightness = math.dist(points[0], points[-1]) / length
    # main direction from the covariance of the points
    n = len(points)
    mx, my = sum(p[0] for p in points) / n, sum(p[1] for p in points) / n
    sxx = sum((p[0] - mx) ** 2 for p in points)
    syy = sum((p[1] - my) ** 2 for p in points)
    sxy = sum((p[0] - mx) * (p[1] - my) for p in points)
    angle = math.degrees(0.5 * math.atan2(2 * sxy, sxx - syy)) % 180
    if straightness > 0.85:
        shape = "line"
    elif straightness > 0.45:
        shape = "curve"
    else:
        shape = "scribble"
    if shape == "scribble":
        direction = "none"
    elif angle < 25 or angle > 155:
        direction = "horizontal"
    elif 65 < angle < 115:
        direction = "vertical"
    else:
        direction = "diagonal"
    return shape, direction, angle


# ---- Describe -----------------------------------------------------------------------------

def describe(strokes_in: list[SketchStrokeIn]) -> SketchDescription:
    strokes: list[SketchStroke] = []
    garment_strokes: dict[str, list[tuple[SketchStrokeIn, SketchStroke, str, float, list[tuple[float, float]]]]] = defaultdict(list)

    for stroke_in in strokes_in:
        points = [(float(x), float(y)) for x, y in stroke_in.points]
        counts: dict[str, int] = defaultdict(int)
        for x, y in points:
            counts[region(x, y)] += 1
        regions = sorted(counts, key=counts.get, reverse=True)
        shape, direction, angle = _shape(points)
        name = color_name(stroke_in)
        described = SketchStroke(color=name, regions=regions, box=_box(points), shape=shape, direction=direction)
        strokes.append(described)

        # The stroke belongs to the garment most of its points are on
        votes: dict[str, int] = defaultdict(int)
        for r, count in counts.items():
            if r in GARMENT_OF_REGION:
                votes[GARMENT_OF_REGION[r]] += count
        if votes:
            garment = max(votes, key=votes.get)
            garment_strokes[garment].append((stroke_in, described, name, angle, points))

    garments = [_garment(category, items) for category, items in garment_strokes.items()]
    order = ["Hats", "Tops", "Accessories", "Bottoms", "Shoes"]
    garments.sort(key=lambda g: order.index(g.category))
    return SketchDescription(garments=garments, strokes=strokes, summary=_summary(garments))


def _garment(category: str, items) -> SketchGarment:
    ink: dict[str, float] = defaultdict(float)
    for _, described, name, _, points in items:
        ink[name] += max(_length(points), 0.01)

    # Stripes: 2+ straight, roughly parallel strokes of one color on top of another color.
    # Dots: 3+ dots of one color. Lines along a sleeve are the sleeve, not stripes.
    pattern, pattern_color, pattern_direction = "solid", None, None
    by_color: dict[str, list] = defaultdict(list)
    for item in items:
        by_color[item[2]].append(item)
    for name, group in by_color.items():
        if len(by_color) < 2:
            break       # one color only: a solid garment, however it was drawn
        lines = [i for i in group if i[1].shape == "line" and _length(i[4]) > 0.04
                 and i[1].regions[0] not in ("upper_arm", "forearm", "hand")]
        dots = [i for i in group if i[1].shape == "dot"]
        if len(lines) >= 2:
            angles = [i[3] for i in lines]
            spread = max(min(abs(a - b), 180 - abs(a - b)) for a in angles for b in angles)
            if spread < 30:
                pattern, pattern_color = "striped", name
                pattern_direction = lines[0][1].direction if lines[0][1].direction != "none" else "horizontal"
                break
        if len(dots) >= 3:
            pattern, pattern_color = "dotted", name

    colors = sorted(ink, key=ink.get, reverse=True)
    # The main color is the most ink that isn't the pattern (unless the pattern is all there is)
    main = next((c for c in colors if c != pattern_color), colors[0])

    all_points = [p for item in items for p in item[4]]
    region_counts: dict[str, int] = defaultdict(int)
    for x, y in all_points:
        region_counts[region(x, y)] += 1

    sleeve = leg = rise = None
    if category == "Tops":
        arm_points = [abs(x - 0.5) for x, y in all_points if region(x, y) in ("upper_arm", "forearm", "hand")]
        reach = max(arm_points, default=0.0)
        if reach < TORSO_HALF_WIDTH + 0.02:
            sleeve = "none"
        elif reach < ELBOW:
            sleeve = "short"
        elif reach < WRIST - 0.06:
            sleeve = "three_quarter"
        else:
            sleeve = "long"
    elif category == "Bottoms":
        ys = [y for x, y in all_points]
        lowest, highest = max(ys), min(ys)
        leg = "shorts" if lowest <= KNEE - 0.04 else ("capri" if lowest <= ANKLE - 0.06 else "long")
        rise = "high" if highest < WAIST - 0.01 else ("low" if highest > WAIST + 0.02 else "mid")

    return SketchGarment(
        category=category, main_color=main, colors=colors, pattern=pattern,
        pattern_color=pattern_color, pattern_direction=pattern_direction,
        sleeve_length=sleeve, leg_length=leg, rise=rise,
        regions=sorted(region_counts, key=region_counts.get, reverse=True),
        box=_box(all_points),
    )


def _summary(garments: list[SketchGarment]) -> str:
    parts = []
    for g in garments:
        words = [g.main_color]
        if g.pattern == "striped":
            words.append(f"with {g.pattern_color} {g.pattern_direction or ''} stripes".replace("  ", " "))
        elif g.pattern == "dotted":
            words.append(f"with {g.pattern_color} dots")
        if g.category == "Tops":
            words.append({"none": "sleeveless top", "short": "short-sleeve top",
                          "three_quarter": "3/4-sleeve top", "long": "long-sleeve top"}[g.sleeve_length or "short"])
        elif g.category == "Bottoms":
            words.append(f"{g.rise}-rise " + {"shorts": "shorts", "capri": "capris", "long": "pants"}[g.leg_length or "long"])
        else:
            words.append({"Hats": "hat", "Shoes": "shoes", "Accessories": "gloves"}[g.category])
        parts.append(" ".join(words))
    return "; ".join(parts) if parts else "nothing on the character"
