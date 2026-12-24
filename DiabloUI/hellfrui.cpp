// Import stub for Hellfire's hellfrui.dll: its exports, with Hellfire's arguments where Hellfire calls them.
// Built for its import library (hellfrui.lib), which the Hellfire build links. All 29 are exported: an
// import's hint is its index in the DLL's name table.
#include <windows.h>
#include <ddraw.h>
#include <dsound.h>
#include <time.h>

#ifndef HELLFIRE
#define HELLFIRE 101
#endif
#include "..\defs.h"
#include "..\enums.h"
#include "..\structs.h"
#include "..\3rdParty\Storm\Source\storm.h"
#include "diabloui.h"

#define rBool { return TRUE; }
#define rVoid { return; }
#define rInt { return 0; }

void __stdcall UiDestroy() rVoid;
BOOL __stdcall UiTitleDialog(int a1) rBool;
void __stdcall UiInitialize() rVoid;
BOOL __stdcall UiCopyProtError(int *pdwResult) rBool;
void __stdcall UiAppActivate(BOOL bActive) rVoid;
BOOL __stdcall UiSupportDialog(int a1) rBool;
BOOL __stdcall UiCreditsDialog(int a1) rBool;
BOOL __stdcall UiMainMenuDialog(const char *name, int *pdwResult, BOOLEAN multi, void(__stdcall *fnSound)(const char *file), int attractTimeOut) rBool;
#if HELLFIRE >= 101
BOOL __stdcall UiSelHeroSingDialog(BOOL(__stdcall *fninfo)(BOOL(__stdcall *fninfofunc)(_uiheroinfo *)), BOOL(__stdcall *fncreate)(_uiheroinfo *), BOOL(__stdcall *fnremove)(_uiheroinfo *), BOOL(__stdcall *fnstats)(unsigned int, _uidefaultstats *), int *dlgresult, char *name, int *difficulty, BOOLEAN bard, BOOLEAN barbarian) rBool;
BOOL __stdcall UiSelHeroMultDialog(BOOL(__stdcall *fninfo)(BOOL(__stdcall *fninfofunc)(_uiheroinfo *)), BOOL(__stdcall *fncreate)(_uiheroinfo *), BOOL(__stdcall *fnremove)(_uiheroinfo *), BOOL(__stdcall *fnstats)(unsigned int, _uidefaultstats *), int *dlgresult, char *name, BOOLEAN bard, BOOLEAN barbarian) rBool;
#else
BOOL __stdcall UiSelHeroSingDialog(BOOL(__stdcall *fninfo)(BOOL(__stdcall *fninfofunc)(_uiheroinfo *)), BOOL(__stdcall *fncreate)(_uiheroinfo *), BOOL(__stdcall *fnremove)(_uiheroinfo *), BOOL(__stdcall *fnstats)(unsigned int, _uidefaultstats *), int *dlgresult, char *name, int *difficulty, BOOLEAN bard) rBool;
BOOL __stdcall UiSelHeroMultDialog(BOOL(__stdcall *fninfo)(BOOL(__stdcall *fninfofunc)(_uiheroinfo *)), BOOL(__stdcall *fncreate)(_uiheroinfo *), BOOL(__stdcall *fnremove)(_uiheroinfo *), BOOL(__stdcall *fnstats)(unsigned int, _uidefaultstats *), int *dlgresult, char *name, BOOLEAN bard) rBool;
#endif
BOOL __stdcall UiProgressDialog(HWND window, const char *msg, int enable, int (*fnfunc)(), int rate) rBool;
int __stdcall UiSelectGame(int a1, _SNETPROGRAMDATA *client_info, _SNETPLAYERDATA *user_info, _SNETUIDATA *ui_info, _SNETVERSIONDATA *file_info, int *a6) rInt;
int __stdcall UiSelectProvider(int a1, _SNETPROGRAMDATA *client_info, _SNETPLAYERDATA *user_info, _SNETUIDATA *ui_info, _SNETVERSIONDATA *file_info, int *type) rInt;
BOOL __stdcall UiCategoryCallback(int a1, int a2, int a3, int a4, int a5, DWORD *a6, DWORD *a7) rBool;
BOOL __stdcall UiGetDataCallback(int game_type, int data_code, void *a3, int a4, int a5) rBool;
BOOL __stdcall UiAuthCallback(int a1, char *a2, char *a3, char a4, char *a5, LPSTR lpBuffer, int cchBufferMax) rBool;
BOOL __stdcall UiSoundCallback(int a1, int type, int a3) rBool;
void __stdcall UiMessageBoxCallback(HWND hWnd, char *lpText, LPCSTR lpCaption, UINT uType) rVoid;
BOOL __stdcall UiDrawDescCallback(int game_type, COLORREF color, LPCSTR lpString, char *a4, int a5, UINT align, time_t a7, HDC *a8) rBool;
BOOL __stdcall UiCreateGameCallback(int a1, int a2, int a3, int a4, int a5, int a6) rBool;
BOOL __stdcall UiArtCallback(int game_type, unsigned int art_code, PALETTEENTRY *pPalette, BYTE *pBuffer, DWORD dwBuffersize, DWORD *pdwWidth, DWORD *pdwHeight, DWORD *pdwBpp) rBool;
BOOL __stdcall UiCreatePlayerDescription(_uiheroinfo *info, DWORD mode, char *desc) rBool;

// not used by Hellfire
BOOL __stdcall UiBetaDisclaimer(int a1) rBool;
void __stdcall UiCreateGameCriteria(_uiheroinfo *pInfo, char *str) rVoid;
BOOL __stdcall UiGetDefaultStats(int pclass, _uidefaultstats *pStats) rBool;
BOOL __stdcall UiLogonDialog(int a1) rBool;
void __stdcall UiOnPaint(int a1) rVoid;
void __stdcall UiSetBackgroundBitmap(int a1, PALETTEENTRY *a2, int a3, int a4, int a5) rVoid;
void __stdcall UiSetSpawned(BOOL bSpawned) rVoid;
