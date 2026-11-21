/* hist.c: play history of the music (2026-11-21). Per song: plays, skips, when it was last played, when it arrived.
 *
 *   play  = listened to half the song or 4 minutes, whichever comes first (Last.fm's rule; at least 30 s, or the
 *           whole song when it is shorter). Listening time is wall time while playing, so seeking ahead doesn't count.
 *   skip  = NEXT pressed before that point (after the first second: an accidental double press is neither).
 *   added = when the library first saw the file. On the very first run every song gets its file date instead,
 *           so "Recently added" is useful from day one.
 *
 * Files in the state folder (plain text, one song per line, the path last):
 *   history.txt  "plays skips last path"  only songs that were played or skipped; rewritten with pos.txt
 *   added.txt    "added path"             every song; rewritten only when the library changes
 * Books and podcasts keep their own positions (pos.txt) and are not counted here. */
#include "hb.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

struct hrec { char *path; int plays, skips; long last, added; int present; };
static struct hrec *rec;
static int nrec, caprec, loaded, dirty, added_dirty, synced;

static int cmp_rec(const void *a, const void *b) { return strcmp(((const struct hrec *)a)->path, ((const struct hrec *)b)->path); }

static struct hrec *find(const char *path)
{
	if (!nrec) return 0;
	struct hrec key = { (char *)path, 0, 0, 0, 0, 0 };
	return bsearch(&key, rec, nrec, sizeof *rec, cmp_rec);
}

/* appended unsorted; hist_sort() before the next lookup */
static struct hrec *add(const char *path)
{
	if (nrec == caprec) {
		int nc = caprec ? caprec * 2 : 512;
		struct hrec *n = realloc(rec, sizeof *rec * nc);
		if (!n) return 0;
		rec = n; caprec = nc;
	}
	struct hrec *r = &rec[nrec];
	memset(r, 0, sizeof *r);
	if (!(r->path = strdup(path))) return 0;
	nrec++;
	return r;
}
static void hist_sort(void) { qsort(rec, nrec, sizeof *rec, cmp_rec); }

/* a clock that was never set reads 1970 / 2000: no dates from it */
int hist_clock_ok(void) { return time(0) > 1700000000L; }

static void read_file(const char *name, int kind)
{
	char fn[PATHLEN + 16]; snprintf(fn, sizeof fn, "%s/%s", statedir, name);
	FILE *f = fopen(fn, "r");
	if (!f) return;
	char l[PATHLEN + 64];
	while (fgets(l, sizeof l, f)) {
		size_t n = strlen(l); if (n && l[n - 1] == '\n') l[--n] = 0;
		int p = 0, s = 0, off = 0; long t = 0;
		if (kind == 'h' ? sscanf(l, "%d %d %ld %n", &p, &s, &t, &off) < 3 : sscanf(l, "%ld %n", &t, &off) < 1) continue;
		if (!off || !l[off]) continue;
		struct hrec *r = add(l + off);
		if (!r) break;
		if (kind == 'h') { r->plays = p; r->skips = s; r->last = t; } else r->added = t;
	}
	fclose(f);
}

static void load(void)
{
	if (loaded) return;
	loaded = 1;
	read_file("added.txt", 'a');
	read_file("history.txt", 'h');
	hist_sort();
	/* the same path from both files: merge the history line into the added one */
	int w = 0;
	for (int i = 0; i < nrec; i++) {
		if (w && !strcmp(rec[w - 1].path, rec[i].path)) {
			struct hrec *d = &rec[w - 1], *s = &rec[i];
			if (s->plays || s->skips || s->last) { d->plays = s->plays; d->skips = s->skips; d->last = s->last; }
			if (s->added) d->added = s->added;
			free(s->path);
			continue;
		}
		rec[w++] = rec[i];
	}
	nrec = w;
}

const struct hist *hist_get(const char *path)
{
	load();
	struct hrec *r = find(path);
	static struct hist h;
	if (!r) return 0;
	h.plays = r->plays; h.skips = r->skips; h.last = r->last; h.added = r->added;
	return &h;
}

/* music.c, after the library loaded: dates for new songs, and which ones still exist (added.txt keeps only those) */
void hist_sync(const char *const *paths, const long *mtimes, int n)
{
	load();
	char fn[PATHLEN + 16]; snprintf(fn, sizeof fn, "%s/added.txt", statedir);
	FILE *probe = fopen(fn, "r");
	int first = !probe;
	if (probe) fclose(probe);
	long nowt = hist_clock_ok() ? (long)time(0) : 0;
	for (int i = 0; i < nrec; i++) rec[i].present = 0;
	/* known songs first (lookups need the sorted array), then the new ones are appended and the array sorted again */
	int *fresh = malloc(sizeof *fresh * (n ? n : 1)), grew = 0;
	if (!fresh) return;
	for (int i = 0; i < n; i++) {
		struct hrec *r = find(paths[i]);
		if (!r) { fresh[grew++] = i; continue; }
		if (!r->added) { r->added = first || !nowt ? mtimes[i] : nowt; added_dirty = 1; }
		r->present = 1;
	}
	for (int k = 0; k < grew; k++) {
		struct hrec *r = add(paths[fresh[k]]);
		if (!r) { grew = k; break; }
		r->added = first || !nowt ? mtimes[fresh[k]] : nowt;
		r->present = 1;
		added_dirty = 1;
	}
	free(fresh);
	if (grew) hist_sort();
	int gone = 0;
	for (int i = 0; i < nrec; i++) if (!rec[i].present) gone++;
	if (gone) added_dirty = 1;
	synced = 1;
	if (added_dirty) hist_save();
	lg("hist: %d songs known, %d new, %d gone%s", nrec, grew, gone, first ? " (first run: file dates)" : "");
}

/* engine.c: a song stopped being the current one. sec = seconds actually listened; skipped = NEXT was pressed */
void hist_listened(const char *path, double sec, int total, int skipped)
{
	if (!path || !*path) return;
	load();
	int need = total > 0 ? total / 2 : 30;
	if (need > 240) need = 240;
	if (need < 30) need = total > 0 && total < 30 ? total - 1 : 30;
	int played = sec >= need && sec > 0;
	if (!played && !(skipped && sec >= 1)) return;
	struct hrec *r = find(path);
	if (!r) { if (!(r = add(path))) return; r->present = 1; hist_sort(); r = find(path); if (!r) return; }
	if (played) { r->plays++; if (hist_clock_ok()) r->last = (long)time(0); }
	else r->skips++;
	dirty = 1;
	settings_save();	/* written with pos.txt, 5 s later */
	lg("hist: %s %s (%.0f of %d s)", played ? "played" : "skipped", path, sec, total);
}

/* shuffle order (engine.c): 0 = normal, 1 = heard in the last 12 hours, 2 = usually skipped. Shuffle puts 1 after 0
 * and 2 at the end: everything still plays, the songs you keep skipping just come last. */
int hist_rank(const char *path)
{
	load();
	struct hrec *r = find(path);
	if (!r) return 0;
	if (r->skips >= 3 && r->skips > 2 * r->plays) return 2;
	if (r->last && hist_clock_ok() && time(0) - r->last < 12 * 3600) return 1;
	return 0;
}

static int write_file(const char *name, int kind)
{
	char fn[PATHLEN + 16], tmp[PATHLEN + 24]; snprintf(fn, sizeof fn, "%s/%s", statedir, name);
	FILE *f = safe_open(fn, tmp, sizeof tmp);
	if (!f) return 0;
	for (int i = 0; i < nrec; i++) {
		const struct hrec *r = &rec[i];
		if (kind == 'h') { if (r->plays || r->skips) fprintf(f, "%d %d %ld %s\n", r->plays, r->skips, r->last, r->path); }
		else if (r->added && (r->present || !synced)) fprintf(f, "%ld %s\n", r->added, r->path);
	}
	safe_close(f, tmp, fn);
	return 1;
}

/* pos_save (hbplayer.c): with the positions, only what changed */
void hist_save(void)
{
	if (!loaded) return;
	if (dirty && write_file("history.txt", 'h')) dirty = 0;
	if (added_dirty && write_file("added.txt", 'a')) added_dirty = 0;
}

/* the smart lists (music.c): indices into paths[] sorted for one list, at most max; returns how many */
static int list_kind;
struct hpick { int idx; const struct hrec *r; };
static int cmp_pick(const void *a, const void *b)
{
	const struct hrec *x = ((const struct hpick *)a)->r, *y = ((const struct hpick *)b)->r;
	long d = 0;
	switch (list_kind) {
	case HL_ADDED: d = y->added - x->added; break;
	case HL_MOST: d = y->plays - x->plays; if (!d) d = y->last - x->last; break;
	case HL_RECENT: d = y->last - x->last; break;
	case HL_FORGOTTEN: d = y->plays - x->plays; if (!d) d = x->last - y->last; break;
	}
	if (d) return d > 0 ? 1 : -1;
	return ((const struct hpick *)a)->idx - ((const struct hpick *)b)->idx;
}

int hist_list(int kind, const char *const *paths, int n, int *out, int max)
{
	load();
	struct hpick *p = malloc(sizeof *p * (n ? n : 1));
	if (!p) return 0;
	long nowt = hist_clock_ok() ? (long)time(0) : 0;
	int k = 0;
	for (int i = 0; i < n; i++) {
		const struct hrec *r = find(paths[i]);
		if (!r) continue;
		int ok = 0;
		switch (kind) {
		case HL_ADDED: ok = r->added > 0; break;
		case HL_MOST: ok = r->plays > 0; break;
		case HL_RECENT: ok = r->last > 0; break;
		case HL_FORGOTTEN: ok = r->plays >= 3 && r->last > 0 && nowt && nowt - r->last > 30L * 86400; break;
		}
		if (ok) { p[k].idx = i; p[k].r = r; k++; }
	}
	list_kind = kind;
	qsort(p, k, sizeof *p, cmp_pick);
	if (k > max) k = max;
	for (int i = 0; i < k; i++) out[i] = p[i].idx;
	free(p);
	return k;
}
