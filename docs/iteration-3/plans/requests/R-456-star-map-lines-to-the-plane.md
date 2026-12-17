# R-456: star map lines to the plane

status: done 2026-12-17 (1.5.1)
milestone: 1.5.1

## Request

GitHub issue #11 (2026-12-12), a player on 1.5.0:

> The star map is mostly fine, but one thing that it would benefit from would be vertical lines that indicate the distance from the
> stars to the galactic plane (centered on the ship).

Their example was SpaceEngine's universe view.

## Done

- The neighbourhood page of the star map (`Game::renderStarMap`, `game/star_map.cpp`) draws a line from each star it shows down or up
  to the plane through the ship, where the 2, 5 and 10 LY rings lie, and a mark three pixels wide where the line meets the plane. A star
  above the plane has a green line, one below a rust line. Both dim with depth as the stars do. The lines are drawn before the stars, so
  every star, mark and name stays on top.
- The class filter hides a star's line with the star.

**Verified:** see the 1.5.1 log entry (`docs/decisions/log/8-1.5.1.md`, R-456).
