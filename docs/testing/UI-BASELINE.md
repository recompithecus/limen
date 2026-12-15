# UI baseline

Every way a player reaches the port's UI and the game's own menus, on each platform, and how each one is
tested. Its purpose is that a UI change cannot quietly take away the only way to reach something. Read
`AGENTS.md` section 9 for when to run what.

**Automated:**
- `native/platform/test/ui_reach_test.c` checks Android touch reachability.
- `native/platform/test/ui_menu_check.py` checks the Esc menu items and the default bindings.

Both run in `tools/run_host_tests.sh`, so CI runs them on every PR. Everything else in this document is
checked by hand, using the checklist in section 5.

## 1. The ways in

| What | Keyboard | Controller | Android touch |
|---|---|---|---|
| Esc menu (port settings) | Esc, F1 | Guide, L3 | MENU button; Back gesture/key (also with the controls hidden) |
| Bottom menu (single-screen, past the title) | Tab | R3 | SCREEN button (landscape) |
| Other screen (single-screen: title, a bottom screen shown by hand) | Tab | R3 | SCREEN button (landscape) |
| Bottom screen itself | mouse on it | game cursor (bottom menu) | finger on it (stylus) |
| Game's pause menu | Return (Start) | Start | START |
| Select | Right Shift, Backspace | Back/View | SELECT |
| Item strip (single-screen quick items) | E / R (ZL / ZR) | ZL / ZR | none (the 3DS has no ZL/ZR; touch uses the bottom screen) |
| Single-screen mode on/off | F9 | Esc menu > Screens | Esc menu > Screens |
| Save / load state | Esc menu > File (and the F-keys) | Esc menu > File | Esc menu > File |
| Game language | Esc menu > File > Game language > Restart | same | same |
| On-screen controls on/off/auto | – | – | Esc menu > Screens > On-screen controls |
| Recover from a bad binding | Esc menu > Controls > Reset (F1 / Esc stay keyboard defaults) | Guide / L3 | MENU button, Back |

**Portrait (Android):**
- Both screens always show, stacked above the controls; this overrides single-screen mode.
- There is no SCREEN button, because both screens are already up.

## 2. Android on-screen controls (automated: `ui_reach_test.c`)

### 2.1 What is covered
- **Sizes:** 15 window sizes in both orientations:
  - phones from 5:3 to 21:9, including low resolutions and a 21:9 4K screen;
  - 4:3 and 16:10 tablets;
  - a foldable's inner and outer screens;
  - a square window.
- **Two-screen modes:** every layout preset, both ways round, with and without widescreen.
- **Single-screen modes:** the top screen up, the bottom screen up, the bottom menu open, and a second display.
- **Hidden controls:** Off, Auto with a controller connected, and `ALBW_VPAD=0`.

### 2.2 Rules (each case)
| Rule | Requirement |
|---|---|
| R1 | Every control is present: L R A B X Y SELECT START MENU and the circle pad. SCREEN is present in single-screen landscape without a second display, and absent elsewhere. |
| R2 | A finger on a control's centre gets that control: not a neighbour, and not the bottom screen. The bottom screen wins a touch, so a control drawn over it cannot be pressed. |
| R3 | The circle pad's centre gets the pad. |
| R4 | Every control lies fully inside the window. |
| R5 | Each touch area (including the hit test's forgiving edge) is at least 4.5% of the window's short side. |
| R6 | A visible bottom screen still takes a finger at its centre. |
| R7 | Portrait: no control covers either screen. |
| R8 | Hidden controls: none are drawn, and Back still opens the Esc menu. |

### 2.3 Known gaps (allowed by the test until fixed)
| Id | Gap | Since |
|---|---|---|
| K1 | Landscape with the Side by side, Large top, Picture-in-picture or Bottom only presets: the screens fill the width, so some controls sit over the bottom screen and cannot be pressed. Depending on the preset, these are the face buttons, START, MENU or the circle pad. The Back gesture still opens the Esc menu. | before #133 |
| K2 | Foldable inner screen, portrait: the SELECT and START touch areas are about 10% short of the R5 minimum. | before #133 |

The test fails on any finding outside this list. It also fails when a known gap stops occurring, so the
list only shrinks.

## 3. Esc menu (automated: `ui_menu_check.py`)

The menu is checked twice, as the desktop build and as the Android build. Each of these items must be
added with no condition:

| Section | Items |
|---|---|
| File | Resume, Save state, Load state, Game language, Reset game, Quit |
| Display | Resolution, Widescreen, Brightness, UI scale |
| Screens | Single-screen, Layout preset; Android: On-screen controls, Second screen |
| Controls | Volume, Controls, Reset bindings |
| Support | Check for updates, Bug report, Version |

## 4. Default bindings (automated: `ui_menu_check.py`)

**Keyboard:** MENU, QUIT, SCREEN, Start, Select, A and B must each keep a default key.

**Controller:** MENU, SCREEN, Start, Select, A and B must each keep a default button.

## 5. By hand (each release, and with any UI change in the area)

On the Pixel 6 or another phone, without a controller:
1. **Landscape, two screens:** check every on-screen button responds, and the stylus works on the bottom screen.
2. **Landscape, single-screen:**
   - SCREEN shows the bottom screen at the title, and opens the bottom menu in the field.
   - Tap an item, then return to the game.
3. **Portrait:** both screens show, and every button responds.
4. **MENU and Back:** each opens the Esc menu. Close it with a tap.
5. **Controls hidden:** set On-screen controls to Off, then use Back to open the Esc menu and turn them On again.
6. **Language:** set Game language to Arabic, then Restart. Check the text, then switch back.

With a controller, on desktop and on Android:

7. **Esc menu:** Guide or L3 opens it.
8. **Bottom menu:** R3 opens it. Walk the bottom menu with the D-pad and A, and close it with B or R3.
9. **Item strip:** ZL / ZR open the strip. Choose an item, then cancel.
10. **Bindings:** rebind a button in Esc menu > Controls, then Reset bindings.
