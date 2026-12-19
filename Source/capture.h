/**
 * @file capture.h
 *
 * Interface of the screenshot function.
 */
#ifndef __CAPTURE_H__
#define __CAPTURE_H__

void CaptureScreen();
#if !defined(SPAWN) && VERSION == 100
// For DoPanBtn
extern int MouseX;
#endif

#endif /* __CAPTURE_H__ */
