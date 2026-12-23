/**
 * @file stores.h
 *
 * Interface of functionality for stores and towner dialogs.
 */
#ifndef __STORES_H__
#define __STORES_H__

extern ItemStruct boyitem;
extern ItemStruct premiumitem[SMITH_PREMIUM_ITEMS];
extern BYTE *pSTextBoxCels;
#if !defined(SPAWN) && VERSION == 100
PAD_NAMES(stores_premiumlevel, 0, 0, 0, 8)
#endif
extern int premiumlevel;
extern int talker;
extern ItemStruct witchitem[WITCH_ITEMS];
#if !defined(SPAWN) && VERSION == 100
#ifdef PAD_LOADSAVE
PAD_NAMES(stores_numpremium, 0, 0, 2, 6)
#else
PAD_NAMES(stores_numpremium, 0, 0, 2, 4)
#endif
#endif
extern int numpremium;
extern ItemStruct healitem[20];
extern ItemStruct golditem;
extern BYTE *pSTextSlidCels;
#if !defined(SPAWN) && VERSION == 100
#ifdef PAD_LOADSAVE
PAD_NAMES(stores_pSTextSpinCels, 0, 0, 0, 5)
#else
PAD_NAMES(stores_pSTextSpinCels, 0, 0, 0, 7)
#endif
#endif
extern BYTE *pSTextSpinCels;
extern int boylevel;
#if !defined(SPAWN) && VERSION == 100
PAD_NAMES(stores_smithitem, 0, 0, 0, 6)
#endif
extern ItemStruct smithitem[SMITH_ITEMS];
extern int stextdown;
extern char stextflag;

void InitStores();
void SetupTownStores();
void FreeStoreMem();
void PrintSString(int x, int y, BOOL cjustflag, const char *str, char col, int val);
void DrawSLine(int y);
void DrawSTextHelp();
void ClearSText(int s, int e);
void StartStore(char s);
void DrawSText();
void STextESC();
void STextUp();
void STextDown();
void STextPrior();
void STextNext();
void SetGoldCurs(int pnum, int i);
void SetSpdbarGoldCurs(int pnum, int i);
void TakePlrsMoney(int cost);
void STextEnter();
void CheckStoreBtn();
void ReleaseStoreBtn();

/* rdata */

extern int SStringY[24];

#endif /* __STORES_H__ */
