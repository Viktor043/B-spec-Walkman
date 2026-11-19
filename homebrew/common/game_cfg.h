/* game_cfg.h: per-game settings shared by the emulator frontends (gnuboy, gba, nes).
 *
 * Lookup order for one game:
 *   1. <savedir>/<rom file name>.cfg   written when the player changes the screen in the in-game menu
 *   2. <rom path without extension>.cfg  defaults shipped next to the ROM in H:\Games (e.g. "tobu.cfg")
 *   3. the emulator's own defaults (its global cfg)
 * Lines are "key value": "screen N" (0 = upright, 1 = sideways / rotated, GBA also 2), "swap_ab 1" (PLAY = B,
 * OPTION = A, for games whose main action is on B), "resume 0" (don't continue from the quit state).
 * Unknown keys are ignored, so the file can carry a comment line ("# ...").
 * This file may be distributed under the terms of the GNU GPL. */
#ifndef GAME_CFG_H
#define GAME_CFG_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

struct game_cfg { int screen, swap_ab, resume; };
static char game_cfg_user[600];	/* where the menu writes */

static int game_cfg_parse(const char *path, struct game_cfg *c)
{
	FILE *f = fopen(path, "r");
	if (!f) return 0;
	char line[96], key[32];
	int v;
	while (fgets(line, sizeof line, f))
		if (sscanf(line, "%31s %d", key, &v) == 2) {
			if (!strcmp(key, "screen")) c->screen = v;
			else if (!strcmp(key, "swap_ab")) c->swap_ab = v;
			else if (!strcmp(key, "resume")) c->resume = v;
		}
	fclose(f);
	return 1;
}

/* fills c (pre-set to the emulator's defaults); returns 1 when a per-game file was found */
static int game_cfg_load(const char *rom, const char *savedir, struct game_cfg *c)
{
	const char *base = strrchr(rom, '/');
	base = base ? base + 1 : rom;
	snprintf(game_cfg_user, sizeof game_cfg_user, "%s/%s.cfg", savedir && *savedir ? savedir : ".", base);
	if (game_cfg_parse(game_cfg_user, c)) return 1;
	char side[600];
	snprintf(side, sizeof side, "%s", rom);
	char *dot = strrchr(side, '.'), *slash = strrchr(side, '/');
	if (dot && (!slash || dot > slash)) *dot = 0;
	strncat(side, ".cfg", sizeof side - strlen(side) - 1);
	return game_cfg_parse(side, c);
}

static void game_cfg_save(const struct game_cfg *c)
{
	if (!game_cfg_user[0]) return;
	FILE *f = fopen(game_cfg_user, "w");
	if (!f) return;
	fprintf(f, "screen %d\nswap_ab %d\nresume %d\n", c->screen, c->swap_ab, c->resume);
	fclose(f);
	sync();
}
#endif
