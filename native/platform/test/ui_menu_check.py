#!/usr/bin/env python3
"""UI baseline, menu and bindings part (docs/testing/UI-BASELINE.md, sections 3 and 4).

Reads native/platform/menu.c's menu_collect_section once for the desktop build and once for Android (it follows
#ifdef / #ifndef ALBW_ANDROID) and checks that every key Esc-menu item is still added, and added without a
condition. Then checks that input.c's default bindings still reach the menu, the bottom screen and the game's
Start / Select from the keyboard and from a controller. Run from the repository root (run_host_tests.sh)."""
import re
import sys

# key items: (section, item, platforms). A player must always find these.
REQUIRED = [
    ("UI_SEC_FILE", "MI_RESUME", "desktop android"),
    ("UI_SEC_FILE", "MI_SS_SAVE", "desktop android"),
    ("UI_SEC_FILE", "MI_SS_LOAD", "desktop android"),
    ("UI_SEC_FILE", "MI_LANG", "desktop android"),
    ("UI_SEC_FILE", "MI_RESET", "desktop android"),
    ("UI_SEC_FILE", "MI_QUIT", "desktop android"),
    ("UI_SEC_DISPLAY", "MI_RES", "desktop android"),
    ("UI_SEC_DISPLAY", "MI_WIDE", "desktop android"),
    ("UI_SEC_DISPLAY", "MI_BRIGHT", "desktop android"),
    ("UI_SEC_DISPLAY", "MI_UI_SCALE", "desktop android"),
    ("UI_SEC_SCREENS", "MI_SINGLE", "desktop android"),   # the way out of single-screen mode
    ("UI_SEC_SCREENS", "MI_PRESET", "desktop android"),
    ("UI_SEC_SCREENS", "MI_TOUCH", "android"),            # the way back to the on-screen controls
    ("UI_SEC_SCREENS", "MI_SCREEN2", "android"),
    ("UI_SEC_CONTROLS", "MI_VOLUME", "desktop android"),
    ("UI_SEC_CONTROLS", "MI_CONTROLS", "desktop android"),
    ("UI_SEC_CONTROLS", "MI_BIND_RESET", "desktop android"),   # the way out of a bad binding
    ("UI_SEC_SUPPORT", "MI_UPD_CHECK", "desktop android"),
    ("UI_SEC_SUPPORT", "MI_REPORT", "desktop android"),
    ("UI_SEC_SUPPORT", "MI_ABOUT_VER", "desktop android"),
]
# default bindings that must not be empty: (action, keyboard?, controller?)
BINDINGS = [("IN_MENU", 1, 1), ("IN_QUIT", 1, 0), ("IN_SCREEN", 1, 1), ("IN_START", 1, 1), ("IN_SELECT", 1, 1),
            ("IN_A", 1, 1), ("IN_B", 1, 1)]


def sections(src, android):
    m = re.search(r"int menu_collect_section\([^)]*\) \{.*?\n\}\n", src, re.S)
    if not m:
        sys.exit("ui_menu_check: menu_collect_section not found in menu.c")
    out, sec, stack, depth = {}, None, [], 0
    for line in m.group(0).splitlines():
        s = line.strip()
        if s.startswith("#ifdef ALBW_ANDROID"):
            stack.append(android); continue
        if s.startswith("#ifndef ALBW_ANDROID"):
            stack.append(not android); continue
        if s.startswith("#else") and stack:
            stack[-1] = not stack[-1]; continue
        if s.startswith("#endif") and stack:
            stack.pop(); continue
        if not all(stack):
            continue
        c = re.match(r"case (UI_SEC_\w+):", s)
        if c:
            sec = c.group(1); out.setdefault(sec, {}); depth = 0; continue
        if sec is None:
            continue
        cond = s.startswith("if ") or s.startswith("if(") or s.startswith("for ") or depth > 0
        for it in re.findall(r"ADD\((MI_\w+)", s):
            out[sec].setdefault(it, cond)
            out[sec][it] = out[sec][it] and cond   # unconditional anywhere wins
        depth += s.count("{") - s.count("}")
        if depth < 0:
            depth = 0
    return out


def main():
    src = open("native/platform/menu.c", encoding="utf-8").read()
    bad = []
    for plat in ("desktop", "android"):
        secs = sections(src, plat == "android")
        for sec, item, plats in REQUIRED:
            if plat not in plats.split():
                continue
            got = secs.get(sec, {})
            if item not in got:
                bad.append(f"{plat}: Esc menu {sec} no longer has {item}")
            elif got[item]:
                bad.append(f"{plat}: Esc menu {sec} adds {item} only under a condition (a player may not find it)")
    inp = open("native/platform/input.c", encoding="utf-8").read()
    for table, col in (("KEYS", 1), ("PAD", 2)):
        t = re.search(r"static const char \*const " + table + r"\[IN_ACTION_COUNT\] = \{(.*?)\};", inp, re.S)
        if not t:
            bad.append(f"input.c: default {table} table not found"); continue
        for act, kb, pad in BINDINGS:
            if (kb if col == 1 else pad) and not re.search(r"\[" + act + r'\] = "[^"]+"', t.group(1)):
                bad.append(f"input.c: {act} has no default {'keyboard key' if col == 1 else 'controller button'}")
    for b in bad:
        print("ui_menu_check:", b, file=sys.stderr)
    if bad:
        return 1
    print(f"ui_menu_check: ok ({len(REQUIRED)} menu items, {len(BINDINGS)} bindings)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
