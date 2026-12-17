# B-508: cells drawn to light or food jitter

status: resolved 2026-12-17 (1.5.1)
severity: S3
area: the pose of a moving cell on a slide (`life/morph_shape.cpp`: `morph::poseAt`, its `lissajous` and the gliding wander)

## Report

GitHub issue #11 (2026-12-12), a player on 1.5.0, "Microscope":

> When adding light or food to a slide, microorganisms, in their attempt to either move from or towards the light/food source, often
> start spazzing out. While nature out there can be all sorts of weird, I believe that this is not intended behaviour.

## Cause

A cell that answers light, food or the magnet runs toward a point, and its wander (the small loops it makes as it swims) narrows while
it goes: `Specimen::wander` eases from 1 to a quarter over a few seconds (R-438). `poseAt` scales the wander's radius by it,
`R = motionRadius(m) * wander`, and then set the wander's pace from that narrowed radius: the noise's frequency was `rate / R` (the
helical, rolling and crawling cells) and the glide's `speed / R` (the gliding and corkscrew ones). The phase is the slide's clock times
that frequency. The clock is seconds since the slide was put on the stage, often hundreds. As the wander narrowed, the frequency grew
fourfold, and the phase grew by the clock times its change: ten minutes in, a narrowing over two seconds turned the wander hundreds of
times faster than its own pace. The cell's place and heading leapt from frame to frame until the wander stopped narrowing, and again
whenever it widened (the light taken away).

## Fix

The wander's pace is set by its whole radius (`R0 = motionRadius(m)`), and only its size by the narrowed one. A narrowed wander is the
whole one scaled down: the cell moves less as it is drawn, never faster. A cell with its wander whole is drawn as before, to the bit.

The rule (`rules-life-lab.md`): a cell drawn to something has its wander scaled down, at the pace its whole radius sets.

## Verification (2026-12-17)

The `life` group's new check, "a cell drawn to light or food moves no faster as its wander narrows": every moving form of every plan
(27), ten minutes into the slide's clock, its wander narrowed from whole to a quarter over two seconds. Each frame it may move as far as
the same cell with its wander whole, plus what the narrowing takes off its place. Fixed: the worst 1.00 of that bound. With the old pose
all 27 broke it, up to 368 times (a spiral 131 times, a corkscrew 219, an amoeba 248). `lab microscope`'s light strip changed (its
count 676 to 680 cells in the spot at 40 s), and its flee, lit and food strips; every slide without light, food or the magnet drew as
before. Nothing stays open.
