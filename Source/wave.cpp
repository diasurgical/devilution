/**
 * @file wave.cpp
 *
 * Implementation of functionality for loading and processing wave files.

 */
#include "all.h"
#include "../3rdParty/Storm/Source/storm.h"
#if VERSION == 104
PAD_NAMES(wave, 0, 0, 3, 6)
#elif VERSION == 103
PAD_NAMES(wave, 0, 0, 1, 0)
#elif VERSION == 102
PAD_NAMES(wave, 0, 0, 3, f)
#endif

#if !defined(SPAWN) && VERSION == 100
PAD_NAMES(wave_WGetFileArchive, 0, 0, 0, 3)
#endif
static void WGetFileArchive(HANDLE hsFile, DWORD *retries, const char *FileName)
{
	HANDLE archive;

	if (*retries >= 5)
		FileErrDlg(FileName);

#if VERSION == 100
	if (hsFile && SFileGetFileArchive(hsFile, &archive) && ghsMainArchive != archive) {
#else
	if (hsFile && SFileGetFileArchive(hsFile, &archive) && archive != ghsMainArchive) {
#endif
		Sleep(20);
		(*retries)++;
#if VERSION == 100
	} else
		InsertCDDlg();
#else
	} else if (!InsertCDDlg())
		FileErrDlg(FileName);
#endif
}

void WCloseFile(HANDLE file)
{
	SFileCloseFile(file);
}

LONG WGetFileSize(HANDLE hsFile, DWORD *lpFileSizeHigh)
{
	DWORD retry = 0;
	LONG ret;

	while ((ret = SFileGetFileSize(hsFile, lpFileSizeHigh)) == 0)
		WGetFileArchive(hsFile, &retry, NULL);

	return ret;
}

BOOL WOpenFile(const char *FileName, HANDLE *phsFile, BOOL mayNotExist)
{
	DWORD retry = 0;

	while (1) {
		if (SFileOpenFile(FileName, phsFile))
			return TRUE;
		if (mayNotExist && DERROR() == ERROR_FILE_NOT_FOUND)
			break;
		WGetFileArchive(NULL, &retry, FileName);
	}
	return FALSE;
}

void WReadFile(HANDLE hsFile, LPVOID buf, DWORD to_read)
{
	DWORD retry = 0;
	DWORD readed;
#if VERSION == 100
	while (to_read) {
		if (SFileReadFile(hsFile, buf, to_read, &readed, NULL))
			break;
		buf = (BYTE *)buf + readed;
		to_read -= readed;
		WGetFileArchive(hsFile, &retry, NULL);
	}
#else
	int initial_pos = WSetFilePointer(hsFile, 0, NULL, FILE_CURRENT);

	while (!SFileReadFile(hsFile, buf, to_read, &readed, NULL)) {
		WGetFileArchive(hsFile, &retry, NULL);
		WSetFilePointer(hsFile, initial_pos, NULL, FILE_BEGIN);
	}
#endif
}

int WSetFilePointer(HANDLE file1, int offset, HANDLE file2, int whence)
{
	DWORD retry = 0;
	int result;

	while (1) {
		result = SFileSetFilePointer(file1, offset, file2, whence);
		if (result != -1)
			break;
		WGetFileArchive(file1, &retry, NULL);
	}
	return result;
}

static void FreeMemFile(MEMFILE *pMemFile);
static BOOL ReadWaveFile(MEMFILE *pMemFile, WAVEFORMATEX *pwfx, CKINFO *chunk);
static BOOL ReadMemFile(MEMFILE *pMemFile, void *lpBuf, size_t length);
static void FillMemFile(MEMFILE *pMemFile);
static int SeekMemFile(MEMFILE *pMemFile, LONG lDist, DWORD dwMethod);
static BOOL ReadWaveSection(MEMFILE *pMemFile, DWORD id, CKINFO *chunk);

static void FillMemFile(MEMFILE *pMemFile)
{
	DWORD to_read;
	assert(pMemFile);
	WSetFilePointer(pMemFile->file, pMemFile->offset, NULL, FILE_BEGIN);
	to_read = pMemFile->end - pMemFile->offset;
	to_read = min(pMemFile->buf_len, to_read);
	if (to_read)
		WReadFile(pMemFile->file, pMemFile->buf, to_read);
	pMemFile->bytes_to_read = to_read;
	pMemFile->dist = 0;
}

static void AllocateMemFile(HANDLE hsFile, MEMFILE *pMemFile, DWORD dwPos)
{
	assert(hsFile);
	assert(pMemFile);
	ZeroMemory(pMemFile, sizeof(*pMemFile));
	pMemFile->end = WGetFileSize(hsFile, NULL);
	pMemFile->buf_len = max(dwPos, 4096);
	pMemFile->buf_len = min(pMemFile->buf_len, pMemFile->end);
	pMemFile->buf = DiabloAllocPtr(pMemFile->buf_len);
	pMemFile->file = hsFile;
}

static void FreeMemFile(MEMFILE *pMemFile)
{
	assert(pMemFile);
	MemFreeDbg(pMemFile->buf);
}

static BOOL ReadMemFile(MEMFILE *pMemFile, void *lpBuf, size_t length)
{
	assert(pMemFile);
	assert(lpBuf);
	while (length) {
		size_t to_copy;
		if (!pMemFile->bytes_to_read)
			FillMemFile(pMemFile);
		to_copy = min(length, pMemFile->bytes_to_read);
		if (!to_copy)
			return FALSE;
		memcpy(lpBuf, &pMemFile->buf[pMemFile->dist], to_copy);
		pMemFile->offset += to_copy;
		pMemFile->dist += to_copy;
		pMemFile->bytes_to_read -= to_copy;
		// BUGFIX: lpBuf is not incremented, next read will overwrite data
		length -= to_copy;
	}
	return TRUE;
}

static int SeekMemFile(MEMFILE *pMemFile, LONG lDist, DWORD dwMethod)
{
	assert(dwMethod == FILE_CURRENT);
	assert(lDist >= 0);
	if (lDist < pMemFile->bytes_to_read) {
		pMemFile->bytes_to_read -= lDist;
		pMemFile->dist += lDist;
	} else
		pMemFile->bytes_to_read = 0;
	pMemFile->offset += lDist;
	return pMemFile->offset;
}

static BOOL ReadWaveSection(MEMFILE *pMemFile, DWORD id, CKINFO *chunk)
{
	DWORD hdr[2];

	while (1) {
		if (!ReadMemFile(pMemFile, hdr, sizeof(hdr)))
			return FALSE;
		if (hdr[0] == id)
			break;
		if (SeekMemFile(pMemFile, hdr[1], FILE_CURRENT) == -1)
			return FALSE;
	}

	chunk->dwSize = hdr[1];
	chunk->dwOffset = SeekMemFile(pMemFile, 0, FILE_CURRENT);
	return chunk->dwOffset != (DWORD)-1;
}

static BOOL ReadWaveFile(MEMFILE *pMemFile, WAVEFORMATEX *pwfx, CKINFO *chunk)
{
	MMCKINFO hdr;
	CKINFO fmt;
	PCMWAVEFORMAT wf;

	assert(pMemFile);
	assert(pwfx);
	if (!ReadMemFile(pMemFile, &hdr, 12))
		return FALSE;
	if (hdr.ckid != FOURCC_RIFF || hdr.fccType != MAKEFOURCC('W', 'A', 'V', 'E'))
		return FALSE;
	if (!ReadWaveSection(pMemFile, MAKEFOURCC('f', 'm', 't', ' '), &fmt))
		return FALSE;
	if (fmt.dwSize < sizeof(PCMWAVEFORMAT))
		return FALSE;
	if (!ReadMemFile(pMemFile, &wf, sizeof(wf)))
		return FALSE;
	if (SeekMemFile(pMemFile, fmt.dwSize - sizeof(wf), FILE_CURRENT) == -1)
		return FALSE;

	pwfx->wFormatTag = wf.wf.wFormatTag;
	pwfx->nChannels = wf.wf.nChannels;
	pwfx->nSamplesPerSec = wf.wf.nSamplesPerSec;
	pwfx->nAvgBytesPerSec = wf.wf.nAvgBytesPerSec;
	pwfx->nBlockAlign = wf.wf.nBlockAlign;
	pwfx->wBitsPerSample = wf.wBitsPerSample;
	pwfx->cbSize = 0;
	if (chunk == NULL)
		return TRUE;
	return ReadWaveSection(pMemFile, MAKEFOURCC('d', 'a', 't', 'a'), chunk);
}

BOOL LoadWaveFormat(HANDLE hsFile, WAVEFORMATEX *pwfx)
{
	BOOL ret;
	MEMFILE wave_file;

	AllocateMemFile(hsFile, &wave_file, 0);
	ret = ReadWaveFile(&wave_file, pwfx, NULL);
	FreeMemFile(&wave_file);
	return ret;
}

BYTE *LoadWaveFile(HANDLE hsFile, WAVEFORMATEX *pwfx, CKINFO *chunk)
{
	MEMFILE wave_file;

	AllocateMemFile(hsFile, &wave_file, (DWORD)-1);
	if (!ReadWaveFile(&wave_file, pwfx, chunk)) {
		FreeMemFile(&wave_file);
		return NULL;
	}
	return wave_file.buf;
}

void j_mem_free_dbg(void *p)
{
	mem_free_dbg(p);
}
