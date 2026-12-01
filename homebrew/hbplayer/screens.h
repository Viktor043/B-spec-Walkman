/* screens.h: pure drawing of every screen of the homebrew player, in the style of the Sony NW-A820 UI
 * (silver title bar on top, dark blue-grey background, status bar with play state / now playing / battery at the bottom).
 * No input, no I/O: the same functions render on the Walkman and in the PC screenshot tool (shots.c). */
#ifndef SCREENS_H
#define SCREENS_H
#include "../common/gfx.h"

/* look (Settings > Display > Theme): 0 Sony, 1 Light, 2 Dark. The four theme colours are variables:
 * "white" = text, "black" = text on the selection, grey = secondary, "orange" = accent */
#define THEME_COUNT 3
extern int ui_theme;
extern const char *const theme_names[THEME_COUNT];
extern uint16_t ui_pal[4];
void ui_theme_set(int t);	/* palette, font, layout rotation; the next frame is drawn whole */
#define C_WHITE ui_pal[0]
#define C_BLACK ui_pal[1]
#define C_GREY ui_pal[2]
#define C_DARK RGB(60, 60, 64)
#define C_ORANGE ui_pal[3]
#define C_BLUE RGB(80, 140, 255)
#define C_RED RGB(255, 90, 90)
#define C_GREEN RGB(120, 230, 120)

/* layout: title bar [0, TITLE_H), content, bottom status bar [BOTTOM_Y, H) */
#define TITLE_H 28
#define BOTTOM_Y (ui_theme ? 274 : 288)	/* B-Spec: the 3-row status strip is 46 px (gfx_rot): 4 px of border above and below the dots */

/* playing: 0 idle, 1 playing, 2 paused. np_title / np_artist: what the bottom bar shows (0 = nothing) */
struct ui_status { int batt, charging, bt, hold, playing; const char *np_title, *np_artist; int np_idx, np_n, np_sec, np_total, np_sleep, np_speed;
	int rd_on, rd_pct; const char *rd_l1, *rd_l2, *rd_left; };	/* reading (reader.c): the strip shows the book */
extern struct ui_status ui_st;

enum { LI_NONE, LI_FOLDER, LI_TRACK, LI_GAME, LI_BT, LI_SETTING, LI_ARTIST };

void scr_letter(const char *s);
struct list_view {
	const char *title;
	int n, sel, top;
	const char *(*label)(int);
	const char *(*value)(int);	/* optional right-aligned value (orange) */
	int (*mark)(int);		/* optional "resume here" marker */
	int icon;			/* LI_* */
	const char *empty;		/* text when n == 0 */
	int scroll;			/* marquee offset in pixels for the selected row */
	struct img (*thumb)(int);	/* optional 28x28 thumbnail per row (w = 0: none yet) */
	int bar_y;			/* -1 normally; during the selection slide: pixel y of the bar */
	int (*option)(int);		/* optional OPTION-key action on the selected row; returning 1 ends list_run with -2 (reload) */
	int big;			/* big rows: 4 of 64 px with a 60 px cover and the value as a second line (Settings > Display) */
	int grid;			/* grid view: GRID_COLS x GRID_ROWS tiles of GRID_TH px, one caption line under them (the selected tile) */
	int ep;				/* podcast episodes: 5 rows of 51 px, 46 px cover, value as a second line, state + progress */
	int (*state)(int);		/* ep rows: 0 normal, 1 new (orange dot on the cover), 2 already heard (dimmed) */
	int (*progress)(int);		/* ep rows: % heard of an episode started, -1 = none */
	int (*playable)(int);		/* rows are songs / chapters / episodes: PLAY on one starts it (list_run returns it, like RIGHT);
					 * returning 2 = that row is the one loaded: PLAY plays / pauses it (held 3 s: stops) */
	int cmp;			/* compact cover rows: a small cover + one line (no song counter), more albums per screen */
	int ncase;			/* draw the row labels (and value) in their own case: content, not the UI's upper case */
	const char *(*caption)(int);	/* grid view: the selected tile's line under the grid ("Album · Artist · 1994"); default label */
	const char *(*badge)(int);	/* grid view: a tile without a picture shows badge_icon over this word (GB, NES, TXT) */
	int badge_icon;			/* grid view: the line icon (bspec_icons.h index) on a tile without a picture */
};
#define TILE_ICON_GAMES 5	/* bspec_icons.h: the gamepad */
#define TILE_ICON_BOOKS 13	/* bspec_icons.h: the closed book */
#define LIST_ROWS (ui_theme ? 8 : 9)
#define LIST_Y0 32		/* y of the first row */
#define LIST_ROW_H 28		/* row pitch (= height of the selection bar) */
#define BIG_ROWS (ui_theme ? 3 : 4)
#define BIG_ROW_H 64
#define BIG_THUMB 60
#define CMP_ROWS 5		/* compact cover rows visible at once (the album list) */
#define CMP_ROW_H 46
#define CMP_THUMB 40
/* grid view (2026-11-30): 4 columns of 60 px cells (56 px tiles) fill the width; the caption strip under them shows the
 * selected tile in one line of the menu font, scrolling sideways when it is longer. GRID_ROWS 4 (chosen on the device
 * 2026-11-30): no title bar, a 4x4 grid fills 240 px + the caption exactly; 3 = a 4x3 grid under the title bar */
#define GRID_COLS 4
#ifndef GRID_ROWS
#define GRID_ROWS 4
#endif
#define GRID_CELL 60
#define GRID_TH 56
#define GRID_N (GRID_COLS * GRID_ROWS)
#define GRID_CAP_H 34		/* the caption strip, just above the status strip */
#define EP_ROWS (ui_theme ? 4 : 5)
#define EP_ROW_H 51
#define EP_THUMB 46
static inline int lv_rows(const struct list_view *v) { return v->grid ? GRID_N : v->ep ? EP_ROWS : v->cmp ? CMP_ROWS : v->big ? BIG_ROWS : LIST_ROWS; }
static inline int lv_rowh(const struct list_view *v) { return v->ep ? EP_ROW_H : v->cmp ? CMP_ROW_H : v->big ? BIG_ROW_H : LIST_ROW_H; }
extern int ui_big_rows;		/* setting: lists with covers use big rows */
#define WALL_COUNT 6
extern int ui_wall;
extern const char *const wall_names[WALL_COUNT];
void scr_wall_changed(void);
extern int ui_album_grid;	/* setting: album lists as a grid of covers (OPTION in the album list) */
extern int ui_grid_home, ui_grid_years, ui_grid_pods, ui_grid_books, ui_grid_games;	/* grid view per screen (home: Settings > Display) */
extern int *ui_grid_ctx;	/* the open list's grid setting, for OPTION's "Show as grid / list" (0: the list has no grid view) */
extern int ui_sort_songs, ui_sort_albums, ui_sort_artists;	/* Sort row: 0 A-Z, 1 recently added, 2 year */
extern int ui_pod_new;		/* home: episodes found by the last search and still to download (badge on Podcasts) */

#define PLAYER_ART 112		/* cover size (px) the player screen shows */
struct player_view {
	const char *book, *track, *sub;
	int idx, ntr, sec, total, paused;
	int vol, volmax, sleep_left;	/* sleep_left in minutes, 0 = off */
	const char *out;		/* "Headphones" / "Bluetooth" */
	struct img art;			/* cover, PLAYER_ART square (w = 0 -> placeholder) */
	int speed;			/* x100; shown when != 100 */
	int show_lrc;			/* lyrics view instead of the cover */
	const char *lrc_prev, *lrc_cur, *lrc_next;
	const char *genre;		/* music: genre line (0/"" = none) */
	const char *chap;		/* podcast chapters line ("2/5 · Title"), 0 = none */
	const char *year;		/* music: the album's year, on the line under the genre (0/"" = none) */
	int meta;			/* podcasts / audiobooks: show, publication date, chapter or length (like the music lines) */
	const char *date;		/* publication date ("25 jun 2026", "" = unknown) */
	int shuffle, repeat;		/* B-Spec: the play mode shown under the cover (eng_shuffle, eng_repeat) */
	int browsing, cursor;		/* B-Spec: the queue under the cover is being browsed; the highlighted row */
	const char *(*qtitle)(int);	/* B-Spec: title of queue position i (0..ntr-1) */
	int press_btn, press_scale;	/* B-Spec: a transport button being pressed (1 prev, 2 play, 3 next) and its scale x1000 */
};

struct focus_view { int left, total, paused; const char *l1, *l2; };

void scr_status(const char *title);	/* title bar + bottom status bar (content area untouched) */
void scr_screen(const char *title);	/* background + both bars: an empty screen to draw on */
#define HOME_SLOTS 9
extern const char *const home_labels[HOME_SLOTS];	/* "" = empty slot */
/* cell rectangle of slot i (80x72): the zoom animation redraws + flips just these */
#define HOME_CELL_X(i) (((i) % 3) * 80)
#define HOME_CELL_Y(i) (TITLE_H + ((i) / 3) * 72)
#define HOME_CELL_W 80
#define HOME_CELL_H 72
void scr_warm(void (*touch)(const void *p, long n));	/* every texture the screens use (warm.c) */
void scr_home(int sel, const int *frame, const char *nowline);	/* frame[i]: 0 fully selected .. 8 normal */
void scr_home_icon(int i, int frame);	/* redraw one cell (animation) */
void scr_toast(const char *msg);
void scr_list(const struct list_view *v);
int scr_list_overflow(const struct list_view *v);	/* pixels the selected label exceeds its row by (0 = fits) */
void scr_sony_eq(const char *const *names, int n, int sel, int top, int active, int cb, const int *bands, int edit, int grey);	/* Sony EQ screen */
void scr_player(const struct player_view *v, int full);
void scr_strip(void);
void scr_page(const char *title);	/* the reader's page: background (and Sony's title bar) */
void scr_page_status(const char *text);
uint16_t scr_paper(void);		/* the page colour */	/* the reader's status: the B-Spec strip with the reading lines, Sony's bar with text */
#define HOME_BOOKS 9			/* B-Spec home: the Books row (not a Sony grid slot) */
#define HOME_TOOLS 10			/* B-Spec home: Tools (Focus, Alarm, Calculator) */
#define HOME_ALARM 11			/* B-Spec home grid: Alarm and Calculator get their own tiles (they stay in Tools too) */
#define HOME_CALC 12
int scr_strip_marquee(double t);	/* B-Spec: advances the strip's scrolling title; 1 = it moved (redraw the band) */
int scr_strip_scrolls(void);		/* B-Spec: the title is too long for the strip, so it scrolls */
void scr_aod(void);			/* B-Spec always-on display: everything black but the strip */
extern int ui_aod, ui_aod_now, ui_strip_calm, ui_aod_level;	/* + the always-on backlight (%, steps of 20: the LCD has 5 levels) */
extern int ui_strip_focus;	/* the strip is the focused element (UP from a list's first row): a 1 px Leica-red outline */
extern int ui_strip_flash;	/* 0..256: a transport press lightens the strip briefly to confirm the button */	/* settings: always-on display, strip refreshed every 5 s and still */		/* B-Spec: redraw the status strip (clock, progress) in the back buffer's status band */
extern int ui_home_tab;		/* B-Spec home: 0 the list has the focus, 2 the RESUME header */
extern const int home_order[];	/* B-Spec home: the slots in list order (no "Now playing": the RESUME tab is that) */
extern const int home_order_n;
extern const int home_grid[9];	/* B-Spec home as a 3x3 grid: the slots in reading order */
extern int ui_strip_compact;	/* the reader in portrait: the strip is one dot row (STRIP_COMPACT_H px, gfx_rot follows) */
#define STRIP_COMPACT_H 18
int scr_page_bottom(void);	/* the reader page's bottom row (the compact strip starts there) */
extern int ui_home_pulse;	/* 0..3: the selected home tile's pulse step */
void scr_home_pulse(int sel, int *rx, int *ry, int *rw, int *rh);	/* redraw just the selected tile (the pulse); the area to flip */
#define PLAYER_ART_BIG 216	/* B-Spec player: the cover, 12 px from the sides and the top; one control row under it */
int batt_bars(int pct);		/* the strip battery: Sony's four stages, 3 bars .. 0 */
void scr_volume(int vol, int volmax);
void scr_hold(void);
int scr_message(const char *title, const char *l1, const char *l2);	/* returns the y below the text */
/* Tools > Calculator (calc.c) */
/* the keys: basic 4 x 5, scientific 5 x 7 (Latin-1 signs: x = U+00D7, / = U+00F7, +/- = U+00B1) */
extern const char *const calc_keys_basic[20], *const calc_keys_sci[35];
struct calc_view { const char *value, *expr; int sel, sci, deg; };
void scr_calc(const struct calc_view *v);
/* a setting's (i) window: the setting's name and what it does */
void scr_info(const char *label, const char *text);
void scr_progress(const char *title, int step, int nsteps, const char *text, int secs, int spin, const char *hint);
void scr_splash(const char *line);
void scr_poweroff(void);
void scr_focus(const struct focus_view *v);
void scr_ask(void);

/* podcast downloads (podsync.c): one row per episode; st 0 queued, 1 downloading, 2 done, 3 failed, 4 cancelled */
struct dl_row { const char *title, *feed; long got, total; int st; struct img cover; };	/* cover: the feed's, 40 px (w 0 = none) */
int scr_downloads(const char *header, const char *sub, int active, int reading, const struct dl_row *rows, int n, int top, double rate);	/* returns the top actually used (clamped) */
#define DL_ROWS 3	/* episodes visible at once */

/* on-screen keyboard (kbd.c runs it): 4 rows of 7 characters, then [ABC][123][espacio] and [Borrar][OK]. mode 0
 * letters, 1 digits / accents / symbols; upper: capitals. A key is (row, index in the row). */
#define KBD_COLS 7
#define KBD_ROWS 6
enum { KB_CHAR, KB_SHIFT, KB_MODE, KB_SPACE, KB_DEL, KB_OK };
struct kbd_key { int kind, col, span; const char *ch; };
int kbd_row(int mode, int upper, int row, struct kbd_key *keys);	/* the keys of a row: how many */
void scr_keyboard(const char *title, const char *text, const char *placeholder, const char *ok_label, int mode, int upper, int row, int key);

/* a podcast before subscribing (search result) or one of ours: cover, name, author, a line of facts, actions */
#define POD_ART 88
void scr_pod_show(const char *name, const char *author, const char *info, struct img cover, const char *const *items, int n, int sel);
#endif
