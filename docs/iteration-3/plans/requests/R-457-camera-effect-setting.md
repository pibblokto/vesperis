# R-457: camera effect setting

status: done 2026-12-17 (1.5.1)
milestone: 1.5.1

## Request

GitHub issue #11 (2026-12-12), a player on 1.5.0, "Visual effects":

> When flying a drone or driving a buggy, the scanline/CRT effect is just way too strong. I personally would tone it down.

The user's answer on the issue: "agree, except, maybe, visual effects which I will simply try to move to the settings".

## Done

- A setting, `CAMERA EFFECT` (after BLOOM), with FULL, SOFT and OFF, saved as `camera_effect` 0, 1 or 2 in
  `vesperis_settings.txt`. FULL is the default and is the nose camera as before.
- SOFT (`SurfaceView::cameraFeed(fb, t, true)`, `surface/buggy.cpp`) keeps 80% of the colour (FULL 45%), lifts black by 6 (FULL 16),
  darkens every other line to 94% (FULL 82%), and has a lighter vignette (0.25, FULL 0.45), rolling band (2%, FULL 5%) and noise (about
  0.6 of a shade, FULL 1.5).
  OFF draws the plain picture under the vehicle's HUD.
- The buggy and drone page of help says the setting softens the nose camera.

**Verified:** see the 1.5.1 log entry (`docs/decisions/log/8-1.5.1.md`, R-457).
