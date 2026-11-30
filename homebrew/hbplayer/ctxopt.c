/* ctxopt.c: OPTION inside a menu offers what fits that menu (2026-11-17), instead of the sound settings everywhere.
 *   Music lists      Now playing · Shuffle · Repeat · Sound
 *   Song lists       Play next · Add to queue · the same (2026-11-21)
 *   Albums           the same + list / mosaic view
 *   Audiobooks       Now playing · Speed · Sleep timer · Big covers · Voice
 *   Books            Text size · Orientation · Start this book over
 *   Games            Now playing · Controls (of the selected game)
 *   Podcasts         their own show menu (podui.c), unchanged
 *   Focus, Settings, Bluetooth: settings screens already, OPTION does nothing there.
 * opt_rows() builds the rows (the screenshots use it too); opt_run() shows them and acts. CTX_SHOT: rows only. */
#include "hb.h"
#include <stdio.h>
#include <string.h>

int opt_rows(int kind, const struct opt_state *st, char lab[][48], int *act)
{
	int n = 0;
#define ROW(a, ...) do { snprintf(lab[n], 48, __VA_ARGS__); act[n++] = (a); } while (0)
	if (st->np && kind != OPT_BOOKS) ROW(OA_NP, "Now playing");
	switch (kind) {
	case OPT_SONGS:
		ROW(OA_PLAYNEXT, "%s", st->np_music ? "Play next" : "Play this song");
		if (st->np_music) ROW(OA_ENQUEUE, "Add to queue");
		/* fall through */
	case OPT_MUSIC: case OPT_ALBUMS:
		/* Albums / Artists root (sort_set 2/3): queue the whole album or artist, when music is playing */
		if (kind != OPT_SONGS && st->sort_set && st->np_music) {
			ROW(OA_PLAYNEXT, "Play next");
			ROW(OA_ENQUEUE, "Add to queue");
		}
		if (st->sort_set) {
			static const char *const sn[3] = { "A-Z", "Recently added", "Year" };
			ROW(OA_SORT, "Sort: %s", sn[st->sort_mode % 3]);
		}
		ROW(OA_SHUFFLE, "Shuffle: %s", st->shuffle ? "on" : "off");
		ROW(OA_REPEAT, "Repeat: %s", st->repeat == 1 ? "all" : st->repeat == 2 ? "one" : "off");
		if (st->has_grid) ROW(OA_VIEW, "%s", st->grid ? "Show as list" : "Show as grid");
		ROW(OA_SOUND, "Sound");
		break;
	case OPT_AUDIOBOOKS:
		ROW(OA_SPEED, "Speed: %d.%02dx", st->speed / 100, st->speed % 100);
		if (st->sleep > 0) ROW(OA_SLEEP, "Sleep timer: %d min", st->sleep); else ROW(OA_SLEEP, "Sleep timer: off");
		if (st->has_grid) ROW(OA_VIEW, "%s", st->grid ? "Show as list" : "Show as grid");
		if (!st->grid) ROW(OA_COVERS, "Big covers: %s", st->big ? "on" : "off");
		ROW(OA_VOICE, "Voice");
		break;
	case OPT_BOOKS: {
		static const char *const sz[4] = { "small", "medium", "large", "extra large" };
		ROW(OA_BOOKSIZE, "Text size: %s", sz[st->book_size & 3]);
		ROW(OA_BOOKFONT, "Font: %s", gfx_book_face_name(st->book_font));
		ROW(OA_BOOKLAND, "Orientation: %s", st->book_land ? "landscape" : "portrait");
		ROW(OA_RESTART, "Start this book over");
		if (st->has_grid) ROW(OA_VIEW, "%s", st->grid ? "Show as list" : "Show as grid");
		break; }
	case OPT_GAMES:
		ROW(OA_CONTROLS, "Controls");
		if (st->has_grid) ROW(OA_VIEW, "%s", st->grid ? "Show as list" : "Show as grid");
		break;
	}
#undef ROW
	return n;
}

#ifndef CTX_SHOT
static char rows[8][48];
static int acts[8];
static const char *row_label(int i) { return rows[i]; }

static void state_now(struct opt_state *st)
{
	memset(st, 0, sizeof *st);
	st->np = eng_active();
	{ struct eng_info e; eng_info(&e); st->np_music = st->np && e.mode == ENG_MUSIC; }
	st->shuffle = eng_shuffle; st->repeat = eng_repeat; st->grid = ui_grid_ctx ? *ui_grid_ctx : 0; st->has_grid = ui_grid_ctx != 0; st->big = ui_big_rows;
	st->speed = eng_speed; st->sleep = eng_sleep_left(); st->book_size = ui_book_size; st->book_land = ui_book_land; st->book_font = ui_book_font;
	st->sort_set = music_sort_ctx;
	st->sort_mode = music_sort_ctx == 1 ? ui_sort_songs : music_sort_ctx == 2 ? ui_sort_albums : music_sort_ctx == 3 ? ui_sort_artists : 0;
}

/* the options of `kind` for row `sel` of its list; 1 = the list must be set up again (list_run returns -2) */
int opt_run(int kind, int sel)
{
	struct list_view v = { "Options", 0, 0, 0, row_label, 0, 0, LI_NONE, 0, 0 };
	for (;;) {
		struct opt_state st; state_now(&st);
		v.n = opt_rows(kind, &st, rows, acts);
		if (v.sel >= v.n) v.sel = 0;
		int s = list_run(&v);
		if (s < 0) return 0;
		switch (acts[s]) {
		case OA_NP: nowplaying_run(); return 0;
		case OA_SHUFFLE: eng_shuffle = !eng_shuffle; settings_save(); break;
		case OA_REPEAT: eng_repeat = (eng_repeat + 1) % 3; settings_save(); break;
		case OA_VIEW: if (ui_grid_ctx) { *ui_grid_ctx = !*ui_grid_ctx; settings_save(); } return 1;	/* the open list's own grid setting */
		case OA_SOUND: sound_quick_menu(0); break;
		case OA_SPEED: { static const int sp[] = { 100, 125, 150, 175, 200, 75 }; int i = 0; while (i < 6 && sp[i] != eng_speed) i++; eng_speed = sp[(i + 1) % 6]; settings_save(); break; }
		case OA_SLEEP: { int m = eng_sleep_min; eng_set_sleep(m >= 60 ? 0 : m + 15); break; }
		case OA_COVERS: ui_big_rows = !ui_big_rows; settings_save(); return 1;
		case OA_VOICE: voice_quick_menu(); break;
		case OA_BOOKSIZE: ui_book_size = (ui_book_size + 1) % 4; settings_save(); break;
		case OA_BOOKFONT: ui_book_font = (ui_book_font + 1) % gfx_book_faces(); settings_save(); break;
		case OA_BOOKLAND: ui_book_land = !ui_book_land; settings_save(); break;
		case OA_RESTART: reader_restart(sel); return 1;
		case OA_CONTROLS: game_controls(sel); break;
		case OA_PLAYNEXT: if (st.sort_set == 2 || st.sort_set == 3) music_enqueue_sel(sel, 1); else music_enqueue(sel, 1); return 0;
		case OA_ENQUEUE: if (st.sort_set == 2 || st.sort_set == 3) music_enqueue_sel(sel, 0); else music_enqueue(sel, 0); return 0;
		case OA_SORT:	/* cycle the order of this list; artists have no Year, so only 2 modes */
			if (st.sort_set == 1) ui_sort_songs = (ui_sort_songs + 1) % 3;
			else if (st.sort_set == 2) ui_sort_albums = (ui_sort_albums + 1) % 3;
			else if (st.sort_set == 3) ui_sort_artists = (ui_sort_artists + 1) % 2;
			settings_save(); return 1;
		}
	}
}
int opt_music(int i) { return opt_run(OPT_MUSIC, i); }
int opt_albums(int i) { return opt_run(OPT_ALBUMS, i); }
int opt_audiobooks(int i) { return opt_run(OPT_AUDIOBOOKS, i); }
int opt_books(int i) { return opt_run(OPT_BOOKS, i); }
int opt_games(int i) { return opt_run(OPT_GAMES, i); }
int opt_songs(int i) { return opt_run(OPT_SONGS, i); }
#endif
