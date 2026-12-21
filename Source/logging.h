/**
 * @file logging.h
 *
 * Interface of logging functionality.
 */
#ifndef __LOGGING_H__
#define __LOGGING_H__

#if !defined(SPAWN) && VERSION == 100
#ifdef PAD_MISSILES
PAD_NAMES(logging_FileName, 0, 0, 0, d)
#else
PAD_NAMES(logging_FileName, 0, 0, 0, 9)
#endif
#endif
extern CHAR FileName[MAX_PATH];
extern LPCVOID lpAddress;
extern DWORD nNumberOfBytesToWrite;

void __cdecl log_flush(BOOL force_close);
void __cdecl log_printf(const char *pszFmt, ...); // LogMessage
void log_dump_computer_info();

/* data */

extern HANDLE log_file;

#endif /* __LOGGING_H__ */
