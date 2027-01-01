/**
 * @file cursor.h
 *
 * Interface of cursor tracking functionality.
 */
#ifndef __CURSOR_H__
#define __CURSOR_H__

// Named for their place in the .bss order
#define pcursmonst gpcursmonst
#define pcursinvitem gPcursinvitem
#define pcursitem sgpcursitem
#define pcurstemp g_pcurstemp
#define pcurs sgPcurs

#ifdef PAD_S100_OBJECTS
PAD_NAMES(cursor_cursW_s100, 0, 0, 0, 4)
#endif
extern int cursW;
extern int cursH;
extern int pcursmonst;
PAD_100(cursor_icursW28, 0, 0, 1, d)
extern int icursW28;
PAD_100(cursor_icursH28, 0, 0, 0, 3)
extern int icursH28;
#ifdef PAD_S100_INV
PAD_NAMES(cursor_pCursCels_s100, 0, 0, 0, 4)
#endif
extern BYTE *pCursCels;
#ifdef HELLFIRE
extern BYTE *pCursCels2;
#endif
extern int icursH;
extern char pcursinvitem;
#ifdef PAD_S100_INV
PAD_NAMES(cursor_icursW_s100, 0, 0, 1, c)
#endif
extern int icursW;
#ifdef PAD_S100_INV
PAD_NAMES(cursor_pcursitem_s100, 0, 0, 0, 7)
#endif
extern char pcursitem;
extern char pcursobj;
extern char pcursplr;
PAD_100(cursor_cursmx, 0, 0, 1, b)
extern int cursmx;
extern int cursmy;
extern int pcurs;

void InitCursor();
void FreeCursor();
void SetICursor(int i);
void SetCursor_(int i);
void NewCursor(int i);
void InitLevelCursor();
void CheckCursMove();

/* rdata */
PAD_100(cursor_InvItemWidth, 0, 0, 1, 9)
extern const int InvItemWidth[];
#if VERSION == 100
#ifdef PAD_MISSILES
PAD_NAMES(cursor_InvItemHeight, 0, 0, 0, f)
#else
PAD_NAMES(cursor_InvItemHeight, 0, 0, 1, 3)
#endif
#endif
extern const int InvItemHeight[];

#endif /* __CURSOR_H__ */
