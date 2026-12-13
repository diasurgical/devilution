/**
 * @file doom.h
 *
 * Interface of the map of the stars quest.
 */
#ifndef __DOOM_H__
#define __DOOM_H__

#if (!defined(SPAWN) && VERSION == 100) || VERSION == 104
// 1.00's and 1.04's name for doomflag (its place in the .bss order)
#define doomflag gbDoomflag
#endif

extern DIABOOL doomflag;
extern int DoomQuestState;

void doom_init();
void doom_close();
void doom_draw();

#endif /* __DOOM_H__ */
