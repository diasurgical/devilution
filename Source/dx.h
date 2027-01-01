/**
 * @file dx.h
 *
 * Interface of functions setting up the graphics pipeline.
 */
#ifndef __DX_H__
#define __DX_H__

extern IDirectDraw *lpDD;
extern IDirectDrawPalette *lpDDPal;
PAD_100(dx_gpBuffer, 0, 0, 0, 3)
#ifdef PAD_S100_INV
PAD_NAMES(dx_gpBuffer_s100, 0, 0, 0, a)
#endif
extern BYTE *gpBuffer;
extern IDirectDrawSurface *lpDDSBackBuf;
extern IDirectDrawSurface *lpDDSPrimary;
extern char gbForceBackBuf;
extern char gbUseDDEmulation;

void dx_init(HWND hWnd);
void lock_buf(BYTE idx);
void unlock_buf(BYTE idx);
void dx_cleanup();
void dx_reinit();
void j_dx_reinit();

#endif /* __DX_H__ */
