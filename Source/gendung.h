/**
 * @file gendung.h
 *
 * Interface of general dungeon generation code.
 */
#ifndef __GENDUNG_H__
#define __GENDUNG_H__

#ifdef PAD_BUFFWTBL_EARLY
extern int nBuffWTbl[1024];
#endif
extern BYTE dungeon[DMAXX][DMAXY];
PAD_100(gendung_pdungeon, 0, 0, 0, 1)
extern BYTE pdungeon[DMAXX][DMAXY];
extern BYTE dflags[DMAXX][DMAXY];
#ifdef PAD_S100_OBJECTS
PAD_NAMES(gendung_setpc_x_s100, 0, 0, 4, 4)
#endif
#if VERSION == 100 && defined(PAD_OBJECTS)
PAD_NAMES(gendung_setpc_x, 0, 0, 1, 4)
#endif
#ifdef PAD_MONSTER
extern int setpc_w;
#else
extern int setpc_x;
#endif
#if VERSION == 100
#ifdef PAD_OBJECTS
PAD_NAMES(gendung_setpc_y, 0, 0, 0, 9)
#else
PAD_NAMES(gendung_setpc_y, 0, 0, 1, d)
#endif
#endif
extern int setpc_y;
#ifdef PAD_MONSTER
extern int setpc_x;
#else
extern int setpc_w;
#endif
PAD_100(gendung_setpc_h, 0, 0, 0, 1)
extern int setpc_h;
PAD_100(gendung_pSetPiece, 0, 0, 0, 2)
extern BYTE *pSetPiece;
extern BOOL setloadflag;
extern BYTE *pSpecialCels;
extern BYTE *pMegaTiles;
extern BYTE *pLevelPcs;
extern BYTE *pDungeonCels;
extern BYTE *pSpeedCels;
extern int SpeedLightTbl[128][16];
extern char tile_lvid_tbl[MAXTILES + 1];
extern BOOLEAN nBlockTable[MAXTILES + 1];
#ifdef PAD_S100_OBJECTS
PAD_NAMES(gendung_nSolidTable_s100, 0, 0, 1, 8)
#endif
PAD_100(gendung_nSolidTable, 0, 0, 1, d)
// Match the order of the collision checks in AddTown and AddGuardian.
#ifdef PAD_MISSILES
extern BOOLEAN nMissileTable[MAXTILES + 1];
#else
extern BOOLEAN nSolidTable[MAXTILES + 1];
#endif
extern BOOLEAN nTransTable[MAXTILES + 1];
PAD_100(gendung_nMissileTable, 0, 0, 0, 4)
#ifdef PAD_MISSILES
extern BOOLEAN nSolidTable[MAXTILES + 1];
#else
extern BOOLEAN nMissileTable[MAXTILES + 1];
#endif
PAD_100(gendung_nTrapTable, 0, 0, 0, 3)
extern BOOLEAN nTrapTable[MAXTILES + 1];
PAD_HF100(gendung_dminx, 0, 0, f, 1)
extern int dminx;
extern int dminy;
extern int dmaxx;
extern int dmaxy;
extern int gnDifficulty;
#ifdef PAD_LEVELTYPE
PAD_NAMES(gendung_leveltype, 0, 0, 1, f)
#endif
extern BYTE leveltype;
#if VERSION == 100
#ifdef PAD_SPELLS
extern BYTE currlevel;
#endif
PAD_NAMES(gendung_currlevel, 0, 0, 0, 4)
#endif
extern BYTE currlevel;
PAD_100(gendung_setlevel, 0, 0, 0, 1)
extern BOOLEAN setlevel;
extern BYTE setlvlnum;
extern BYTE setlvltype;
PAD_100(gendung_ViewX, 0, 0, 3, 7)
extern int ViewX;
PAD_100(gendung_ViewY, 0, 0, 0, 5)
extern int ViewY;
extern int ViewBX;
extern int ViewBY;
extern int ViewDX;
extern int ViewDY;
extern ScrollStruct ScrollInfo;
extern int LvlViewX;
extern int LvlViewY;
extern int MicroTileLen;
extern char TransVal;
extern BOOLEAN TransList[256];
PAD_100(gendung_dPiece, 0, 0, 0, 2)
extern LEVEL_ARRAY(LEVEL_INT, dPiece);
extern MICROS dPiece_xy[MAXDUNX][MAXDUNY];
extern MICROS dPiece_iso[MAXDUNX * MAXDUNY];
PAD_100(gendung_dTransVal, 0, 0, 0, 2)
extern LEVEL_ARRAY(char, dTransVal);
PAD_HF100(gendung_dLight, 0, 0, 0, f)
extern LEVEL_ARRAY(char, dLight);
#ifndef HELLFIRE
extern LEVEL_ARRAY(char, dSaveLight);
#if VERSION == 100
PAD_NAMES(gendung_dFlags, 0, 0, 0, d)
#endif
extern LEVEL_ARRAY(char, dFlags);
#endif
// The declaration order determines the order of loads in AddTeleport, AddTown, AddGuardian and Obj_Door.
#ifdef PAD_MISSILES
extern LEVEL_ARRAY(char, dMissile);
#elif defined(PAD_OBJECTS)
extern LEVEL_ARRAY(char, dDead);
#else
extern LEVEL_ARRAY(char, dPlayer);
#endif
extern LEVEL_ARRAY(LEVEL_INT, dMonster);
PAD_100(gendung_dDead, 0, 0, 1, f)
#ifdef PAD_OBJECTS
extern LEVEL_ARRAY(char, dPlayer);
#else
extern LEVEL_ARRAY(char, dDead);
#endif
extern LEVEL_ARRAY(char, dObject);
extern LEVEL_ARRAY(char, dItem);
#ifdef PAD_MISSILES
extern LEVEL_ARRAY(char, dPlayer);
#else
extern LEVEL_ARRAY(char, dMissile);
#endif
extern LEVEL_ARRAY(char, dSpecial);
#if VERSION == 100 && defined(PAD_GENDUNG)
PAD_NAMES(gendung_themeCount, 0, 0, 0, 9)
#endif
extern int themeCount;
#ifdef HELLFIRE
extern LEVEL_ARRAY(char, dSaveLight);
extern LEVEL_ARRAY(char, dFlags);
#endif
#if VERSION == 100
#ifdef PAD_GENDUNG
PAD_NAMES(gendung_themeLoc, 0, 0, 1, 2)
#else
PAD_NAMES(gendung_themeLoc, 0, 0, 1, b)
#endif
#endif
#ifndef HELLFIRE
extern THEME_LOC themeLoc[MAXTHEMES];
#endif

void FillSolidBlockTbls();
int IsometricCoord(int x, int y);
void SetDungeonMicros();
void DRLG_InitTrans();
void DRLG_MRectTrans(int x1, int y1, int x2, int y2);
void DRLG_RectTrans(int x1, int y1, int x2, int y2);
void DRLG_CopyTrans(int sx, int sy, int dx, int dy);
void DRLG_ListTrans(int num, BYTE *List);
void DRLG_AreaTrans(int num, BYTE *List);
void DRLG_InitSetPC();
void DRLG_SetPC();
void Make_SetPC(int x, int y, int w, int h);
void DRLG_PlaceThemeRooms(int minSize, int maxSize, int floor, int freq, int rndSize);
void DRLG_HoldThemeRooms();
BOOL SkipThemeRoom(int x, int y);
void InitLevels();

#endif /* __GENDUNG_H__ */
