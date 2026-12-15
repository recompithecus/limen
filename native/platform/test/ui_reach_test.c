/* UI reachability baseline for the Android on-screen controls (docs/testing/UI-BASELINE.md, section 2; AGENTS.md section 9).
 *
 * Runs the real vpad.c (layout, hit test, Back key) and layout.c over phones, tablets and foldables, in both
 * orientations, in every screen mode a player can pick: each layout preset (with swap), widescreen,
 * single-screen with either screen up, the R3 bottom menu open, a second display, and controls hidden.
 *
 * For every case, each key control must be reachable by touch:
 *   R1  every control is there: L R A B X Y SELECT START MENU and the circle pad; SCREEN in single-screen
 *       landscape without a second display (else the bottom screen is out of reach without a controller)
 *   R2  a finger on a control's centre gets that control: not another control, and not the stylus (vp_hit
 *       tries the bottom screen first, so a control drawn over the bottom screen cannot be pressed)
 *   R3  the circle pad's centre gets the pad
 *   R4  every control lies inside the window
 *   R5  every control is big enough for a thumb: its touch area (with vp_hit's forgiving edge) at least
 *       4.5% of the window's short side each way
 *   R6  the bottom screen, when shown, still takes a finger as the stylus at its centre
 *   R7  portrait (both screens above the controls): no control over either screen
 *   R8  controls hidden (Off, Auto with a controller, ALBW_VPAD=0): no controls, and Back still opens the menu
 *
 * Known gaps (known[] below; docs/testing/UI-BASELINE.md section 2.3) are reported but do not fail the test, so
 * any new break does. A known gap that no longer occurs fails it too: take it off the list when it is fixed.
 *
 * UI_REACH_VERBOSE=1 prints every case. Built like vpad_test.c (run_host_tests.sh). */
#include "vpad_shim.inc"
#include "vpad.c"

static int failures, cases;
static char t_case[128];
static const char *t_size, *t_mode;   /* the case: size name; preset key, "single" or "hidden" */
static int t_land;

/* known gaps: rule, orientation (1 landscape, 0 portrait), modes (space-separated, NULL = any), size (NULL =
 * any), why. Keep in step with UI-BASELINE.md 2.3. */
static const struct { const char *rules; int land; const char *modes, *size, *why; } known[] = {
    {"R2 R3", 1, "side_by_side large_top pip bottom_only", NULL,
     "K1: landscape presets that fill the width put controls over the bottom screen, where a finger is the "
     "stylus (Back still opens the menu)"},
    {"R5", 0, NULL, "fold inner",
     "K2: foldable inner screen, portrait: SELECT / START a little short"},
};
static int known_hits[sizeof known / sizeof known[0]];

static int word_in(const char *list, const char *w) {
    size_t n = strlen(w);
    for (const char *p = list; (p = strstr(p, w)); p += n)
        if ((p == list || p[-1] == ' ') && (p[n] == ' ' || p[n] == 0)) return 1;
    return 0;
}
static int known_gap(const char *rule) {
    for (size_t k = 0; k < sizeof known / sizeof known[0]; k++)
        if (word_in(known[k].rules, rule) && known[k].land == t_land &&
            (!known[k].modes || word_in(known[k].modes, t_mode)) && (!known[k].size || !strcmp(known[k].size, t_size)))
            return (int)k;
    return -1;
}
/* FAIL("Rn ...", ...): the rule is the message's first word */
#define FAIL(...) do { char m_[256]; snprintf(m_, sizeof m_, __VA_ARGS__); char r_[4] = {m_[0], m_[1], 0}; \
        int k_ = known_gap(r_); \
        if (k_ >= 0) { known_hits[k_]++; if (getenv("UI_REACH_VERBOSE")) printf("known K%d [%s] %s\n", k_ + 1, t_case, m_); } \
        else { fprintf(stderr, "ui_reach_test: [%s] %s\n", t_case, m_); failures++; } } while (0)

static int find_btn(const char *label) {
    for (int i = 0; i < vp_nbtn; i++)
        if (!strcmp(vp_btn[i].label, label)) return i;
    return -1;
}

static const char *hit_name(int h) {
    if (h == VP_PAD) return "circle pad";
    if (h == VP_STYLUS) return "the bottom screen (stylus)";
    if (h >= 0 && h < vp_nbtn) return vp_btn[h].label;
    return "nothing";
}

static int overlaps(float x, float y, float w, float h, const LayoutRect *r) {
    return x < r->x + r->w && r->x < x + w && y < r->y + r->h && r->y < y + h;
}

/* the checks R1-R7 on the current layout; want_screen: SCREEN must be there (1) or must not (0) */
static void check_reach(int want_screen) {
    cases++;
    static const char *const need[] = {"L", "R", "A", "B", "X", "Y", "SELECT", "START", "MENU"};
    for (size_t n = 0; n < sizeof need / sizeof need[0]; n++)
        if (find_btn(need[n]) < 0) FAIL("R1 %s is missing", need[n]);
    if (want_screen && find_btn("SCREEN") < 0) FAIL("R1 SCREEN is missing: the bottom screen is out of reach");
    if (!want_screen && find_btn("SCREEN") >= 0) FAIL("R1 SCREEN is shown where it does nothing");
    if (vp_pr <= 0) FAIL("R1 the circle pad is missing");

    float minside = (float)(t_ww < t_wh ? t_ww : t_wh), minpx = 0.045f * minside;
    for (int i = 0; i < vp_nbtn; i++) {
        const VBtn *b = &vp_btn[i];
        int h = vp_hit(b->x, b->y, 1);
        if (h != i) FAIL("R2 a finger on %s gets %s", b->label, hit_name(h));
        float x0 = b->x - b->w / 2, y0 = b->y - b->h / 2;
        if (x0 < -0.5f || y0 < -0.5f || x0 + b->w > t_ww + 0.5f || y0 + b->h > t_wh + 0.5f)
            FAIL("R4 %s is partly outside the window (%.0f,%.0f %.0fx%.0f)", b->label, x0, y0, b->w, b->h);
        float slack = (b->round ? b->w : fminf(b->w, b->h)) * 0.35f;   /* as vp_hit */
        if (b->w + 2 * slack < minpx || b->h + 2 * slack < minpx)
            FAIL("R5 %s is too small: touch area %.0fx%.0f px (at least %.0f)", b->label, b->w + 2 * slack,
                 b->h + 2 * slack, minpx);
        if (vp_portrait && !t_s2)
            for (int s = 0; s < 2; s++)
                if (g_layout.visible[s] && overlaps(x0, y0, b->w, b->h, &g_layout.r[s]))
                    FAIL("R7 %s covers the %s screen", b->label, s == SCREEN_TOP ? "top" : "bottom");
    }
    if (vp_pr > 0) {
        int h = vp_hit(vp_px, vp_py, 1);
        if (h != VP_PAD) FAIL("R3 a finger on the circle pad gets %s", hit_name(h));
        if (vp_px - vp_pr < -0.5f || vp_py - vp_pr < -0.5f || vp_px + vp_pr > t_ww + 0.5f || vp_py + vp_pr > t_wh + 0.5f)
            FAIL("R4 the circle pad is partly outside the window");
        if (2 * vp_pr < 2 * minpx) FAIL("R5 the circle pad is too small (radius %.0f px)", vp_pr);
    }
    if (g_layout.visible[SCREEN_BOTTOM]) {
        const LayoutRect *r = &g_layout.r[SCREEN_BOTTOM];
        int h = vp_hit(r->x + r->w / 2, r->y + r->h / 2, 1);
        if (h != VP_STYLUS) FAIL("R6 the bottom screen's centre gets %s, not the stylus", hit_name(h));
    }
    if (getenv("UI_REACH_VERBOSE"))
        printf("ok  %-90s %d controls\n", t_case, vp_nbtn);
}

static void setup(int ww, int wh) {
    layout_defaults(&g_layout_cfg);
    g_layout_cfg.touch_controls = LAYOUT_TOUCH_ON;
    t_pads = t_s2 = t_overlay = 0;
    t_ww = ww, t_wh = wh;
    vp_nf = 0;
    layout_set_top_w(400);
}

static void relayout(int wide) {
    layout_set_top_w(wide ? LAYOUT_WIDE_TOP_W : 400);
    g_layout_cfg.widescreen = wide;
    plat_layout_update();
}

int main(void) {
    /* landscape sizes (portrait: the same turned); phones 16:9 .. 21:9, low resolutions, tablets 4:3 and
     * 16:10, foldables (inner nearly square, outer very narrow) */
    static const struct { int w, h; const char *name; } sizes[] = {
        {800, 480, "small 5:3"},        {1280, 720, "16:9 720p"},     {1920, 1080, "16:9"},
        {2340, 1080, "19.5:9"},         {2400, 1080, "20:9 Pixel 6"}, {2520, 1080, "21:9"},
        {3840, 1644, "21:9 4K"},        {2316, 904, "fold outer"},    {2208, 1840, "fold inner"},
        {1024, 768, "4:3 small"},       {2048, 1536, "4:3 tablet"},   {1280, 800, "16:10"},
        {2560, 1600, "16:10 tablet"},   {1920, 1200, "16:10 1200p"},  {1080, 1080, "square"},
    };
    static const int presets[] = {LAYOUT_DEFAULT, LAYOUT_SIDE_BY_SIDE, LAYOUT_LARGE_TOP, LAYOUT_PIP,
                                  LAYOUT_TOP_ONLY, LAYOUT_BOTTOM_ONLY};
    unsetenv("ALBW_VPAD");
    for (size_t n = 0; n < sizeof sizes / sizeof sizes[0]; n++) {
        for (int turn = 0; turn < 2; turn++) {
            int ww = turn ? sizes[n].h : sizes[n].w, wh = turn ? sizes[n].w : sizes[n].h;
            int landscape = ww >= wh && !(ww == wh && turn);   /* square: once each way is the same; skip */
            if (ww == wh && turn) continue;
            const char *o = landscape ? "landscape" : "portrait";
            for (int wide = 0; wide < 2; wide++) {
                /* two screens: every preset, both ways round */
                for (size_t p = 0; p < sizeof presets / sizeof presets[0]; p++)
                    for (int swap = 0; swap < 2; swap++) {
                        snprintf(t_case, sizeof t_case, "%s %dx%d %s, %s%s%s", sizes[n].name, ww, wh, o,
                                 layout_preset_key(presets[p]), swap ? " swapped" : "", wide ? ", widescreen" : "");
                        setup(ww, wh);
                        t_size = sizes[n].name, t_land = landscape, t_mode = layout_preset_key(presets[p]);
                        g_layout_cfg.preset = presets[p];
                        g_layout_cfg.swap = swap;
                        relayout(wide);
                        check_reach(0);
                    }
                /* single-screen: top up, bottom up, the R3 bottom menu open; then with a second display */
                for (int st = 0; st < 4; st++) {
                    static const char *const what[] = {"top screen up", "bottom screen up", "bottom menu open",
                                                       "second display"};
                    snprintf(t_case, sizeof t_case, "%s %dx%d %s, single-screen, %s%s", sizes[n].name, ww, wh, o,
                             what[st], wide ? ", widescreen" : "");
                    setup(ww, wh);
                    t_size = sizes[n].name, t_land = landscape, t_mode = "single";
                    g_layout_cfg.single_screen = 1;
                    g_layout_cfg.show_bottom = st == 1;
                    t_overlay = st == 2;
                    t_s2 = st == 3;
                    relayout(wide);
                    /* portrait shows both screens; a second display holds the bottom one */
                    check_reach(landscape && !t_s2);
                }
            }
            /* R8 hidden: Off, Auto with a controller, ALBW_VPAD=0 - no controls, Back opens the menu */
            for (int how = 0; how < 3; how++) {
                static const char *const what[] = {"controls off", "controls auto + controller", "ALBW_VPAD=0"};
                snprintf(t_case, sizeof t_case, "%s %dx%d %s, %s", sizes[n].name, ww, wh, o, what[how]);
                cases++;
                setup(ww, wh);
                t_size = sizes[n].name, t_land = landscape, t_mode = "hidden";
                g_layout_cfg.single_screen = 1;
                if (how == 0) g_layout_cfg.touch_controls = LAYOUT_TOUCH_OFF;
                if (how == 1) g_layout_cfg.touch_controls = LAYOUT_TOUCH_AUTO, t_pads = 1;
                if (how == 2) setenv("ALBW_VPAD", "0", 1);
                relayout(0);
                if (vp_nbtn != 0) FAIL("R8 %d controls shown while hidden", vp_nbtn);
                vpad_menu_tap();
                SDL_Event e;
                memset(&e, 0, sizeof e);
                e.key.type = SDL_EVENT_KEY_DOWN;
                e.key.key = SDLK_AC_BACK;
                vpad_event(&e);
                if (!vpad_menu_tap()) FAIL("R8 Back does not open the menu");
                unsetenv("ALBW_VPAD");
            }
        }
    }
    for (size_t k = 0; k < sizeof known / sizeof known[0]; k++) {
        if (!known_hits[k]) {
            fprintf(stderr, "ui_reach_test: known gap K%zu no longer occurs: take it off known[] and UI-BASELINE.md "
                            "2.3 (%s)\n", k + 1, known[k].why);
            failures++;
        } else {
            printf("ui_reach_test: known gap K%zu: %d findings (%s)\n", k + 1, known_hits[k], known[k].why);
        }
    }
    if (failures) {
        fprintf(stderr, "ui_reach_test: %d failed (%d cases)\n", failures, cases);
        return 1;
    }
    printf("ui_reach_test: ok (%d cases)\n", cases);
    return 0;
}
