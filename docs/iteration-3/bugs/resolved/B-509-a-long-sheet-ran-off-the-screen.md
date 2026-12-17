# B-509: a long sheet ran off the screen

status: resolved 2026-12-17 (1.5.1)
severity: S3
area: the species' sheet at the microscope (`game/microscope_draw.cpp`: `renderMicroscopeSheet`; `microscope.cpp`: Tab) and in the
catalogue (`game/catalogue.cpp`: `renderCatalogueSheet`)

## Report

GitHub issue #11 (2026-12-12), a player on 1.5.0, "Microscope", with a screenshot of a sheet running past the bottom of the frame:

> After doing various tests with a microorganism culture (different microscope modes, behaviour observation, genome sequencing etc), a
> microbe's `TAB` sheet can grow over the bottom window edge. Maybe split it into different pages?

## Cause

The sheet's lines grow with what was seen: the forms, the stages, what it answered (R-437), its warmths, its growth, its kin once
sequenced. The microscope wraps them at 26 letters into a panel 9 px a row, placed at most 44 px down and never above 14 px. Past 18
rows the panel ran off the bottom, 192 px down; the player's sheet had 21. The catalogue showed the same lines in a column beside the
form and stopped drawing at the bottom, so the last lines were never seen there.

## Fix

A sheet longer than its panel goes on pages. Each page has the name at the top, as many whole lines as fit, and `PAGE 1/2  TAB MORE`
at the bottom. A line is not split across pages unless it is longer than a page. At the microscope, Tab turns to the next page and
closes the sheet after the last (`PAGE 2/2  TAB CLOSES`). In the catalogue, Tab turns the pages round. The controller pages say `MORE OF
SHEET` for Tab while there is more. A sheet that fits looks as before.

## Verification (2026-12-17)

The `lab` group's new check, "a long sheet goes on pages inside the frame": a species with everything seen (its forms, stages, growth,
answers and warmths, sequenced) has a sheet of 33 rows. Drawn with the status cleared, it is on 3 pages, the panel's bottom edge at row
192 of 200, and Tab turned 2 pages and then closed it. With the old sheet: one panel past the bottom of the frame, closed by the first
Tab. None of `lab microscope`'s sheets is long enough to page: its pictures differ in their key hints alone. Nothing stays open.
