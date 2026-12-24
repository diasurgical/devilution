/**
 * @file plrmsg.h
 *
 * Interface of functionality for printing the ingame chat messages.
 */
#ifndef __PLRMSG_H__
#define __PLRMSG_H__

void plrmsg_delay(BOOL delay);
char *ErrorPlrMsg(const char *pszMsg);
#if !defined(HELLFIRE) && VERSION == 105
void __cdecl EventPlrMsg(const char *pszFmt, ...);
#else
size_t __cdecl EventPlrMsg(const char *pszFmt, ...);
#endif
void SendPlrMsg(int pnum, const char *pszStr);
void ClearPlrMsg();
void InitPlrMsg();
void DrawPlrMsg();

#endif /* __PLRMSG_H__ */
