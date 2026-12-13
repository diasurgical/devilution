// Import stub for the diabloui.dll of Diablo 1.00-1.04: the exports those versions import, with their
// arguments (UiSelHeroMultDialog has no hero_is_created). Built with Visual C++ 4.2 for its import library,
// which the 1.00-1.04 builds link.
#include <windows.h>
#include <ddraw.h>
#include <dsound.h>
#include <time.h>

#define VERSION 104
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
void __stdcall UiSetSpawned(BOOL bSpawned) rVoid;
void __stdcall UiInitialize() rVoid;
BOOL __stdcall UiCopyProtError(int *pdwResult) rBool;
void __stdcall UiAppActivate(BOOL bActive) rVoid;
BOOL __stdcall UiSelHeroMultDialog(BOOL(__stdcall *fninfo)(BOOL(__stdcall *fninfofunc)(_uiheroinfo *)), BOOL(__stdcall *fncreate)(_uiheroinfo *), BOOL(__stdcall *fnremove)(_uiheroinfo *), BOOL(__stdcall *fnstats)(unsigned int, _uidefaultstats *), int *dlgresult, char *name) rBool;
BOOL __stdcall UiSelHeroSingDialog(BOOL(__stdcall *fninfo)(BOOL(__stdcall *fninfofunc)(_uiheroinfo *)), BOOL(__stdcall *fncreate)(_uiheroinfo *), BOOL(__stdcall *fnremove)(_uiheroinfo *), BOOL(__stdcall *fnstats)(unsigned int, _uidefaultstats *), int *dlgresult, char *name, int *difficulty) rBool;
BOOL __stdcall UiCreditsDialog(int a1) rBool;
BOOL __stdcall UiMainMenuDialog(const char *name, int *pdwResult, void(__stdcall *fnSound)(const char *file), int attractTimeOut) rBool;
BOOL __stdcall UiProgressDialog(HWND window, const char *msg, int enable, int (*fnfunc)(), int rate) rBool;
BOOL __stdcall UiCategoryCallback(int a1, int a2, int a3, int a4, int a5, DWORD *a6, DWORD *a7) rBool;
BOOL __stdcall UiGetDataCallback(int game_type, int data_code, void *a3, int a4, int a5) rBool;
BOOL __stdcall UiAuthCallback(int a1, char *a2, char *a3, char a4, char *a5, LPSTR lpBuffer, int cchBufferMax) rBool;
BOOL __stdcall UiSoundCallback(int a1, int type, int a3) rBool;
void __stdcall UiMessageBoxCallback(HWND hWnd, char *lpText, LPCSTR lpCaption, UINT uType) rVoid;
BOOL __stdcall UiDrawDescCallback(int game_type, COLORREF color, LPCSTR lpString, char *a4, int a5, UINT align, time_t a7, HDC *a8) rBool;
BOOL __stdcall UiCreateGameCallback(int a1, int a2, int a3, int a4, int a5, int a6) rBool;
BOOL __stdcall UiArtCallback(int game_type, unsigned int art_code, PALETTEENTRY *pPalette, BYTE *pBuffer, DWORD dwBuffersize, DWORD *pdwWidth, DWORD *pdwHeight, DWORD *pdwBpp) rBool;
int __stdcall UiSelectGame(int a1, _SNETPROGRAMDATA *client_info, _SNETPLAYERDATA *user_info, _SNETUIDATA *ui_info, _SNETVERSIONDATA *file_info, int *a6) rInt;
int __stdcall UiSelectProvider(int a1, _SNETPROGRAMDATA *client_info, _SNETPLAYERDATA *user_info, _SNETUIDATA *ui_info, _SNETVERSIONDATA *file_info, int *type) rInt;
BOOL __stdcall UiCreatePlayerDescription(_uiheroinfo *info, DWORD mode, char *desc) rBool;
void __stdcall UiCreateGameCriteria(_uiheroinfo *pInfo, char *str) rVoid;

// Exports no version imports, but the import hints count them: an unknown one sorts between UiInitialize and
// UiMainMenuDialog, and UiSelectRegion may be UiSetBackgroundBitmap (the same place).
extern "C" {
void __stdcall UiInitialize_unknown() rVoid;
void __stdcall UiOnPaint() rVoid;
void __stdcall UiSelectRegion() rVoid;
}
BOOL __stdcall UiBetaDisclaimer(int a1) rBool;
BOOL __stdcall UiGetDefaultStats(int pclass, _uidefaultstats *pStats) rBool;
