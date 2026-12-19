/**
 * @file themes.h
 *
 * Interface of the theme room placing algorithms.
 */
#ifndef __THEMES_H__
#define __THEMES_H__

extern int numthemes;
extern BOOL armorFlag;
extern BOOL weaponFlag;
#if !defined(SPAWN) && VERSION == 100
PAD_NAMES(themes_zharlib, 0, 0, 1, a)
#endif
extern int zharlib;
extern ThemeStruct theme[MAXTHEMES];

void InitThemes();
void HoldThemeRooms();
void CreateThemeRooms();

#endif /* __THEMES_H__ */
