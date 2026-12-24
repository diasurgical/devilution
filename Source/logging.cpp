/**
 * @file logging.cpp
 *
 * Implementation of logging functionality.
 */
#include "all.h"
#include "../3rdParty/Storm/Source/storm.h"

#if VERSION >= 105
static CCritSect sgMemCrit;
/** Has the log file not yet been created. */
BOOL log_not_created = TRUE;
/** Handle to the log file. */
HANDLE log_file = INVALID_HANDLE_VALUE;
CHAR FileName[MAX_PATH] = { 0 };
char log_buffer[388] = { 0 };
LPCVOID lpAddress = { 0 };
DWORD nNumberOfBytesToWrite = 0;

/** unused */
void __cdecl log_vprintf_unused(char *msg, const char *pszFmt, va_list va)
{
	_vsnprintf(msg, 0x200, pszFmt, va);
}

/* data */

static void log_get_version(VS_FIXEDFILEINFO *file_info)
{
	DWORD size, len, dwHandle;
	unsigned int puLen;
	void *version;
	char Filename[MAX_PATH];
	LPVOID lpBuffer;

	memset(file_info, 0, sizeof(*file_info));
	if (GetModuleFileName(0, Filename, sizeof(Filename))) {
		size = GetFileVersionInfoSize(Filename, &dwHandle);
		if (size) {
			version = VirtualAlloc(0, size, MEM_COMMIT, PAGE_READWRITE);
			if (GetFileVersionInfo(Filename, 0, size, version) && VerQueryValue(version, "\\", &lpBuffer, &puLen)) {
				len = puLen;
				if (puLen >= 52)
					len = 52;
				memcpy(file_info, lpBuffer, len);
			}
			VirtualFree(version, 0, MEM_RELEASE);
		}
	}
}

static HANDLE log_create()
{
	char *last_slash_pos;
	HANDLE fh;
	VS_FIXEDFILEINFO file_info;
#if VERSION >= 107
	DWORD i;
	char buf[32];
#else
	int i;
	char buf[32];
	DWORD size;
#endif

	if (log_not_created) {
		char filename_tmp[MAX_PATH];
		if (GetModuleFileName(NULL, filename_tmp, sizeof filename_tmp) == 0)
			filename_tmp[0] = '\0';
		else {
			last_slash_pos = strrchr(filename_tmp, '\\');
			if (last_slash_pos == NULL)
				filename_tmp[0] = '\0';
			else
				*(last_slash_pos + 1) = '\0';
		}
#if VERSION >= 107
		i = 32;
		if (!GetUserName(buf, &i))
#else
		size = 32;
		if (!GetUserName(buf, &size))
#endif
			buf[0] = '\0';
		log_get_version(&file_info);
		_snprintf(
		    FileName,
		    sizeof(filename_tmp),
		    "%s%s%02u%02u%02u.ERR",
		    filename_tmp,
		    buf,
		    file_info.dwProductVersionMS & 0xFFFF,
		    file_info.dwProductVersionLS >> 16,
		    file_info.dwProductVersionLS & 0xFFFF);
	}
	fh = INVALID_HANDLE_VALUE;
	for (i = log_not_created ? 0 : 1; (int)i < 2; i++) {
		fh = CreateFile(FileName, GENERIC_WRITE, FILE_SHARE_READ, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
		if (fh != INVALID_HANDLE_VALUE) {
			if (GetFileSize(fh, NULL) > 0x10000)
				SetEndOfFile(fh);
			break;
		}
		last_slash_pos = strrchr(FileName, '\\');
		if (!last_slash_pos)
			last_slash_pos = FileName;
		char filename_tmp[MAX_PATH] = "c:\\";
		strcat(filename_tmp, last_slash_pos);
		strcpy(FileName, filename_tmp);
	}
	log_not_created = FALSE;
	return fh;
}

void __cdecl log_flush(BOOL force_close)
{
	DWORD NumberOfBytesWritten;

	sgMemCrit.Enter();
	if (nNumberOfBytesToWrite) {
		if (log_file == INVALID_HANDLE_VALUE) {
			log_file = log_create();
			if (log_file == INVALID_HANDLE_VALUE) {
				nNumberOfBytesToWrite = 0;
				return;
			}
			SetFilePointer(log_file, 0, NULL, FILE_END);
		}
		WriteFile(log_file, lpAddress, nNumberOfBytesToWrite, &NumberOfBytesWritten, 0);
		nNumberOfBytesToWrite = 0;
	}
	if (force_close && log_file != INVALID_HANDLE_VALUE) {
		CloseHandle(log_file);
		log_file = INVALID_HANDLE_VALUE;
	}
	sgMemCrit.Leave();
}

void __cdecl log_printf(const char *pszFmt, ...)
{
	size_t size;
	char *pBuffer;
	char msg[512];
	va_list va;

	sgMemCrit.Enter();
	va_start(va, pszFmt);
	_vsnprintf(msg, 0x200, pszFmt, va);
	va_end(va);
	msg[511] = 0;
	size = strlen(msg);
	if (size + nNumberOfBytesToWrite > 0x1000) {
		log_flush(FALSE);
	}

	if (lpAddress == NULL) {
		lpAddress = (char *)VirtualAlloc((LPVOID)lpAddress, 0x1000, MEM_COMMIT, PAGE_READWRITE);
		pBuffer = (char *)lpAddress;
		nNumberOfBytesToWrite = 0;
	}
	if (lpAddress != NULL) {
		pBuffer = (char *)lpAddress;
		memcpy((char *)lpAddress + nNumberOfBytesToWrite, msg, size);
		nNumberOfBytesToWrite += size;
	}
	sgMemCrit.Leave();
}

void log_dump_computer_info()
{
	char Buffer[64];
	VS_FIXEDFILEINFO file_info;
	SYSTEMTIME SystemTime;
	DWORD pcbBuffer;

	GetLocalTime(&SystemTime);
	pcbBuffer = 64;
	if (!GetUserName(Buffer, &pcbBuffer))
		Buffer[0] = 0;
	log_get_version(&file_info);
	log_printf(
	    "\r\n"
	    "------------------------------------------------------\r\n"
	    "PROGRAM VERSION: %d.%d.%d.%d\r\n"
	    "COMPUTER NAME: %s\r\n"
	    "TIME: %02u/%02u/%02u %02u:%02u:%02u\r\n"
	    "INFO: %s\r\n"
	    "\r\n",
	    file_info.dwProductVersionMS >> 16,
	    file_info.dwProductVersionMS & 0xFFFF,
	    file_info.dwProductVersionLS >> 16,
	    file_info.dwProductVersionLS & 0xFFFF,
	    Buffer,
	    SystemTime.wMonth,
	    SystemTime.wDay,
	    SystemTime.wYear % 100,
	    SystemTime.wHour,
	    SystemTime.wMinute,
	    SystemTime.wSecond,
	    log_buffer);
}
#endif
