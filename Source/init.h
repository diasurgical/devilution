/**
 * @file init.h
 *
 * Interface of routines for initializing the environment, disable screen saver, load MPQ.
 */
#ifndef __INIT_H__
#define __INIT_H__

extern const char gszAppName[];
extern _SNETVERSIONDATA gVersion;
extern int bActive;
extern WNDPROC CurrentProc;
extern HANDLE ghsMainArchive;
#ifdef HELLFIRE
#if HELLFIRE_VERSION >= 101
extern HANDLE hf_bard_ArchiveHandle;
extern HANDLE hf_Barb_mpqArchive;
#endif
#endif

void init_cleanup(BOOL show_cursor);
void init_create_window(int nCmdShow);
LRESULT __stdcall MainWndProc(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam);
LRESULT __stdcall WindowProc(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam);
WNDPROC SetWindowProc(WNDPROC NewProc);

/* data */

extern char gszVersionNumber[MAX_PATH];
extern char gszProductName[MAX_PATH];

#endif /* __INIT_H__ */
