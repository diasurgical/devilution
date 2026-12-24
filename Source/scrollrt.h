/**
 * @file scrollrt.h
 *
 * Interface of functionality for rendering the dungeons, monsters and calling other render routines.
 */
#ifndef __SCROLLRT_H__
#define __SCROLLRT_H__

extern int nLVal;
#ifdef PAD_BUFFWTBL_EARLY
PAD_NAMES(scrollrt_nBuffWTbl, 0, 0, 0, 1)
#else
extern int nBuffWTbl[1024];
#endif
extern BYTE *glClipY;
extern DWORD gdwPNum;
#if VERSION == 100
PAD_NAMES(scrollrt_gbPartialTrans, 0, 0, 0, 5)
#endif
extern char gbPartialTrans;
extern int nTrans;
extern int gnPieceNum;
#ifdef HELLFIRE
extern BOOLEAN AutoMapShowItems;
#endif

void ClearCursor();
void DrawMissile(int x, int y, int sx, int sy, int CelSkip, int CelCap, BOOL pre);
void DrawClippedMissile(int x, int y, int sx, int sy, int CelSkip, int CelCap, BOOL pre);
void DrawDeadPlayer(int x, int y, int sx, int sy, int CelSkip, int CelCap, BOOL clipped);
void DrawView(int StartX, int StartY);
void ClearScreenBuffer();
#ifdef _DEBUG
void ScrollView();
void EnableFrameCount();
#endif
void scrollrt_draw_game_screen(BOOL draw_cursor);
void DrawAndBlit();

#endif /* __SCROLLRT_H__ */
