/* unit.c: PC tests of the player's pure logic (built and run by run_tests.py with zig for Windows):
 * the podcast directory parser, folder names, FAT name mapping, the battery curve, the keyboard layout and the
 * English translation. Prints one line per failure and a summary; exit code = failures. */
#include "../hbplayer/hb.h"
#include "../hbplayer/podsearch.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

/* the player symbols the modules under test reach (none of them runs here) */
void lg(const char *fmt, ...) { (void)fmt; }
void hb_alive(void) {}
int dl_active(void) { return 0; }
int dl_percent(void) { return -1; }
int volume = 22, dsp_enabled, dsp_direct, voice_trim_on, voice_boost_on;	/* eq.c */
FILE *safe_open(const char *fn, char *tmp, size_t n) { (void)fn; (void)tmp; (void)n; return 0; }
void safe_close(FILE *f, const char *tmp, const char *fn) { (void)f; (void)tmp; (void)fn; }
char statedir[PATHLEN] = "/nonexistent-hb-test";	/* hist.c: nothing on disk */
void settings_save(void) {}

static char *slurp(const char *path, long *n)
{
	FILE *f = fopen(path, "rb");
	if (!f) return 0;
	fseek(f, 0, SEEK_END); *n = ftell(f); fseek(f, 0, SEEK_SET);
	char *b = malloc(*n + 1);
	if (fread(b, 1, *n, f) != (size_t)*n) { free(b); fclose(f); return 0; }
	b[*n] = 0; fclose(f);
	return b;
}

static void test_podsearch(const char *dir)
{
	char p[512]; long n; struct pod_result r[POD_RESULTS];
	snprintf(p, sizeof p, "%s/itunes_corridor.json", dir);
	char *j = slurp(p, &n);
	CHECK(j, "fixture %s", p);
	if (j) {
		int k = pod_search_parse(j, n, r, POD_RESULTS);
		CHECK(k == 3, "corridor results %d", k);
		CHECK(!strcmp(r[0].name, "Corridor Cast") && !strcmp(r[0].feed, "https://anchor.fm/s/31429754/podcast/rss") && r[0].count == 250, "corridor first result");
		for (long cut = 0; cut < n; cut += 7) { int c = pod_search_parse(j, cut, r, POD_RESULTS); CHECK(c >= -1 && c <= POD_RESULTS, "cut %ld -> %d", cut, c); }
		free(j);
	}
	snprintf(p, sizeof p, "%s/itunes_escapes.json", dir);
	j = slurp(p, &n);
	CHECK(j, "fixture %s", p);
	if (j) {
		int k = pod_search_parse(j, n, r, POD_RESULTS);
		CHECK(k == 1, "escapes results %d (the one without a feed is dropped)", k);
		CHECK(!strcmp(r[0].name, "Caf\xc3\xa9 \"x\" \xf0\x9f\x98\x80 a/b:c"), "escapes name [%s]", r[0].name);
		free(j);
	}
	CHECK(pod_search_parse("not json", 8, r, POD_RESULTS) == -1, "garbage");
	CHECK(pod_search_parse("{\"results\":[]}", 14, r, POD_RESULTS) == 0, "empty");
	char u[600];
	strcpy(pod_country, "AR");
	pod_search_url("Se regalan dudas \xc3\xb1 & co", u, sizeof u);
	CHECK(!strcmp(u, "https://itunes.apple.com/search?media=podcast&entity=podcast&limit=15&country=AR&term=Se+regalan+dudas+%C3%B1+%26+co"), "url %s", u);
	pod_art_url("https://h/x/mza_1.jpg/100x100bb.jpg", 46, u, sizeof u);
	CHECK(!strcmp(u, "https://h/x/mza_1.jpg/46x46bb.jpg"), "art %s", u);
	pod_art_url("https://h/other.png", 46, u, sizeof u);
	CHECK(!strcmp(u, "https://h/other.png"), "art untouched %s", u);
	char f[128];
	pod_folder_name("Elevating Enterprise: Inside the I-Corridor", f, sizeof f);
	CHECK(!strcmp(f, "Elevating Enterprise Inside the I-Corridor"), "folder [%s]", f);
	pod_folder_name("Caf\xc3\xa9 \"x\" \xf0\x9f\x98\x80 a/b:c ", f, sizeof f);
	CHECK(!strcmp(f, "Caf\xc3\xa9 x a b c"), "folder emoji [%s]", f);
	pod_folder_name("...", f, sizeof f);
	CHECK(!strcmp(f, "Podcast"), "folder dots [%s]", f);
	pod_folder_name("A very long podcast name that goes on and on and on, far beyond sixty bytes \xc3\xa1\xc3\xa9", f, sizeof f);
	CHECK(strlen(f) <= 60 && (f[strlen(f) - 1] & 0xC0) != 0xC0, "folder long [%s]", f);
}

static void test_fsname(void)
{
	char o[64];
	utf8_to_fs("R\xc3\xa9volution \xe2\x80\x9cx\xe2\x80\x9d \xe2\x80\x94 \xf0\x9f\x98\x80!", o, sizeof o);
	CHECK(!strcmp(o, "R\xe9volution 'x' - !"), "utf8_to_fs [%s]", o);
	fs_to_utf8("R\xe9volution", o, sizeof o);
	CHECK(!strcmp(o, "R\xc3\xa9volution"), "fs_to_utf8 [%s]", o);
	CHECK(fs_match("R\xe9volution", "R\xc3\xa9volution"), "fs_match latin1");
	CHECK(fs_match("a?b", "a\xe2\x80\x94" "b"), "fs_match '?'");
	CHECK(!fs_match("ab", "abc"), "fs_match length");
}

static void test_batt(void)
{
	CHECK(batt_pct(230) == 100 && batt_pct(224) == 100, "full");
	CHECK(batt_pct(177) == 0 && batt_pct(150) == 0, "empty");
	CHECK(batt_pct(200) == 18, "200 -> %d", batt_pct(200));
	int last = 0;
	for (double a = 170; a <= 230; a += 0.25) { int p = batt_pct(a); CHECK(p >= last && p >= 0 && p <= 100, "monotonic at %.2f", a); last = p; }
}

static void test_kbd(void)
{
	for (int m = 0; m < 2; m++)
		for (int u = 0; u < 2; u++)
			for (int r = 0; r < KBD_ROWS; r++) {
				struct kbd_key k[KBD_COLS];
				int n = kbd_row(m, u, r, k), col = 0;
				for (int i = 0; i < n; i++) { CHECK(k[i].col == col, "row %d key %d col", r, i); col += k[i].span; if (k[i].kind == KB_CHAR) CHECK(k[i].ch && *k[i].ch, "char"); }
				CHECK(col == KBD_COLS, "mode %d upper %d row %d covers %d columns", m, u, r, col);
			}
}

/* crossfeed (eq.c): mono passes untouched; a hard-panned bass note reaches the far ear at the design's feed level;
 * a hard-panned treble note stays (nearly) where it is */
static double rms(const short *p, int frames, int ch, int skip)
{
	double a = 0; for (int i = skip; i < frames; i++) a += (double)p[2 * i + ch] * p[2 * i + ch];
	return sqrt(a / (frames - skip));
}
static void tone(short *p, int frames, double hz, int left, int right)
{
	for (int i = 0; i < frames; i++) { int v = (int)(8000 * sin(2 * M_PI * hz * i / 44100)); p[2 * i] = left ? v : 0; p[2 * i + 1] = right ? v : 0; }
}
static void test_crossfeed(void)
{
	enum { N = 44100 / 2 };
	static short a[2 * N], b[2 * N];
	static const double feed_db[4] = { 0, 9.5, 6.0, 4.5 };
	for (int lvl = 1; lvl <= 3; lvl++) {
		hp_xfeed = lvl; hp_loud = 0; hp_autoeq = 0; eq.on = 0; eq.bass = 0; eq.wide = 0;
		/* mono: bit-exact */
		tone(a, N, 300, 1, 1); memcpy(b, a, sizeof a);
		eq_apply(44100); eq_process(b, N, 44100);
		int diff = 0; for (int i = 0; i < 2 * N; i++) { int d = abs(a[i] - b[i]); if (d > diff) diff = d; }
		CHECK(diff <= 1, "crossfeed %d: mono changed by %d", lvl, diff);
		/* hard-left 60 Hz: far / near ear = -feed dB (within 0.6 dB) */
		tone(a, N, 60, 1, 0);
		eq_apply(44100); eq_process(a, N, 44100);
		double near = rms(a, N, 0, N / 4), far = rms(a, N, 1, N / 4), db = 20 * log10(far / near);
		CHECK(fabs(db + feed_db[lvl]) < 0.6, "crossfeed %d: bass far/near %.2f dB, want -%.1f", lvl, db, feed_db[lvl]);
		/* hard-left 8 kHz: the near ear keeps its level (within 0.5 dB), the far ear gets little (< -20 dB) */
		tone(a, N, 8000, 1, 0); double in = rms(a, N, 0, N / 4);
		eq_apply(44100); eq_process(a, N, 44100);
		near = rms(a, N, 0, N / 4); far = rms(a, N, 1, N / 4);
		CHECK(fabs(20 * log10(near / in)) < 0.5, "crossfeed %d: treble near ear %.2f dB", lvl, 20 * log10(near / in));
		CHECK(20 * log10(far / near) < -20, "crossfeed %d: treble far ear %.1f dB", lvl, 20 * log10(far / near));
	}
	hp_xfeed = 0;
}

/* amp character: the default 32 ohm headphone (peak 50 ohm at 90 Hz) from 120 ohm: +2.90 dB at 90 Hz relative to the
 * treble (both ends of the curve stay flat; the headroom pre-gain lowers everything by the same amount) */
static double amp_gain(int lvl, double hz)
{
	enum { N = 44100 / 2 };
	static short a[2 * N];
	hp_amp = lvl; hp_xfeed = 0; hp_loud = 0; hp_autoeq = 0; eq.on = 0; eq.bass = 0; eq.wide = 0;
	tone(a, N, hz, 1, 1); double in = rms(a, N, 0, N / 4);
	eq_apply(44100); eq_process(a, N, 44100);
	return 20 * log10(rms(a, N, 0, N / 4) / in);
}
static void test_amp(void)
{
	static const double zo[4] = { 0, 10, 33, 120 };
	for (int lvl = 1; lvl <= 3; lvl++) {
		double want = 20 * log10((50 / (50 + zo[lvl])) / (32 / (32 + zo[lvl])));
		double peak = amp_gain(lvl, 90) - amp_gain(lvl, 10000), low = amp_gain(lvl, 15) - amp_gain(lvl, 10000);
		CHECK(fabs(peak - want) < 0.15, "amp %d: +%.2f dB at fs, want +%.2f", lvl, peak, want);
		CHECK(fabs(low) < 0.6, "amp %d: deep bass %.2f dB, want ~0", lvl, low);
		CHECK(amp_gain(lvl, 10000) <= 0.01, "amp %d: no clipping headroom lost (treble %.2f dB)", lvl, amp_gain(lvl, 10000));
	}
	hp_amp = 0;
}

/* play history (hist.c): Last.fm's play rule, skips, shuffle ranks, the smart lists */
static void test_hist(void)
{
	const char *paths[4] = { "/m/a.mp3", "/m/b.mp3", "/m/c.mp3", "/m/d.mp3" };
	long mt[4] = { 100, 400, 300, 200 };
	hist_sync(paths, mt, 4);
	CHECK(hist_get("/m/b.mp3") && hist_get("/m/b.mp3")->added == 400, "first run: added = file date");
	hist_listened("/m/a.mp3", 100, 200, 0);	/* half */
	CHECK(hist_get("/m/a.mp3")->plays == 1, "half a song = a play");
	hist_listened("/m/a.mp3", 99, 200, 0);	/* stopped before half, not skipped: nothing */
	CHECK(hist_get("/m/a.mp3")->plays == 1 && hist_get("/m/a.mp3")->skips == 0, "short listen, no skip");
	hist_listened("/m/b.mp3", 240, 900, 1);	/* 4 minutes of a long song, then NEXT: a play, not a skip */
	CHECK(hist_get("/m/b.mp3")->plays == 1 && hist_get("/m/b.mp3")->skips == 0, "4 min = a play");
	hist_listened("/m/c.mp3", 19, 20, 0);	/* a 20 s song heard to the end */
	CHECK(hist_get("/m/c.mp3")->plays == 1, "short song played");
	hist_listened("/m/d.mp3", 0.4, 200, 1);	/* double press: neither */
	CHECK(hist_get("/m/d.mp3")->skips == 0, "accidental skip ignored");
	for (int i = 0; i < 3; i++) hist_listened("/m/d.mp3", 10, 200, 1);
	CHECK(hist_get("/m/d.mp3")->skips == 3 && hist_rank("/m/d.mp3") == 2, "often skipped -> last in shuffle");
	CHECK(hist_rank("/m/a.mp3") == 1, "just played -> after the others");
	hist_listened("/m/a.mp3", 150, 200, 0);
	int out[4], n = hist_list(HL_MOST, paths, 4, out, 4);
	CHECK(n == 3 && out[0] == 0, "most played: a first (%d, %d)", n, n ? out[0] : -1);
	n = hist_list(HL_ADDED, paths, 4, out, 4);
	CHECK(n == 4 && out[0] == 1 && out[1] == 2 && out[3] == 0, "recently added by date");
	n = hist_list(HL_FORGOTTEN, paths, 4, out, 4);
	CHECK(n == 0, "nothing forgotten yet");
}

static void test_i18n(void)	/* 2026-11-17: the interface is English in the code; ui_tr passes texts through */
{
	ui_lang_set(1);
	CHECK(!strcmp(ui_tr("Settings"), "Settings"), "pass-through");
	CHECK(gfx_tr == 0, "no translation hook");
}

int main(int argc, char **argv)
{
	test_podsearch(argc > 1 ? argv[1] : "fixtures");
	test_fsname();
	test_batt();
	test_kbd();
	test_i18n();
	test_crossfeed();
	test_amp();
	test_hist();
	printf("unit: %d checks, %d failures\n", checks, fails);
	return fails;
}
