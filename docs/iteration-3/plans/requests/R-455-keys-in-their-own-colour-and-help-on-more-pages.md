# R-455: keys in their own colour, help on more pages

status: done 2026-12-17 (1.5.1)
milestone: 1.5.1

## Request

GitHub issue #11 (2026-12-12), a player on 1.5.0, "UI":

> In the Help screens and input key tooltips both the input keys and the function they do are written in the same color. This, in my
> opinion, makes them harder to read. Maybe emphasize the input keys, so that they don't blend with other text.
>
> - I would also consider splitting the help texts into more pages, because they're rather cramped, honestly.
> - Also, I would rather you listed what `F1`, `F2`, etc actually do, 'cause some people might not have played other games that use
>   those keybinds.

Their mock-up showed the keys in a pale white over amber words. In a comment they wished for "a similar archive for living creatures
(microorganism observations and the big creatures)". The catalogue in the guide is that archive, and help did not mention it. The user
agreed with the issue and asked for it as release 1.5.1.

## Done

- **Keys in their own colour.** `HUD_KEY` is a colour of each HUD scheme: a pale white in the green and amber ones, amber in the white
  one. `drawKeys`, `drawKeysCentered` and `drawKeysShadow` (`game/ui.cpp`) draw a line of keys and what they do with the keys in it.
  The line's parts are two spaces apart, and a part's first word is a key when it names one (a letter or digit, ENTER, ESC, TAB, F1 to
  F12, a controller's button, keys joined by / or +). Words joined to it by /, +, AND, OR or a comma are keys too, and PAGE UP. A colon
  ends the keys. A prompt with a dash ("MICROSCOPE - E TO LOOK AT VIALS", "BUGGY HERE - E", "A STRIPED HOPPER - SHIFT+N") has its keys
  after the dash. A hundred hint lines and prompts in 32 files of the game use it. Status messages keep one colour. Six hints changed
  words so their keys read as keys: `<-/->` and `UP/DOWN` in the editor, the tree and the incubator (were `<- ->`, `UP DOWN`, `+ -`),
  `[/] FOCUS` at the microscope (was `[ ]`), `+/- ZOOM  N CLOSE` on the sector map, `SHIFT, CTRL, ALT` on the controller's keyboard.
- **Help on nine pages.** Each row is a key in the key colour and what it does, 11 px apart, at most 14 rows a page: aboard, flight, on
  foot, on foot's tools, buggy and drone, laboratory, keys that work anywhere, controller, controller in play. The page number is at the
  top right. Space, Right or Page Down turn on, Left or Page Up back, any other key closes. Help opens on the page for where the explorer
  is: aboard (flight in the cockpit view), on foot or in a vehicle. A `static_assert` keeps every page inside the frame.
- **F keys named.** The page of keys that work anywhere lists each F key beside its letter: H OR F1 help, I OR F2 data sheet, CTRL+S OR
  F5 save, CTRL+L OR F9 load, CTRL+K OR F10 scanlines, CTRL+F OR F11 fullscreen, P OR F12 screenshot. It also lists T, Ctrl+T, the photo
  tools and Esc, and says a Mac needs Fn for F1 to F12.
- **The archive.** The laboratory page says the catalogue (G, then CATALOGUE) keeps every species seen under the microscope and every
  animal seen on foot. The aboard page names it on G's row.
- Fixed on the way: the old surface page said N names the animal aimed at (Shift+N since R-452), and it left out V's vision modes.

**Verified:** see the 1.5.1 log entry (`docs/decisions/log/8-1.5.1.md`, R-455).
