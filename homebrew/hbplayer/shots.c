/* shots.c: renders every screen of the player on the PC (same drawing code as the Walkman) into raw
 * RGB565 files, converted to PNG by shots.py / tests/run_tests.py. usage: shots RESDIR OUTDIR [MP3 with cover] [es|en]
 * In English every text drawn is checked: Spanish left untranslated goes to OUTDIR/untranslated.txt. */
#include "hb.h"
#include "game_i18n.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* English check: what ui_tr leaves as it was and still looks Spanish (accents, common words), minus the sample
 * content (song and book titles are not the interface) */
static const char *content[] = { "The Lazy Bee", "Two Cubs", "The Flamingo Socks", "The Giant Tortoise",
	"Crossing the River", "The Bald Parrot", "The Caiman War", "The Blind Doe", "Stories of the Forest", "M. Ostberg",
	"Short Stories", "All songs", "Screen: rotated", "Quit game", "Save state", "Load state", "Resume", "Game paused", 0 };
static char left[200][96]; static int nleft;
static int looks_spanish(const char *s)
{
	static const char *w[] = { " de ", " del ", " con ", " para ", " los ", " las ", " el ", " y ", "Buscar", "Volver", "episodio",
		"canci", "Ajustes", "pausa", "salir", "terminar", "falta", "desconect", "sonando", "guardar", "cambiar", "encendido", "Apagar", "Sonido",
		"Pantalla", "Despertador", "Velocidad", "Temporizador", "Repetir", "Aleatorio", "Conectar", "Bajar", "Borrar", "Cancelar", "Seguir",
		"Ver ", "nuevo", "quedan", "escuchado", "Leyendo", "Abriendo", "Juegos", 0 };	/* Spanish markers only */
	if (strlen(s) <= 2) return 0;	/* a key of the keyboard: one letter */
	for (int i = 0; content[i]; i++) if (strstr(s, content[i])) return 0;
	for (const unsigned char *c = (const unsigned char *)s; *c; c++) if (*c == 0xC3 && strchr("\xa1\xa9\xad\xb3\xba\xb1\x81\x89\x8d\x93\x9a\x91", c[1])) return 1;
	if (strstr(s, "\xc2\xbf") || strstr(s, "\xc2\xa1")) return 1;
	for (int i = 0; w[i]; i++) if (strstr(s, w[i])) return 1;
	return 0;
}
static const char *check_tr(const char *s)
{
	const char *t = ui_tr(s);
	if (t == s && looks_spanish(s)) {
		int seen = 0;
		for (int i = 0; i < nleft; i++) if (!strcmp(left[i], s)) seen = 1;
		if (!seen && nleft < 200) snprintf(left[nleft++], sizeof left[0], "%s", s);
	}
	return t;
}

void lg(const char *fmt, ...) { (void)fmt; }
void hb_alive(void) {}
static int fake_dl = 0, fake_pct = 45;
int dl_active(void) { return fake_dl; }
int dl_percent(void) { return fake_pct; }

static const char *outdir;
static const char *song_at(int i);
/* sample "now playing" for the site: NP_TITLE / NP_ARTIST / NP_LINE override it, BIGART = a raw RGB565 cover of PLAYER_ART_BIG px */
static const char *envor(const char *k, const char *d) { const char *v = getenv(k); return v && *v ? v : d; }
static void save(const char *name)
{
	char p[512]; snprintf(p, sizeof p, "%s/%s.rgb565", outdir, name);
	FILE *f = fopen(p, "wb"); if (!f) return;
	static uint16_t out[W * H];
	gfx_composed(out);	/* as the LCD shows it (the SNRGY looks move the status strip to the top) */
	fwrite(out, 2, W * H, f); fclose(f);
}

static const char *tracks[] = { "01 - The Lazy Bee", "02 - Two Cubs of the Forest and Two Cubs of the Town",
	"03 - The Flamingo Socks", "04 - The Giant Tortoise", "05 - Crossing the River", "06 - The Bald Parrot",
	"07 - The Caiman War", "08 - The Blind Doe" };
static const char *music_root[] = { "Songs", "Artists", "Albums", "Years", "Custom", "Recently added", "Most played", "History" };
static const char *artists[] = { "The Lanterns", "Paper Satellites", "June Harbor", "Blue Meridian" };
static const char *songs[] = { "Northern Lights", "Glass Rivers", "Ghost of the Harbor", "Slow Weather", "Paper Moon", "Static Bloom", "Long Way Home" };
static const char *opts[] = { "Sleep timer: 30 min", "Shuffle: on", "Repeat: all" };
static const char *games[] = { "Libbet and the Magic Floor", "Tobu Tobu Girl", "uCity" };
static const char *set_l[] = { "Sound", "Display", "Bluetooth", "Date and time", "Beep", "Sony Walkman: power saving", "Switch to Sony's Walkman", "Power", "Reset everything", "About" };
static const char *set_v[] = { "EQ off", "", "", "21:14", "off", "off", "", "", "", "" };
static const char *disp_l[] = { "Brightness", "Screen off after", "Big rows with covers", "Theme", "Always-on display", "Always-on brightness", "Status strip", "Book text size" };
static const char *disp_v[] = { "80%", "30 s", "off", "SNRGY silver", "on", "20%", "live", "medium" };
static const char *books_l[] = { "Pride and Prejudice - Jane Austen", "Moby Dick - Herman Melville", "The Time Machine - H. G. Wells", "Dracula - Bram Stoker", "Middlemarch - George Eliot", "The Odyssey - Homer", "Walden - Henry David Thoreau", "Emma - Jane Austen", "Persuasion - Jane Austen" };
static const char *books_v[] = { "37%", "", "100%", "12%", "", "", "4%", "", "" };
static char optl[8][48];
static int opta[8];
static const char *optl_label(int i) { return optl[i]; }
static const char *pw_l[] = { "Power off", "Cancel" };
static const char *games2[] = { "Libbet and the Magic Floor", "Tobu Tobu Girl", "sir-ababol-remastered", "twindragons", "freedoom1" };
static const char *games2_v[] = { "GB", "GB", "NES", "NES", "Doom" };
static const char *snd2_l[] = { "Now playing", "Now", "Equalizer", "Headphones", "Voice", "Even volume", "Sony effects", "Max. battery", "Sony DSP" };
static const char *snd2_v[] = { "", "max. battery", "Custom", "effects", "1.25x+", "off", "off", "on", "on" };
static const char *seq_l[] = { "Preset", "Clear Bass", "  400 Hz", "  1 kHz", "  2,5 kHz", "  6,3 kHz", "  16 kHz", "Advanced EQ" };
static const char *seq_v[] = { "Custom", "+2", "+1", "0", "-1", "+1", "+2", "off" };
static const char *snd_l[] = { "Equalizer", "Preset", "  60 Hz", "  250 Hz", "  1 kHz", "  4 kHz", "  12 kHz", "Bass boost", "Wide stereo" };
static const char *snd_v[] = { "on", "Rock", "+4 dB", "+2 dB", "-1 dB", "+2 dB", "+4 dB", "+3 dB", "on" };

static const char *bt_l[] = { "Connect: Speaker", "Find a new device", "Turn Bluetooth off", "Receiver mode (from the phone)" };
static const char *al_l[] = { "Alarm", "Time", "Ring with" };
static const char *al_v[] = { "on", "07:30", "last played" };
static const char *bo_l[] = { "Sleep timer: 30 min", "Speed: 1.50x" };
static const char *albums[] = { "Lowlands (Deluxe Edition)", "Blue Hour", "Harbor Lights", "Paper Kings", "The Long Road" };
static uint16_t thumb28[28 * 28];
static const uint16_t *bigpx;
static struct img bigthumb(int i) { struct img im = { 60, 60, bigpx + (i % 4) * 0 }; if (i == 3) im.w = 0; return im; }
static struct img album_thumb(int i) { struct img im = { 28, 28, thumb28 }; if (i > 2) im.w = 0; return im; }
static const char **cur;
static const char *lab(int i) { return cur[i]; }
static int mark2(int i) { return i == 2; }
static const char **curv;
static const char *val(int i) { return curv[i]; }

static const uint16_t *gthumb_px, *ethumb_px;
static struct img gthumb(int i) { struct img im = { GRID_TH, GRID_TH, gthumb_px + (size_t)(i % 16) * GRID_TH * GRID_TH }; if (i == 13) im.w = 0; return im; }
static struct img gthumb_books(int i) { struct img im = { GRID_TH, GRID_TH, gthumb_px + (size_t)((i + 5) % 16) * GRID_TH * GRID_TH }; if (i == 9) im.w = 0; return im; }
static struct img gthumb_pods(int i) { struct img im = { GRID_TH, GRID_TH, gthumb_px + (size_t)((i * 3 + 2) % 16) * GRID_TH * GRID_TH }; return im; }
static const char *badge_books(int i) { return i == 9 ? "TXT" : "EPUB"; }
static uint16_t game_px[12][GRID_TH * GRID_TH]; static int game_ok[12];
static struct img gthumb_games(int i) { struct img im = { 0, 0, 0 }; if (i < 12 && game_ok[i]) { im.w = im.h = GRID_TH; im.px = game_px[i]; } return im; }
static const char *badge_games(int i) { return i < 8 ? "GB" : i < 10 ? "NES" : i < 11 ? "GBA" : "DOOM"; }
static struct img ethumb(int i) { (void)i; struct img im = { EP_THUMB, EP_THUMB, ethumb_px }; return im; }
static int epstate(int i) { return i < 2 ? 1 : i >= 3 ? 2 : 0; }
static int epprog(int i) { return i == 2 ? 62 : -1; }
static const char *song_at(int i) { return i >= 0 && i < 7 ? songs[i] : ""; }
int main(int argc, char **argv)
{
	if (argc < 3) return 1;
	outdir = argv[2];
	gfx_open();
	printf("res %d\n", gfx_load_res(argv[1]));
	if (argc > 4 && !strcmp(argv[4], "en")) { ui_lang_set(1); gfx_tr = check_tr; }
	if (argc > 5) ui_theme_set(atoi(argv[5]));	/* look: 0 Sony, 1 SNRGY silver, 2 SNRGY black */
	ui_st.batt = 72;
	if (getenv("COVERTEST")) {	/* image_fit on a file: the reader's cover page sizes */
		FILE *f = fopen(getenv("COVERTEST"), "rb"); static unsigned char d[4 << 20]; size_t n = f ? fread(d, 1, sizeof d, f) : 0; if (f) fclose(f);
		static uint16_t px[304 * 258]; int w = 0, h = 0;
		int ok = image_fit(d, n, px, W - 16, 274 - 16, &w, &h);
		printf("fit %d -> %dx%d\n", ok, w, h);
		for (int i = 0; i < W * H; i++) fb[i] = 0xEF3B;
		for (int y = 0; y < h; y++) memcpy(fb + (8 + y) * W + (W - w) / 2, px + y * w, w * 2);
		save("cover_test");
		return 0;
	}
	if (getenv("MEASURE")) {	/* widths of fixed texts (layout checks) */
		const char *t[] = { "√", "π", "ʸ", "×", "÷", "±", "²", "½", "x^y", "17.11.2026", "23:59", "up/down: change", "left/right: day, month, year, hour, min", "PLAY: save", "NW-A91x homebrew", "NWZ-A820 homebrew", "Version 1.1", "2026-11-18", "Free: 23,4 GB", "Settings: 512,3 MB", "License: GPL-2.0", "libmad · FAAD2 · lwIP · Sonic", "gnuboy · Mbed TLS · TJpgDec", "left/right: h / min" };
		for (unsigned i = 0; i < sizeof t / sizeof t[0]; i++) printf("%3d %3d  %s\n", gfx_text_w(t[i], 1), gfx_text_w(t[i], 2), t[i]);
		return 0;
	}

	int fr[HOME_SLOTS];
	for (int i = 0; i < HOME_SLOTS; i++) fr[i] = 8;
	ui_pod_new = 3;
	fr[4] = 0; scr_home(4, fr, 0); save("01_home_musica");
	ui_home_tab = 2; scr_home(4, fr, 0); save("01b_home_reanudar"); ui_home_tab = 0;
	ui_st.playing = 1; ui_st.np_title = envor("NP_TITLE", "Northern Lights"); ui_st.np_artist = envor("NP_ARTIST", "The Lanterns");
	fr[4] = 8; fr[1] = 0; scr_home(1, fr, "Northern Lights"); save("02_home_audiolibros_sonando");
	fr[1] = 4; fr[2] = 4; scr_home(2, fr, "Northern Lights"); save("03_home_animacion_mitad");
	fr[1] = 8; fr[2] = 8; fr[6] = 0; scr_home(6, fr, "Northern Lights"); save("04_home_bluetooth");
	fr[6] = 8; fr[8] = 0; scr_home(8, fr, "Northern Lights"); save("04b_home_ajustes");
	ui_st.np_artist = 0;
	struct list_view st = { "Settings", 10, 0, 0, lab, val, 0, LI_NONE, 0, 0, 0, -1 };
	cur = set_l; curv = set_v; scr_list(&st); save("04c_ajustes");
	{ struct list_view dv = { "Display", 8, 3, 0, lab, val, 0, LI_NONE, 0, 0, 0, -1 }; cur = disp_l; curv = disp_v; scr_list(&dv); save("04j_pantalla"); }
	scr_message("Power", "Keep holding OPTION to power off...", ""); save("04k_apagar");	/* OPTION held 1.5 s; at 4 s it powers off */
	/* OPTION inside each menu (ctxopt.c builds the same rows as on the device) */
	{ static const char *const kname[] = { "", "30_opciones_musica", "31_opciones_albumes", "32_opciones_audiolibros", "33_opciones_libros", "34_opciones_juegos" };
	  struct opt_state os = { 1, 0, 1, 0, 0, 125, 30, 1, 0 };
	  for (int k = OPT_MUSIC; k <= OPT_GAMES; k++) {
		struct list_view ov = { "Options", 0, 0, 0, optl_label, 0, 0, LI_NONE, 0, 0, 0, -1 };
		ov.n = opt_rows(k, &os, optl, opta);
		scr_list(&ov); save(kname[k]);
	  } }
	{ struct list_view bl = { "Books", 9, 0, 0, lab, val, 0, LI_NONE, 0, 0, 0, -1 }; cur = books_l; curv = books_v; scr_list(&bl); save("21a_libros"); }
	struct list_view sn = { "Sound", 9, 1, 0, lab, val, 0, LI_NONE, 0, 0, 0, -1 };
	cur = snd_l; curv = snd_v; scr_list(&sn); save("04d_sonido");
	struct list_view sq = { "Sound", 9, 1, 0, lab, val, 0, LI_NONE, 0, 0, 0, -1 };
	cur = snd2_l; curv = snd2_v; scr_list(&sq); save("04e_sonido_unificado");
	struct list_view se = { "Equalizer", 8, 1, 0, lab, val, 0, LI_NONE, 0, 0, 0, -1 };
	cur = seq_l; curv = seq_v; scr_list(&se); save("04f_ecualizador_sony");
	{	/* big rows (Settings > Display > Big rows with covers) */
		static uint16_t big[4][60 * 60];
		for (int k = 0; k < 4; k++) for (int y = 0; y < 60; y++) for (int x = 0; x < 60; x++)
			big[k][y * 60 + x] = RGB(40 + k * 50 + x, 60 + y * 2, 180 - k * 40);
		static const char *al[] = { "Lowlands (Deluxe Edition)", "Blue Hour", "Harbor Lights", "Paper Kings", "The Long Road" };
		static const char *av[] = { "14 songs", "13 songs", "12 songs", "10 songs", "13 songs" };
		cur = al; curv = av;
		struct list_view bl = { "Albums", 5, 1, 0, lab, val, 0, LI_NONE, 0, 0, bigthumb, -1 };
		bl.big = 1; bigpx = big[0];
		scr_list(&bl); save("06c_albumes_grandes");
	}
	{
		static const char *nm[7] = { "Effects off", "Heavy", "Pop", "Jazz", "Unique", "Custom", "Advanced EQ (processor)" };
		int z[5] = { 0, 0, 0, 0, 0 }, heavy[5] = { 1, -1, 0, 1, 1 }, cus[5] = { 1, 0, -1, 1, 2 };
		scr_sony_eq(nm, 7, 0, 0, 0, 0, z, -1, 1); save("04g_eq_sony_off");
		scr_sony_eq(nm, 7, 1, 0, 0, 1, heavy, -1, 0); save("04h_eq_sony_heavy");
		scr_sony_eq(nm, 7, 5, 1, 5, 2, cus, 3, 0); save("04i_eq_sony_editando");
	}

	struct list_view v = { "Music", 8, 2, 0, lab, 0, 0, LI_FOLDER, 0, 0, 0, -1 };
	cur = music_root; scr_list(&v); save("05_musica");
	{ static const char *dec[] = { "2020s", "2010s", "2000s", "1990s", "1980s", "1970s", "1960s" };
	  static const char *decv[] = { "18", "41", "36", "52", "23", "17", "6" };
	  struct list_view y = { "Years", 7, 3, 0, lab, val, 0, LI_FOLDER, 0, 0, 0, -1 }; cur = dec; curv = decv; scr_list(&y); save("05b_anos"); }
	{ static const char *q[] = { "Northern Lights", "Glass Rivers", "Ghost of the Harbor", "Slow Weather", "Paper Moon", "Static Bloom", "Long Way Home", "Blue Hour" };
	  struct list_view qv = { "Queue", 8, 3, 0, lab, 0, mark2, LI_TRACK, 0, 0, 0, -1 }; qv.ncase = 1; cur = q; scr_list(&qv); save("07c_cola");
	  struct opt_state qs = { 0 }; qs.np = qs.np_music = 1; qs.sort_set = 2; qs.repeat = 1; qs.has_grid = 1;
	  struct list_view ov = { "Options", 0, 2, 0, optl_label, 0, 0, LI_NONE, 0, 0, 0, -1 };
	  ov.n = opt_rows(OPT_ALBUMS, &qs, optl, opta); scr_list(&ov); save("31b_opciones_albumes_orden"); }
	v.title = "Artists"; v.n = 4; v.sel = 0; cur = artists; scr_list(&v); save("06_artistas");
	v.title = "Lowlands (Deluxe Edition)"; v.n = 7; v.sel = 2; cur = songs; v.icon = LI_TRACK; scr_list(&v); save("07_canciones");
	{ static const char *many[] = { "After the Storm", "All the Way Down", "Amber Skies", "Before the Tide", "Blue Hour", "Borrowed Time", "Brand New Morning", "Bright Static", "Broken Compass", "Burning Slow", "Calm Water", "Coming Home" };
	  struct list_view m = { "All songs", 12, 3, 0, lab, 0, 0, LI_TRACK, 0, 40, 0, -1 }; cur = many; scr_list(&m); save("07b_todas_marquee"); }

	static uint16_t art[PLAYER_ART * PLAYER_ART];
	struct player_view p = { "Songs", envor("NP_TITLE", "Ghost of the Harbor"), envor("NP_LINE", "The Lanterns - Lowlands (Deluxe Edition)"), 2, 14, 71, 233, 0, 14, 20, 0, "", { 0, 0, 0 } };
	p.genre = "Alternative"; p.year = "2010";
	if (argc > 3 && argv[3][0] && cover_load(argv[3], art, PLAYER_ART)) { p.art.w = p.art.h = PLAYER_ART; p.art.px = art; printf("cover ok\n"); }
	p.qtitle = song_at; p.ntr = 7;	/* the queue under the cover (SNRGY) */
	ui_st.np_title = envor("NP_TITLE", "Ghost of the Harbor"); ui_st.np_artist = envor("NP_ARTIST", "The Lanterns"); ui_st.np_idx = 2; ui_st.np_n = 7; ui_st.np_sec = 71; ui_st.np_total = 233;
	static uint16_t big_art[PLAYER_ART_BIG * PLAYER_ART_BIG];	/* SNRGY: an invented gradient cover at the big size */
	if (ui_theme) { for (int y = 0; y < PLAYER_ART_BIG; y++) for (int x = 0; x < PLAYER_ART_BIG; x++) { int d = (x - 150) * (x - 150) + (y - 90) * (y - 90); int t = d > 40000 ? 0 : 255 - d * 255 / 40000; big_art[y * PLAYER_ART_BIG + x] = RGB(40 + t * 3 / 4, 55 + t / 2, 72 + t / 6); }
	  p.art.w = p.art.h = PLAYER_ART_BIG; p.art.px = big_art;
	  FILE *bf = getenv("BIGART") ? fopen(getenv("BIGART"), "rb") : 0;
	  if (bf) { if (fread(big_art, 2, PLAYER_ART_BIG * PLAYER_ART_BIG, bf) != PLAYER_ART_BIG * PLAYER_ART_BIG) printf("BIGART short\n"); fclose(bf); } }
	scr_player(&p, 1); save("08_reproduciendo_musica");
	{ struct img keep = p.art; p.art.w = 0; scr_player(&p, 1); save("08g_no_cover"); p.art = keep; }
	scr_poweroff(); save("52_power_off");
	p.press_btn = 3; p.press_scale = 780; scr_player(&p, 1); save("08i_pressed_next"); p.press_btn = 0; p.press_scale = 0;
	p.browsing = 1; p.cursor = 4; p.shuffle = 0; p.repeat = 1;
	scr_player(&p, 1); save("08c_reproduciendo_lista");
	p.browsing = 0; p.repeat = 0;
	{	/* the reader: an original sample page (reader.c, READER_SHOT); portrait pages with the compact strip */
		extern void reader_shot(const char *title, const char *author, const char *text);
		int rot_keep = gfx_rot; if (ui_theme) { ui_strip_compact = 1; gfx_rot = STRIP_COMPACT_H; }
		reader_shot("The Harbour Clock", "M. Ostberg",
			"\1Chapter One\n"
			"The clock above the harbour office had run four minutes slow for as long as anyone in the town could remember, and nobody had ever thought to correct it. The ferries kept their own time, the fishermen kept the tide's, and the children kept whatever time the bells at the school decided to keep.\n"
			"Ines noticed it on the first morning, standing on the quay with her suitcase between her feet. She checked her watch twice, then a third time, and finally decided that the town was simply living a little behind the rest of the world.\n"
			"It suited her. She had come here to be a little behind.");
		save("21_libro");
		static const char *sample = "\1Chapter One\nThe clock above the harbour office had run four minutes slow for as long as anyone in the town could remember, and nobody had ever thought to correct it. The ferries kept their own time, the fishermen kept the tide's, and the children kept whatever time the bells at the school decided to keep.";
		ui_book_size = 3; reader_shot("The Harbour Clock", "M. Ostberg", sample); save("21c_libro_grande");
		{ static char longer[2048]; snprintf(longer, sizeof longer, "%s %s %s", sample, "Ines noticed it on the first morning, standing on the quay with her suitcase between her feet. She checked her watch twice, then a third time, and finally decided the clock was right and the rest of the world was hurrying.", "It suited her. She had come here to be a little behind, and the town seemed happy to let her.");
		  ui_book_size = 1; reader_shot("The Harbour Clock", "M. Ostberg", longer); save("21f_libro_medio_lleno"); }
		ui_book_size = 1; ui_book_font = 1; reader_shot("The Harbour Clock", "M. Ostberg", sample); save("21d_libro_charis");
		ui_book_font = 2; reader_shot("The Harbour Clock", "M. Ostberg", sample); save("21e_libro_merriweather"); ui_book_font = 0;
		ui_strip_compact = 0; gfx_rot = rot_keep;
		ui_book_size = 1; ui_book_land = 1; { int r = gfx_rot; gfx_rot = 0; reader_shot("The Harbour Clock", "M. Ostberg", sample); save("21b_libro_horizontal"); gfx_rot = r; } ui_book_land = 0;
	}
	if (ui_theme) {	/* the strip: a long title scrolling, and the always-on display */
		const char *ot = ui_st.np_title; ui_st.np_title = "A Very Long Song Title That Has To Scroll";
		scr_player(&p, 1); scr_strip_marquee(0); scr_strip_marquee(4.5); scr_strip(); save("08e_titulo_largo");
		ui_aod_now = 1; scr_aod(); save("08f_siempre_activa"); ui_aod_now = 0;
		ui_st.np_title = ot; scr_strip_marquee(10);
	}
	p.paused = 1; p.sleep_left = 30; ui_st.np_sleep = 30; ui_st.bt = 1; p.out = "BT"; ui_st.playing = 2;
	scr_player(&p, 1); save("09_pausa_timer_bt");
	p.paused = 0; ui_st.playing = 1; scr_player(&p, 1); scr_volume(6, 30); save("10_volumen");
	struct list_view o = { "Options", 3, 0, 0, lab, 0, 0, LI_NONE, 0, 0, 0, -1 };
	cur = opts; scr_list(&o); save("11_opciones");

	struct player_view b = { "M. Ostberg - Stories of the Forest", "03 - The Flamingo Socks", "M. Ostberg - Stories of the Forest", 2, 8, 191, 647, 0, 14, 20, 0, "", { 0, 0, 0 } };
	ui_st.bt = 0; scr_player(&b, 1); save("12_audiolibro");
	struct list_view t = { "M. Ostberg - Stories of the Forest", 8, 2, 0, lab, 0, mark2, LI_TRACK, 0, 0, 0, -1 };
	cur = tracks; scr_list(&t); save("13_capitulos");
	scr_player(&b, 1); scr_toast("Bluetooth disconnected"); save("14_aviso");

	/* new menus */
	struct list_view bl = { "BT: Speaker", 4, 3, 0, lab, 0, 0, LI_NONE, 0, 0, 0, -1 };
	cur = bt_l; scr_list(&bl); save("14b_bluetooth_receptor");
	scr_message("Bluetooth receiver", "On the phone, find the Walkman (NW-A829) and connect. PIN: 0000", "Waiting for a connection...");
	gfx_text_center(W / 2, 270, "173 s", C_GREY, 1); save("14c_receptor_esperando");
	scr_message("Bluetooth receiver", "Playing from the phone", "");
	gfx_text_center(W / 2, 270, "Vol 70%   BACK: stop", C_GREY, 1); save("14d_receptor_sonando");
	struct list_view al = { "Alarm", 3, 1, 0, lab, val, 0, LI_NONE, 0, 0, 0, -1 };
	cur = al_l; curv = al_v; scr_list(&al); save("20b_despertador");
	scr_screen("Alarm");
	gfx_text_center(W / 2, 120, "07:30", C_WHITE, 2); gfx_fill(78, 160, 34, 3, C_ORANGE);
	gfx_text_center(W / 2, 200, "up/down: change", C_GREY, 1); gfx_text_center(W / 2, 222, "left/right: h / min", C_GREY, 1); gfx_text_center(W / 2, 244, "PLAY: save", C_GREY, 1);
	save("20c_despertador_hora");
	scr_message("Alarm", "05 - Crossing the River", "any key: continue");
	gfx_text_center(W / 2, 60, "07:30", C_ORANGE, 2); save("20d_despertador_sonando");
	struct list_view bo = { "Options", 2, 1, 0, lab, 0, 0, LI_NONE, 0, 0, 0, -1 };
	cur = bo_l; scr_list(&bo); save("11b_opciones_audiolibro");
	if (art[0] || art[1]) { for (int y = 0; y < 28; y++) for (int x = 0; x < 28; x++) thumb28[y * 28 + x] = art[(y * PLAYER_ART / 28) * PLAYER_ART + x * PLAYER_ART / 28]; }
	struct list_view ab = { "Albums", 5, 0, 0, lab, 0, 0, LI_NONE, 0, 0, album_thumb, -1 };
	cur = albums; scr_list(&ab); save("06b_albumes_miniaturas");
	struct list_view g = { "Games", 5, 4, 0, lab, val, 0, LI_NONE, 0, 0, 0, -1 };
	cur = games2; curv = games2_v; scr_list(&g); save("15_juegos");
	/* lyrics view */
	struct player_view lv = { "Songs", envor("NP_TITLE", "Ghost of the Harbor"), envor("NP_LINE", "The Lanterns - Lowlands"), 2, 14, 71, 233, 0, 14, 20, 0, "", { 0, 0, 0 }, 100, 1, "lights across the water", "carry me home tonight", "down the long road, the long road" };
	scr_player(&lv, 1); save("08b_letras");
	struct player_view bv = { "M. Ostberg - Stories of the Forest", "03 - The Flamingo Socks", "M. Ostberg - Stories of the Forest", 2, 8, 191, 647, 0, 14, 20, 0, "", { 0, 0, 0 }, 150, 0, 0, 0, 0 };
	scr_player(&bv, 1); save("12b_audiolibro_1.5x");
	struct player_view pc = { "Podcasts", "EP#247 | Why Old Movies Still Look Great", "The Weekly Signal", 0, 3, 1260, 3700, 1, 14, 20, 15, "BT", { 0, 0, 0 }, 100, 0, 0, 0, 0, 0, "2/5 · Sponsor break" };
	pc.meta = 1; pc.date = "12 jun 2026";
	ui_st.playing = 2; scr_player(&pc, 1); save("12c_podcast_capitulos"); ui_st.playing = 1;
	pc.chap = 0; pc.sleep_left = 0; scr_player(&pc, 1); save("12d_podcast_sin_capitulos");
	/* in-game menu (common/game_i18n.h, as gnuboy / gba draw it): 8 rows with Buttons and Restart */
	{
		static const char *it[] = { "Resume", "Save state", "Load state", "Screen: rotated", "Buttons: PLAY = A", "Turbo (HOLD): 2x", "Restart game", "Quit game" };
		game_menu_draw(it, 8, 3, "State saved", "59.7 fps");
		save("16_menu_del_juego");
	}
		scr_downloads("Reading Podnews (3/3)", "48 KB · 41 KB/s · 2 episodes..", 1, 1, 0, 0, 0, 0);
	save("29b_leyendo_feed");
	scr_progress("New episodes", 2, 4, "Connecting to the phone", 12, 1, "Bluetooth tethering must be on on the phone");
	save("29_buscar_progreso");
	/* podcast downloads */
	{
		static const char *pod_l[] = { "Check for new", "The Weekly Signal", "History Hour" };
		static const char *pod_v[] = { "1/3 · 45%", "", "" };
		fake_dl = 1; ui_st.playing = 1;
		struct list_view pv = { "Podcasts", 3, 0, 0, lab, val, 0, LI_FOLDER, 0, 0, 0, -1 };
		cur = pod_l; curv = pod_v; scr_list(&pv); save("30_podcasts_descargando");
		struct dl_row rows[] = {
			{ "EP#247 | Why Old Movies Still Look Great", "The Weekly Signal", 25400000, 55714376, 1 },
			{ "The Bronze Age Collapse (1177 BC)", "History Hour", 0, 80074477, 0 },
			{ "The Manhattan Project (1942)", "History Hour", 0, 71200000, 0 },
		};
		scr_downloads("Downloading 1 of 3", "", 1, 0, rows, 3, 0, 58);
		save("31_descargas");
		rows[0].st = 2; rows[0].got = rows[0].total; rows[1].st = 1; rows[1].got = 12000000; fake_pct = 15;
		scr_downloads("Downloading 2 of 3", "", 1, 0, rows, 3, 0, 61);
		save("32_descargas_2");
		rows[1].st = 2; rows[1].got = rows[1].total; rows[2].st = 3; rows[2].got = 3000000; fake_dl = 0;
		scr_downloads("2 new episodes", "", 0, 0, rows, 3, 0, 0);
		save("33_descargas_fin");
		struct dl_row many[6];
		for (int i = 0; i < 6; i++) { many[i] = rows[i % 3]; many[i].st = i < 2 ? 2 : i == 2 ? 1 : 0; many[i].got = i < 2 ? many[i].total : i == 2 ? 30000000 : 0; }
		scr_downloads("Downloading 3 of 6", "131 kB/s · 22 min", 1, 0, many, 6, 1, 131);
		save("34_descargas_scroll");
	}
	{ struct focus_view fv = { 1122, 1500, 0, "brown noise", "bell every 5 min" }; fake_dl = 0; scr_focus(&fv); save("17_modo_foco"); }
	{ struct calc_view cv = { "1234.5", "1200 + 34.5 =", 19, 0, 1 }; scr_calc(&cv); save("18_calculator"); cv.sci = 1; cv.sel = 12; cv.value = "0.5"; cv.expr = "sin(30) ="; scr_calc(&cv); save("18b_scientific"); }
	scr_info("Always-on display", "When the screen times out, the status strip at the top stays lit: time, battery and what is playing."); save("19_info");
	scr_info("Sony Walkman: power saving", "Experimental: Sony's own firmware runs at half the processor clock. Menus are slower, the battery lasts longer. Applies the next time you switch to Sony."); save("19b_info_long");
	{	/* mosaic of albums and episode rows */
		static uint16_t g[9][GRID_TH * GRID_TH], e[EP_THUMB * EP_THUMB];
		for (int k = 0; k < 9; k++) for (int y = 0; y < GRID_TH; y++) for (int x = 0; x < GRID_TH; x++) g[k][y * GRID_TH + x] = RGB(30 + k * 25, 60 + y, 200 - k * 20);
		for (int y = 0; y < EP_THUMB; y++) for (int x = 0; x < EP_THUMB; x++) e[y * EP_THUMB + x] = RGB(40 + x * 3, 30, 90 + y * 2);
		gthumb_px = g[0]; ethumb_px = e;
		static const char *al[] = { "Blue Hour", "Lowlands", "Harbor Lights", "Paper Kings", "The Long Road", "Open Sky", "First Light", "Live in Lisbon", "Live at the Hall", "Extra" };
		static const char *av[] = { "13 songs", "14 songs", "12 songs", "10 songs", "13 songs", "12 songs", "11 songs", "20 songs", "18 songs", "5 songs" };
		cur = al; curv = av;
		struct list_view gv = { "Albums", 10, 1, 0, lab, val, 0, LI_NONE, 0, 0, gthumb, -1 };
		gv.grid = 1; scr_list(&gv); save("06d_albumes_mosaico");
	}
	{	/* grid view (2026-11-30): home 3x3, then 4-column grids with the caption line */
		static uint16_t tiles[16][GRID_TH * GRID_TH];
		static const int hue[16][3] = { {200,70,60},{40,90,170},{230,170,40},{30,140,110},{150,50,140},{90,90,95},{220,110,150},{60,170,200},
			{170,40,40},{240,220,200},{20,40,90},{120,160,60},{250,130,30},{80,30,120},{200,200,210},{10,90,80} };
		for (int k = 0; k < 16; k++) for (int y = 0; y < GRID_TH; y++) for (int x = 0; x < GRID_TH; x++) {
			int t = (x + y) * 100 / (2 * GRID_TH), ring = ((x - 28) * (x - 28) + (y - 24) * (y - 24)) < 260 + k * 30;
			int rr = hue[k][0] * (140 - t) / 140, gg = hue[k][1] * (140 - t) / 140, bb = hue[k][2] * (140 - t) / 140;
			if (ring && k % 3 == 0) { rr = 255 - rr / 2; gg = 255 - gg / 2; bb = 255 - bb / 2; }
			if (k % 4 == 1 && (y / 7) % 2) { rr = rr * 3 / 4; gg = gg * 3 / 4; bb = bb * 3 / 4; }
			tiles[k][y * GRID_TH + x] = RGB(rr, gg, bb);
		}
		FILE *bf = getenv("BIGART") ? fopen(getenv("BIGART"), "rb") : 0;	/* the site's cover on the first tile */
		if (bf) { static uint16_t big[PLAYER_ART_BIG * PLAYER_ART_BIG]; if (fread(big, 2, PLAYER_ART_BIG * PLAYER_ART_BIG, bf) == PLAYER_ART_BIG * PLAYER_ART_BIG)
			for (int y = 0; y < GRID_TH; y++) for (int x = 0; x < GRID_TH; x++) tiles[0][y * GRID_TH + x] = big[(y * PLAYER_ART_BIG / GRID_TH) * PLAYER_ART_BIG + x * PLAYER_ART_BIG / GRID_TH]; fclose(bf); }
		gthumb_px = tiles[0];
		int fh[HOME_SLOTS]; for (int i = 0; i < HOME_SLOTS; i++) fh[i] = 8;
		ui_grid_home = 1; ui_home_tab = 0; scr_home(4, fh, 0); save("60_home_grid"); scr_home(HOME_CALC, fh, 0); save("60b_home_grid_calc"); ui_grid_home = 0;
		const char *gal[] = { envor("NP_TITLE", "Pleasant Serenity"), "Blue Hour", "Lowlands", "Harbor Lights", "Paper Kings", "The Long Road", "Open Sky", "First Light",
			"Live in Lisbon", "Static Bloom", "Northern Lights", "Slow Weather", "Glass Rivers", "Paper Moon", "Long Way Home", "Calm Water", "Coming Home", "Bright Static" };
		static const char *gcap[] = { "Pleasant Serenity · Vangelis Angelopoulos Trio · 2024", "Blue Hour · June Harbor · 2019", "Lowlands (Deluxe Edition) · The Lanterns · 2012",
			"Harbor Lights · Blue Meridian · 1998", "Paper Kings · Paper Satellites · 2005", "The Long Road · The Lanterns · 2016", "Open Sky · June Harbor · 2021",
			"First Light · Blue Meridian · 1994", "Live in Lisbon · The Lanterns · 2018", "Static Bloom · Paper Satellites · 2009", "Northern Lights · June Harbor · 2014",
			"Slow Weather · Blue Meridian · 1991", "Glass Rivers · The Lanterns · 2010", "Paper Moon · Paper Satellites · 2003", "Long Way Home · June Harbor · 2022",
			"Calm Water · Blue Meridian · 1996", "Coming Home · The Lanterns · 2020", "Bright Static · Paper Satellites · 2007" };
		cur = gal; curv = gcap;
		struct list_view g4 = { "Albums", 18, 0, 0, lab, 0, 0, LI_NONE, 0, 0, gthumb, -1 };
		g4.grid = 1; g4.ncase = 1; g4.caption = val; scr_list(&g4); save("61_albums_grid");
		g4.sel = 2; g4.scroll = 60; scr_list(&g4); save("61b_albums_grid_scroll");
		static const char *ycap[] = { "Harbor Lights · Blue Meridian · 1998", "First Light · Blue Meridian · 1994", "Slow Weather · Blue Meridian · 1991", "Calm Water · Blue Meridian · 1996", "Rain Songs · June Harbor · 1999", "Night Bus · The Lanterns · 1993" };
		struct list_view gy = { "1990s", 6, 0, 0, lab, 0, 0, LI_NONE, 0, 0, gthumb, -1 };
		curv = ycap; gy.grid = 1; gy.ncase = 1; gy.caption = val; scr_list(&gy); save("62_years_grid");
		static const char *bl[] = { "Pride and Prejudice", "Moby Dick", "The Time Machine", "Dracula", "Middlemarch", "The Odyssey", "Walden", "Emma", "Persuasion", "Notes" };
		static const char *bc[] = { "Pride and Prejudice · Jane Austen · 1813", "Moby Dick · Herman Melville · 1851", "The Time Machine · H. G. Wells · 1895", "Dracula · Bram Stoker · 1897",
			"Middlemarch · George Eliot · 1871", "The Odyssey · Homer", "Walden · Henry David Thoreau · 1854", "Emma · Jane Austen · 1815", "Persuasion · Jane Austen · 1817", "Notes" };
		static const char *bb[] = { "EPUB", "EPUB", "EPUB", "EPUB", "EPUB", "EPUB", "EPUB", "EPUB", "EPUB", "TXT" };
		cur = bl; curv = bc;
		struct list_view gb = { "Books", 10, 3, 0, lab, 0, 0, LI_NONE, 0, 0, gthumb_books, -1 };
		gb.grid = 1; gb.ncase = 1; gb.caption = val; gb.badge = badge_books; gb.badge_icon = TILE_ICON_BOOKS; scr_list(&gb); save("63_books_grid");
		static const char *gl[] = { "Libbet and the Magic Floor", "Tobu Tobu Girl Deluxe", "2048", "Rex Runner", "Snake", "CrossConnect", "Geometrix", "Petris", "Thwaite", "Concentration Room", "uCity Advance", "freedoom1" };
		static const char *gc[] = { "Libbet and the Magic Floor · GB", "Tobu Tobu Girl Deluxe · GB", "2048 · GB", "Rex Runner · GB", "Snake · GB", "CrossConnect · GB", "Geometrix · GB", "Petris · GB", "Thwaite · NES", "Concentration Room · NES", "uCity Advance · GBA", "freedoom1 · Doom" };
		cur = gl; curv = gc;
		{	/* GAMEART = a folder with the games' JPEGs ("Name.jpg", NES/ GBA/ Doom/ subfolders): their title screens */
			static const char *gf[] = { "Libbet and the Magic Floor", "Tobu Tobu Girl DX", "2048", "Rex Runner", "Snake", "CrossConnect", "Geometrix", "Petris", "NES/Thwaite", "NES/Concentration Room", "GBA/uCity Advance", "Doom/freedoom1" };
			const char *ga = getenv("GAMEART");
			for (int k = 0; k < 12; k++) { char pth[512]; snprintf(pth, sizeof pth, "%s/%s.jpg", ga ? ga : ".", gf[k]); game_ok[k] = ga && cover_decode_file(pth, game_px[k], GRID_TH); }
		}
		struct list_view gg = { "Games", 12, 1, 0, lab, 0, 0, LI_NONE, 0, 0, gthumb_games, -1 };
		gg.grid = 1; gg.ncase = 1; gg.caption = val; gg.badge = badge_games; gg.badge_icon = TILE_ICON_GAMES; scr_list(&gg); save("64_games_grid");
		gg.thumb = 0; scr_list(&gg); save("64b_games_grid_noart");
		static const char *pl[] = { "The Weekly Signal", "History Hour", "Historias Breves", "Moby Dick (audiobook)", "The Hobbit", "Meditations" };
		static const char *pc[] = { "The Weekly Signal · 2024", "History Hour · 2023", "Historias Breves · 2022", "Moby Dick (audiobook) · 2015", "The Hobbit · 2012", "Meditations · 2019" };
		cur = pl; curv = pc;
		struct list_view gp = { "Pods & Audiobooks", 6, 0, 0, lab, 0, 0, LI_NONE, 0, 0, gthumb_pods, -1 };
		gp.grid = 1; gp.ncase = 1; gp.caption = val; scr_list(&gp); save("65_pods_grid");
		static const char *et[] = { "EP#249 How a Film Score Is Recorded", "EP#248 Our First Week in the New Studio", "EP#247 Why Old Movies Still Look Great", "EP#246 Building a Set from Scratch", "EP#245 The Sound of Space", "EP#244 Old" };
		static const char *ev[] = { "25 Jun · 1 h 12 min", "12 Jun · 58 min", "22 min left", "played", "played", "played" };
		cur = et; curv = ev;
		struct list_view ep = { "The Weekly Signal", 6, 1, 0, lab, val, mark2, LI_TRACK, 0, 0, ethumb, -1 };
		ep.ep = 1; ep.state = epstate; ep.progress = epprog; scr_list(&ep); save("13b_episodios_portadas");
		static const char *sl[] = { "Check for new", "The Weekly Signal", "History Hour" };
		static const char *sv[] = { "from the phone", "2 new of 5", "7 episodes" };
		cur = sl; curv = sv;
		struct list_view sh = { "Podcasts", 3, 1, 0, lab, val, 0, LI_FOLDER, 0, 0, ethumb, -1 };
		sh.ep = 1; scr_list(&sh); save("13c_podcasts_programas");
	}
	{	/* podcasts: keyboard, search results, a show's card, its episodes; settings; first run */
		scr_keyboard("Find a podcast", "", "Podcast name", "Search", 0, 0, 0, 0); save("40_teclado");
		scr_keyboard("Find a podcast", "Se regalan dudas", "Podcast name", "Search", 1, 0, 2, 0); save("40b_teclado_123");
		static const char *rl[] = { "The Weekly Signal", "Historias breves", "History Hour" };
		static const char *rv[] = { "Signal Media \xc2\xb7 250 episodes", "Following", "A. Rivera \xc2\xb7 1 episode" };
		cur = rl; curv = rv;
		struct list_view r = { .title = "\"signal\"", .n = 3, .label = lab, .value = val, .thumb = ethumb, .ep = 1, .bar_y = -1 };
		scr_list(&r); save("41_resultados");
		const char *it[] = { "Follow this podcast", "Episodes" };
		struct img none = { 0, 0, 0 };
		scr_pod_show("The Weekly Signal", "Signal Media", "250 episodes \xc2\xb7 TV & Film", none, it, 2, 0); save("42_ficha");
		const char *it2[] = { "Get new episodes", "Episodes", "Unfollow" };
		scr_pod_show("The Weekly Signal", "Signal Media", "Following \xc2\xb7 250 episodes", none, it2, 3, 2); save("42b_ficha_seguido");
		static const char *el[] = { "EP#249 How a Film Score Is Recorded", "EP#248 Our First Week in the New Studio" };
		static const char *ev2[] = { "25 Jun \xc2\xb7 58 MB", "12 Jun \xc2\xb7 on the Walkman" };
		cur = el; curv = ev2;
		struct list_view e2 = { .title = "The Weekly Signal", .n = 2, .label = lab, .value = val, .thumb = ethumb, .ep = 1, .bar_y = -1 };
		scr_list(&e2); save("43_episodios_feed");
		static const char *po[] = { "Check for new episodes", "All episodes", "Download the latest 3", "Unfollow", "Sound" };
		cur = po;
		struct list_view o = { .title = "The Weekly Signal", .n = 5, .label = lab, .bar_y = -1 };
		scr_list(&o); save("44_opciones_podcast");
		static const char *pm[] = { "Phone: Pixel 7", "Search in: Argentina" };
		cur = pm;
		struct list_view om = { .title = "Podcasts", .n = 2, .label = lab, .bar_y = -1 };
		scr_list(&om); save("45_opciones_podcasts");
		static const char *aj[] = { "Sound", "Display", "Date and time", "Beep", "Sony Walkman: power saving", "Switch to Sony's Walkman", "Power", "Reset everything", "About" };
		static const char *ajv[] = { "max. battery", "", "21:14", "off", "off", "", "", "", "" };
		cur = aj; curv = ajv;
		struct list_view a = { .title = "Settings", .n = 9, .label = lab, .value = val, .bar_y = -1 };
		scr_list(&a); save("46_ajustes");
		{ int wy = scr_message("Welcome", "Settings > Switch to Sony's Walkman: to Sony's firmware.", "Back from Sony: hold HOME and VOL- for 2 s.");
		gfx_text_wrap(16, wy, "OPTION: more choices anywhere.", C_GREY, W - 32, (BOTTOM_Y - 4 - wy) / 22, 22); }
		save("47_bienvenida");
		scr_message("Reset everything", "Clears positions, settings, Bluetooth and the boot mode. Your music stays.", ""); save("48_restablecer");
	}
	if (gfx_tr == check_tr) {
		char p[512]; snprintf(p, sizeof p, "%s/untranslated.txt", outdir);
		FILE *f = fopen(p, "w");
		for (int i = 0; f && i < nleft; i++) fprintf(f, "%s\n", left[i]);
		if (f) fclose(f);
		printf("untranslated: %d\n", nleft);
	}
	return 0;
}
