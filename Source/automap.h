/**
 * @file automap.h
 *
 * Interface of the in-game map overlay.
 */
#ifndef __AUTOMAP_H__
#define __AUTOMAP_H__

#if (!defined(SPAWN) && VERSION == 100) || VERSION == 104
// 1.00's and 1.04's names (their place in the .bss order)
#define AutoMapX automapX
#define AutoMapY automapY
#define AmShiftTab sgAmShifttab
#define AutoMapScale autoMapScale
#define AutoMapXOfs AutoMapXofs
#define AutoMapYOfs AutoMapYofs
#define AmLine64 Amline64
#define AmLine32 Amline32
#define AmLine16 Amline16
#define AmLine8 Amline8
#define AmLine4 Amline4
#endif

extern BOOL automapflag;
extern BOOLEAN automapview[DMAXX][DMAXY];
extern int AutoMapScale;

void InitAutomapOnce();
void InitAutomap();
void StartAutomap();
void AutomapUp();
void AutomapDown();
void AutomapLeft();
void AutomapRight();
void AutomapZoomIn();
void AutomapZoomOut();
void DrawAutomap();
void SetAutomapView(int x, int y);
void AutomapZoomReset();

#endif /* __AUTOMAP_H__ */
