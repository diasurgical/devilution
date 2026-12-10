/**
 * @file sound.cpp
 *
 * Implementation of functions setting up the audio pipeline.
 */
#include "all.h"
#include "../3rdParty/Storm/Source/storm.h"
#if defined(HELLFIRE) && HELLFIRE_VERSION >= 101
PAD_NAMES(sound, 0, 0, 4, 7)
#elif defined(HELLFIRE) && HELLFIRE_VERSION == 100
PAD_NAMES(sound, 0, 0, 0, 1)
#elif VERSION == 104
PAD_NAMES(sound, 0, 0, 0, 3)
#elif VERSION == 103
PAD_NAMES(sound, 0, 0, 0, b)
#elif VERSION == 102
PAD_NAMES(sound, 0, 0, 1, 9)
#elif defined(SPAWN) && VERSION == 100
PAD_NAMES(sound, 0, 0, 1, 4)
#endif

// Line numbers of the error reports: 1.02-1.07's SOUND.CPP was 4 lines shorter above snd_play_snd, and
// 1.02-1.07 and Hellfire both lack 4 lines above sound_file_load; 1.00's was shorter still
#if VERSION == 100
#define SND_LINE(l) ((l) - ((l) < 300 ? 19 : (l) < 400 ? 23 : 25))
#elif VERSION >= 102 && VERSION <= 107
#define SND_LINE(l) ((l) - ((l) < 300 ? 4 : 8))
#elif defined(HELLFIRE)
#define SND_LINE(l) ((l) - ((l) < 300 ? 0 : 4))
#else
#define SND_LINE(l) (l)
#endif

static const char szSoundVolume[] = "Sound Volume";
static const char szMusicVolume[] = "Music Volume";
#ifdef HELLFIRE
// Hellfire reads and writes the volumes under gszProgKey
#define sgszAppName gszProgKey
#else
static const char sgszAppName[] = APP_NAME;
#endif
BOOLEAN gbMusicOn = TRUE;
/** Specifies whether sound effects are enabled. */
BOOLEAN gbSoundOn = TRUE;
/** Specifies that no duplicate audio channel should be used. */
BOOLEAN gbDupSounds = TRUE;
/** Specifies the active background music track id. */
int sgnMusicTrack = NUM_MUSIC;
/** Contains the audio channels used for playback of sounds. */
LPDIRECTSOUNDBUFFER DSBs[8] = { 0 };
LPDIRECTSOUND sglpDS = { 0 };
BOOLEAN gbSndInited = 0;
int sglMusicVolume = 0;
int sglSoundVolume = 0;
/** Provides a handle to the dynamic library dsound.dll. */
HMODULE hDsound_dll = 0;
/** Specifies whether background music is enabled. */
HANDLE sghMusic = 0;
LPDIRECTSOUNDBUFFER sglpDSB = { 0 };
/** Maps from track ID to track name. */
const char *sgszMusicTracks[NUM_MUSIC] = {
#ifdef SPAWN
	"Music\\sTowne.wav",
	"Music\\sLvla.wav",
	"Music\\sLvla.wav",
	"Music\\sLvla.wav",
	"Music\\sLvla.wav",
#ifdef HELLFIRE
	"Music\\sLvla.wav",
	"Music\\sLvla.wav",
#endif
	"Music\\sintro.wav",
#else
	"Music\\DTowne.wav",
	"Music\\DLvlA.wav",
	"Music\\DLvlB.wav",
	"Music\\DLvlC.wav",
	"Music\\DLvlD.wav",
#ifdef HELLFIRE
	"Music\\DLvlE.wav",
	"Music\\DLvlF.wav",
#endif
	"Music\\Dintro.wav",
#endif
};
char unk_volume[4][2] = {
	{ 15, -16 },
	{ 15, -16 },
	{ 30, -31 },
	{ 30, -31 }
};

/* data */

void snd_update(BOOL bStopAll)
{
	DWORD dwStatus, i;

	for (i = 0; i < 8; i++) {
		if (!DSBs[i])
			continue;

		if (!bStopAll && DSBs[i]->GetStatus(&dwStatus) == DS_OK && dwStatus == DSBSTATUS_PLAYING)
			continue;

		DSBs[i]->Stop();
		DSBs[i]->Release();

		DSBs[i] = NULL;
	}
}

static LPDIRECTSOUNDBUFFER sound_dup_channel(LPDIRECTSOUNDBUFFER DSB)
{
	DWORD i;

	if (!gbDupSounds) {
		return NULL;
	}

	for (i = 0; i < 8; i++) {
		if (!DSBs[i]) {
			if (sglpDS->DuplicateSoundBuffer(DSB, &DSBs[i]) != DS_OK) {
				return NULL;
			}

			return DSBs[i];
		}
	}

	return NULL;
}

static void snd_get_volume(const char *value_name, int *value)
{
	int v = *value;
	if (!SRegLoadValue(sgszAppName, value_name, 0, &v)) {
		v = VOLUME_MAX;
	}
	*value = v;

	if (*value < VOLUME_MIN) {
		*value = VOLUME_MIN;
	} else if (*value > VOLUME_MAX) {
		*value = VOLUME_MAX;
	}
	*value -= *value % 100;
}

static void snd_set_volume(const char *key, int value)
{
	SRegSaveValue(sgszAppName, key, 0, value);
}

static BOOL sound_file_reload(TSnd *sound_file, LPDIRECTSOUNDBUFFER DSB)
{
	DWORD size1;
	HRESULT error_code;
	BOOL rv;
	LPVOID buf2;
	HANDLE file;
	DWORD size2;
	LPVOID buf1;

	if (DSB->Restore() != DS_OK)
		return FALSE;

#if VERSION == 100
	WOpenFile(sound_file->sound_path, &file, FALSE);
	WSetFilePointer(file, sound_file->chunk.dwOffset, NULL, FILE_BEGIN);

	error_code = DSB->Lock(0, sound_file->chunk.dwSize, &buf1, &size1, &buf2, &size2, 0);
	if (error_code != DS_OK)
		DSErrMsg(error_code, 164, "C:\\Src\\Diablo\\Source\\SOUND.CPP");
	WReadFile(file, buf1, size1);
	error_code = DSB->Unlock(buf1, size1, buf2, size2);
	if (error_code != DS_OK)
		DSErrMsg(error_code, 170, "C:\\Src\\Diablo\\Source\\SOUND.CPP");

	WCloseFile(file);

	return TRUE;
#else
	rv = FALSE;

	WOpenFile(sound_file->sound_path, &file, FALSE);
	WSetFilePointer(file, sound_file->chunk.dwOffset, NULL, FILE_BEGIN);

	error_code = DSB->Lock(0, sound_file->chunk.dwSize, &buf1, &size1, &buf2, &size2, 0);
	if (error_code == DS_OK) {
		WReadFile(file, buf1, size1);
		error_code = DSB->Unlock(buf1, size1, buf2, size2);
		if (error_code == DS_OK)
			rv = TRUE;
	}

	WCloseFile(file);

	return rv;
#endif
}

void snd_stop_snd(TSnd *pSnd)
{
	if (pSnd && pSnd->DSB)
		pSnd->DSB->Stop();
}

BOOL snd_playing(TSnd *pSnd)
{
	DWORD dwStatus;
#if VERSION == 100
	HRESULT error_code;
#endif

	if (!pSnd)
		return FALSE;

	if (pSnd->DSB == NULL)
		return FALSE;

#if VERSION == 100
	error_code = pSnd->DSB->GetStatus(&dwStatus);
	if (error_code != DS_OK)
		DSErrMsg(error_code, 196, "C:\\Src\\Diablo\\Source\\SOUND.CPP");
#else
	if (pSnd->DSB->GetStatus(&dwStatus) != DS_OK)
		return FALSE;
#endif

	return dwStatus == DSBSTATUS_PLAYING;
}

void snd_play_snd(TSnd *pSnd, int lVolume, int lPan)
{
	LPDIRECTSOUNDBUFFER DSB;
	DWORD tc;
	HRESULT error_code;

	if (!pSnd || !gbSoundOn) {
		return;
	}

	DSB = pSnd->DSB;
	if (DSB == NULL) {
		return;
	}

	tc = GetTickCount();
	if (tc - pSnd->start_tc < 80) {
		GetTickCount(); // BUGFIX: unnecessary GetTickCount
		return;
	}

	if (snd_playing(pSnd)) {
		DSB = sound_dup_channel(pSnd->DSB);
		if (DSB == NULL) {
			return;
		}
	}

	lVolume += sglSoundVolume;
	if (lVolume < VOLUME_MIN) {
		lVolume = VOLUME_MIN;
	} else if (lVolume > VOLUME_MAX) {
		lVolume = VOLUME_MAX;
	}
#if VERSION == 100
	error_code = DSB->SetVolume(lVolume);
	if (error_code != DS_OK)
		DSErrMsg(error_code, 236, "C:\\Src\\Diablo\\Source\\SOUND.CPP");
	error_code = DSB->SetPan(lPan);
	if (error_code != DS_OK)
		DSErrMsg(error_code, 239, "C:\\Src\\Diablo\\Source\\SOUND.CPP");
#else
	DSB->SetVolume(lVolume);
	DSB->SetPan(lPan);
#endif

	error_code = DSB->Play(0, 0, 0);

	if (error_code != DSERR_BUFFERLOST) {
		if (error_code != DS_OK) {
			DSErrMsg(error_code, SND_LINE(261), "C:\\Src\\Diablo\\Source\\SOUND.CPP");
		}
	} else if (sound_file_reload(pSnd, DSB)) {
		DSB->Play(0, 0, 0);
	}

	pSnd->start_tc = tc;
}

static void sound_CreateSoundBuffer(TSnd *sound_file)
{
	DSBUFFERDESC DSB;
	HRESULT error_code;
	ZeroMemory(&DSB, sizeof(DSBUFFERDESC));

	DSB.dwSize = sizeof(DSBUFFERDESC);
	DSB.dwFlags = DSBCAPS_CTRLVOLUME | DSBCAPS_CTRLPAN | DSBCAPS_STATIC;
	DSB.dwBufferBytes = sound_file->chunk.dwSize;
	DSB.lpwfxFormat = &sound_file->fmt;
	error_code = sglpDS->CreateSoundBuffer(&DSB, &sound_file->DSB, NULL);
	if (error_code != ERROR_SUCCESS)
		DSErrMsg(error_code, SND_LINE(282), "C:\\Src\\Diablo\\Source\\SOUND.CPP");
}

TSnd *sound_file_load(const char *path)
{
	TSnd *pSnd;
	DWORD size2;
	LPVOID buf2;
	HANDLE file;
	BYTE *wave_file;
	LPVOID buf1;
	DWORD size1;
	HRESULT error_code;

	if (!sglpDS)
		return NULL;

	WOpenFile(path, &file, FALSE);
	pSnd = (TSnd *)DiabloAllocPtr(sizeof(TSnd));
	ZeroMemory(pSnd, sizeof(TSnd));
	pSnd->sound_path = path;
	pSnd->start_tc = GetTickCount() - 80 - 1;

	wave_file = LoadWaveFile(file, &pSnd->fmt, &pSnd->chunk);
	if (!wave_file)
		app_fatal("Invalid sound format on file %s", pSnd->sound_path);

	sound_CreateSoundBuffer(pSnd);

	error_code = pSnd->DSB->Lock(0, pSnd->chunk.dwSize, &buf1, &size1, &buf2, &size2, 0);
	if (error_code != DS_OK)
		DSErrMsg(error_code, SND_LINE(318), "C:\\Src\\Diablo\\Source\\SOUND.CPP");

	memcpy(buf1, wave_file + pSnd->chunk.dwOffset, size1);

	error_code = pSnd->DSB->Unlock(buf1, size1, buf2, size2);
	if (error_code != DS_OK)
		DSErrMsg(error_code, SND_LINE(325), "C:\\Src\\Diablo\\Source\\SOUND.CPP");

	j_mem_free_dbg((void *)wave_file);
	WCloseFile(file);

	return pSnd;
}

void sound_file_cleanup(TSnd *sound_file)
{
	if (sound_file) {
		if (sound_file->DSB) {
			sound_file->DSB->Stop();
			sound_file->DSB->Release();
			sound_file->DSB = NULL;
		}

		mem_free_dbg(sound_file);
	}
}

static void sound_create_primary_buffer(HANDLE music_track)
{
	HRESULT error_code;
	DSBUFFERDESC dsbuf;
	WAVEFORMATEX format;

	if (music_track == NULL) {
		ZeroMemory(&dsbuf, sizeof(DSBUFFERDESC));
		dsbuf.dwSize = sizeof(DSBUFFERDESC);
		dsbuf.dwFlags = DSBCAPS_PRIMARYBUFFER;

		error_code = sglpDS->CreateSoundBuffer(&dsbuf, &sglpDSB, NULL);
		if (error_code != DS_OK)
			DSErrMsg(error_code, SND_LINE(375), "C:\\Src\\Diablo\\Source\\SOUND.CPP");
	}

	if (sglpDSB) {
		DSCAPS dsbcaps;
		dsbcaps.dwSize = sizeof(DSCAPS);

		error_code = sglpDS->GetCaps(&dsbcaps);
		if (error_code != DS_OK)
			DSErrMsg(error_code, SND_LINE(383), "C:\\Src\\Diablo\\Source\\SOUND.CPP");

		if (!music_track || !LoadWaveFormat(music_track, &format)) {
			ZeroMemory(&format, sizeof(WAVEFORMATEX));
			format.wFormatTag = WAVE_FORMAT_PCM;
			format.nSamplesPerSec = 22050;
			format.wBitsPerSample = 16;
			format.cbSize = 0;
		}

		format.nChannels = 2;
		format.nBlockAlign = format.nChannels * format.wBitsPerSample / 8;
		format.nAvgBytesPerSec = format.nSamplesPerSec * format.nBlockAlign;

#if VERSION == 100
		error_code = sglpDSB->SetFormat(&format);
		if (error_code != DS_OK && error_code != DSERR_BADFORMAT && error_code != DSERR_PRIOLEVELNEEDED)
			if (error_code != DS_OK) // checked twice in 1.00's code
				DSErrMsg(error_code, 384, "C:\\Src\\Diablo\\Source\\SOUND.CPP");
#else
		sglpDSB->SetFormat(&format);
#endif
	}
}

static HRESULT sound_DirectSoundCreate(LPGUID lpGuid, LPDIRECTSOUND *ppDS, LPUNKNOWN pUnkOuter)
{
	HRESULT(WINAPI * DirectSoundCreate)
	(LPGUID lpGuid, LPDIRECTSOUND * ppDS, LPUNKNOWN pUnkOuter);

	if (hDsound_dll == NULL) {
		hDsound_dll = LoadLibrary("dsound.dll");
	}
	if (hDsound_dll == NULL) {
		ErrDlg(IDD_DIALOG5, GetLastError(), "C:\\Src\\Diablo\\Source\\SOUND.CPP", SND_LINE(422));
	}

	DirectSoundCreate = (HRESULT(WINAPI *)(LPGUID, LPDIRECTSOUND *, LPUNKNOWN))GetProcAddress(hDsound_dll, "DirectSoundCreate");
	if (DirectSoundCreate == NULL) {
		ErrDlg(IDD_DIALOG5, GetLastError(), "C:\\Src\\Diablo\\Source\\SOUND.CPP", SND_LINE(427));
	}
	return DirectSoundCreate(lpGuid, ppDS, pUnkOuter);
}

void snd_init(HWND hWnd)
{
	int error_code;
	snd_get_volume(szSoundVolume, &sglSoundVolume);
	gbSoundOn = sglSoundVolume > VOLUME_MIN;

	snd_get_volume(szMusicVolume, &sglMusicVolume);
	gbMusicOn = sglMusicVolume > VOLUME_MIN;

	error_code = sound_DirectSoundCreate(NULL, &sglpDS, NULL);
	if (error_code != DS_OK)
		sglpDS = NULL;

	if (sglpDS && sglpDS->SetCooperativeLevel(hWnd, DSSCL_EXCLUSIVE) == DS_OK)
		sound_create_primary_buffer(NULL);

	SVidInitialize(sglpDS);
	SFileDdaInitialize(sglpDS);

	gbSndInited = sglpDS != NULL;
}

void sound_cleanup()
{
	snd_update(TRUE);
	SVidDestroy();
	SFileDdaDestroy();

	if (sglpDS) {
		sglpDS->Release();
		sglpDS = NULL;
	}

	if (gbSndInited) {
		gbSndInited = FALSE;
		snd_set_volume(szSoundVolume, sglSoundVolume);
		snd_set_volume(szMusicVolume, sglMusicVolume);
	}
}

void music_stop()
{
	if (sghMusic) {
		SFileDdaEnd(sghMusic);
		SFileCloseFile(sghMusic);
		sghMusic = NULL;
		sgnMusicTrack = NUM_MUSIC;
	}
}

void music_start(int nTrack)
{
	BOOL success;

	assert((DWORD)nTrack < NUM_MUSIC);
	music_stop();
	if (sglpDS && gbMusicOn) {
#ifdef _DEBUG
		SFileEnableDirectAccess(FALSE);
#endif
		success = SFileOpenFile(sgszMusicTracks[nTrack], &sghMusic);
#ifdef _DEBUG
		SFileEnableDirectAccess(TRUE);
#endif
		sound_create_primary_buffer(sghMusic);
		if (!success) {
			sghMusic = NULL;
		} else {
			SFileDdaBeginEx(sghMusic, 0x40000, 0x40000, 0, sglMusicVolume, 0, 0);
			sgnMusicTrack = nTrack;
		}
	}
}

void sound_disable_music(BOOL disable)
{
	if (disable) {
		music_stop();
	} else if (sgnMusicTrack != NUM_MUSIC) {
		music_start(sgnMusicTrack);
	}
}

int sound_get_or_set_music_volume(int volume)
{
	if (volume == 1)
		return sglMusicVolume;

	sglMusicVolume = volume;

	if (sghMusic)
		SFileDdaSetVolume(sghMusic, volume, 0);

	return sglMusicVolume;
}

int sound_get_or_set_sound_volume(int volume)
{
	if (volume == 1)
		return sglSoundVolume;

	sglSoundVolume = volume;

	return sglSoundVolume;
}
