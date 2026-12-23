/**
 * @file loadsave.cpp
 *
 * Implementation of save game functionality.
 */
#include "all.h"

static BYTE *tbuff ZERO;

static char BLoad()
{
	return *tbuff++;
}

static int WLoad()
{
	int rv = *tbuff++ << 24;
	rv |= *tbuff++ << 16;
	rv |= *tbuff++ << 8;
	rv |= *tbuff++;

	return rv;
}

static int ILoad()
{
	int rv = *tbuff++ << 24;
	rv |= *tbuff++ << 16;
	rv |= *tbuff++ << 8;
	rv |= *tbuff++;

	return rv;
}

static BOOL OLoad()
{
	if (*tbuff++ == TRUE)
		return TRUE;
	else
		return FALSE;
}

static void LoadPlayer(int i)
{
	memcpy(&plr[i], tbuff, sizeof(*plr) - (10 * sizeof(void *)));
	tbuff += sizeof(*plr) - (10 * sizeof(void *)); // omit last 10 pointers
}

static void LoadMonster(int i)
{
	memcpy(&monster[i], tbuff, sizeof(*monster) - (3 * sizeof(void *)));
	tbuff += sizeof(*monster) - (3 * sizeof(void *)); // omit last 3 pointers
	SyncMonsterAnim(i);
}

static void LoadMissile(int i)
{
	memcpy(&missile[i], tbuff, sizeof(*missile));
	tbuff += sizeof(*missile);
}

static void LoadObject(int i)
{
	memcpy(&object[i], tbuff, sizeof(*object));
	tbuff += sizeof(*object);
}

static void LoadItem(int i)
{
	memcpy(&item[i], tbuff, sizeof(*item));
	tbuff += sizeof(*item);
	GetItemFrm(i);
}

static void LoadPremium(int i)
{
	memcpy(&premiumitem[i], tbuff, sizeof(*premiumitem));
	tbuff += sizeof(*premiumitem);
}

static void LoadQuest(int i)
{
	memcpy(&quests[i], tbuff, sizeof(*quests));
	tbuff += sizeof(*quests);
	ReturnLvlX = WLoad();
	ReturnLvlY = WLoad();
	ReturnLvl = WLoad();
	ReturnLvlT = WLoad();
	DoomQuestState = WLoad();
}

static void LoadLighting(int i)
{
	memcpy(&LightList[i], tbuff, sizeof(*LightList));
	tbuff += sizeof(*LightList);
}

static void LoadVision(int i)
{
	memcpy(&VisionList[i], tbuff, sizeof(*VisionList));
	tbuff += sizeof(*VisionList);
}

static void LoadPortal(int i)
{
	memcpy(&portal[i], tbuff, sizeof(*portal));
	tbuff += sizeof(*portal);
}

#if !defined(SPAWN) && VERSION == 100
PAD_NAMES(loadsave_LoadGame, 0, 0, 5, d)
#endif
/**
 * @brief Load game state
 * @param firstflag Can be set to false if we are simply reloading the current game
 */
void LoadGame(BOOL firstflag)
{
	BYTE *LoadBuff;
	int j, unused; // VC4.2 needs the extra local for register allocation
	int _nobjects;
	int k;
	int _ViewX;
	int _ViewY;
	int _nummonsters;
	int _nummissiles;
	int i;
	DWORD dwLen;
	int _numitems;
	char szName[MAX_PATH];

	assert(gbMaxPlayers == 1);
	FreeGameMem();
	pfile_remove_temp_files();
	pfile_get_game_name(szName);
	LoadBuff = pfile_read(szName, &dwLen);
	tbuff = LoadBuff;

#ifdef HELLFIRE
	if (ILoad() != 'HELF')
#elif defined(SPAWN)
	if (ILoad() != 'SHAR')
#else
	if (ILoad() != 'RETL')
#endif
		app_fatal("Invalid save file");

	setlevel = OLoad();
	setlvlnum = WLoad();
	currlevel = WLoad();
	leveltype = WLoad();
	_ViewX = WLoad();
	_ViewY = WLoad();
	invflag = OLoad();
	chrflag = OLoad();
	_nummonsters = WLoad();
	_numitems = WLoad();
	_nummissiles = WLoad();
	_nobjects = WLoad();

	for (i = 0; i < NUMLEVELS; i++) {
		glSeedTbl[i] = ILoad();
		gnLevelTypeTbl[i] = WLoad();
	}

	LoadPlayer(myplr);

#ifdef HELLFIRE
	gnDifficulty = plr[myplr].pDifficulty;
	if (gnDifficulty < DIFF_NORMAL || gnDifficulty > DIFF_HELL)
		gnDifficulty = DIFF_NORMAL;
#endif
	for (j = 0; j < MAXQUESTS; j++)
		LoadQuest(j);
	for (j = 0; j < MAXPORTAL; j++)
		LoadPortal(j);

	LoadGameLevel(firstflag, ENTRY_LOAD);
	SyncInitPlr(myplr);
	SyncPlrAnim(myplr);

	ViewX = _ViewX;
	ViewY = _ViewY;
	nummonsters = _nummonsters;
	numitems = _numitems;
	nummissiles = _nummissiles;
	numobjects = _nobjects;

	for (i = 0; i < MAXMONSTERS; i++)
		monstkills[i] = ILoad();

	if (leveltype != DTYPE_TOWN) {
		for (i = 0; i < MAXMONSTERS; i++)
			monstactive[i] = WLoad();
		for (k = 0; k < nummonsters; k++)
			LoadMonster(monstactive[k]);
		for (i = 0; i < MAXMISSILES; i++)
			missileactive[i] = BLoad();
		for (k = 0; k < MAXMISSILES; k++)
			missileavail[k] = BLoad();
		for (j = 0; j < nummissiles; j++)
			LoadMissile(missileactive[j]);
		for (i = 0; i < MAXOBJECTS; i++)
			objectactive[i] = BLoad();
		for (k = 0; k < MAXOBJECTS; k++)
			objectavail[k] = BLoad();
		for (k = 0; k < numobjects; k++)
			LoadObject(objectactive[k]);
		for (j = 0; j < numobjects; j++)
			SyncObjectAnim(objectactive[j]);

		numlights = WLoad();

		for (j = 0; j < MAXLIGHTS; j++)
			lightactive[j] = BLoad();
		for (i = 0; i < numlights; i++)
			LoadLighting(lightactive[i]);

		visionid = WLoad();
		numvision = WLoad();

		for (i = 0; i < numvision; i++)
			LoadVision(i);
	}

	for (k = 0; k < MAXITEMS; k++)
		itemactive[k] = BLoad();
	for (i = 0; i < MAXITEMS; i++)
		itemavail[i] = BLoad();
	for (k = 0; k < numitems; k++)
		LoadItem(itemactive[k]);
	for (k = 0; k < 128; k++)
		UniqueItemFlag[k] = OLoad();

	for (j = 0; j < MAXDUNY; j++) {
		for (i = 0; i < MAXDUNX; i++)
			dLight[i][j] = BLoad();
	}
	for (k = 0; k < MAXDUNY; k++) {
		for (i = 0; i < MAXDUNX; i++)
			dFlags[i][k] = BLoad();
	}
	for (j = 0; j < MAXDUNY; j++) {
		for (k = 0; k < MAXDUNX; k++)
			dPlayer[k][j] = BLoad();
	}
	for (j = 0; j < MAXDUNY; j++) {
		for (i = 0; i < MAXDUNX; i++)
			dItem[i][j] = BLoad();
	}

	if (leveltype != DTYPE_TOWN) {
		for (i = 0; i < MAXDUNY; i++) {
			for (j = 0; j < MAXDUNX; j++)
				dMonster[j][i] = WLoad();
		}
		for (k = 0; k < MAXDUNY; k++) {
			for (i = 0; i < MAXDUNX; i++)
				dDead[i][k] = BLoad();
		}
		for (j = 0; j < MAXDUNY; j++) {
			for (i = 0; i < MAXDUNX; i++)
				dObject[i][j] = BLoad();
		}
		for (j = 0; j < MAXDUNY; j++) {
			for (i = 0; i < MAXDUNX; i++)
				dLight[i][j] = BLoad(); // BUGFIX: dLight got loaded already
		}
		for (j = 0; j < MAXDUNY; j++) {
			for (i = 0; i < MAXDUNX; i++)
				dSaveLight[i][j] = BLoad();
		}
		for (k = 0; k < DMAXY; k++) {
			for (i = 0; i < DMAXX; i++)
				automapview[i][k] = OLoad();
		}
		for (j = 0; j < MAXDUNY; j++) {
			for (k = 0; k < MAXDUNX; k++)
				dMissile[k][j] = BLoad();
		}
	}

	numpremium = WLoad();
	premiumlevel = WLoad();

	for (k = 0; k < SMITH_PREMIUM_ITEMS; k++)
		LoadPremium(k);

	automapflag = OLoad();
	AutoMapScale = WLoad();
	mem_free_dbg(LoadBuff);
	AutomapZoomReset();
	ResyncQuests();

	if (leveltype != DTYPE_TOWN)
		ProcessLightList();

	RedoPlayerVision();
	ProcessVisionList();
	missiles_process_charge();
	ResetPal();
	SetCursor_(CURSOR_HAND);
	gbProcessPlayers = TRUE;
}

static void BSave(char v)
{
	*tbuff++ = v;
}

static void WSave(int v)
{
	*tbuff++ = v >> 24;
	*tbuff++ = v >> 16;
	*tbuff++ = v >> 8;
	*tbuff++ = v;
}

static void ISave(int v)
{
	*tbuff++ = v >> 24;
	*tbuff++ = v >> 16;
	*tbuff++ = v >> 8;
	*tbuff++ = v;
}

static void OSave(BOOL v)
{
	if (v != FALSE)
		*tbuff++ = TRUE;
	else
		*tbuff++ = FALSE;
}

static void SavePlayer(int i)
{
	memcpy(tbuff, &plr[i], sizeof(*plr) - (10 * sizeof(void *)));
	tbuff += sizeof(*plr) - (10 * sizeof(void *)); // omit last 10 pointers
}

static void SaveMonster(int i)
{
	memcpy(tbuff, &monster[i], sizeof(*monster) - (3 * sizeof(void *)));
	tbuff += sizeof(*monster) - (3 * sizeof(void *)); // omit last 3 pointers
}

static void SaveMissile(int i)
{
	memcpy(tbuff, &missile[i], sizeof(*missile));
	tbuff += sizeof(*missile);
}

static void SaveObject(int i)
{
	memcpy(tbuff, &object[i], sizeof(*object));
	tbuff += sizeof(*object);
}

static void SaveItem(int i)
{
	memcpy(tbuff, &item[i], sizeof(*item));
	tbuff += sizeof(*item);
}

static void SavePremium(int i)
{
	memcpy(tbuff, &premiumitem[i], sizeof(*premiumitem));
	tbuff += sizeof(*premiumitem);
}

static void SaveQuest(int i)
{
	memcpy(tbuff, &quests[i], sizeof(*quests));
	tbuff += sizeof(*quests);
	WSave(ReturnLvlX);
	WSave(ReturnLvlY);
	WSave(ReturnLvl);
	WSave(ReturnLvlT);
	WSave(DoomQuestState);
}

static void SaveLighting(int i)
{
	memcpy(tbuff, &LightList[i], sizeof(*LightList));
	tbuff += sizeof(*LightList);
}

static void SaveVision(int i)
{
	memcpy(tbuff, &VisionList[i], sizeof(*VisionList));
	tbuff += sizeof(*VisionList);
}

static void SavePortal(int i)
{
	memcpy(tbuff, &portal[i], sizeof(*portal));
	tbuff += sizeof(*portal);
}

#if !defined(SPAWN) && VERSION == 100
PAD_NAMES(loadsave_SaveGame, 0, 0, 1, 6)
#endif
void SaveGame()
{
	BYTE *SaveBuff;
	int j;
	char szName[MAX_PATH];
	int i;

	assert(gbMaxPlayers == 1);
	SaveBuff = DiabloAllocPtr(codec_get_encoded_len(FILEBUFF));
	tbuff = SaveBuff;

#ifdef HELLFIRE
	ISave('HELF');
#elif defined(SPAWN)
	ISave('SHAR');
#else
	ISave('RETL');
#endif
	OSave(setlevel);
	WSave(setlvlnum);
	WSave(currlevel);
	WSave(leveltype);
	WSave(ViewX);
	WSave(ViewY);
	OSave(invflag);
	OSave(chrflag);
	WSave(nummonsters);
	WSave(numitems);
	WSave(nummissiles);
	WSave(numobjects);

	for (j = 0; j < NUMLEVELS; j++) {
		ISave(glSeedTbl[j]);
		WSave(gnLevelTypeTbl[j]);
	}

#ifdef HELLFIRE
	plr[myplr].pDifficulty = gnDifficulty;
#endif
	SavePlayer(myplr);

	for (i = 0; i < MAXQUESTS; i++)
		SaveQuest(i);
	for (j = 0; j < MAXPORTAL; j++)
		SavePortal(j);
	for (i = 0; i < MAXMONSTERS; i++)
		ISave(monstkills[i]);

	if (leveltype != DTYPE_TOWN) {
		for (j = 0; j < MAXMONSTERS; j++)
			WSave(monstactive[j]);
		for (i = 0; i < nummonsters; i++)
			SaveMonster(monstactive[i]);
		for (j = 0; j < MAXMISSILES; j++)
			BSave(missileactive[j]);
		for (i = 0; i < MAXMISSILES; i++)
			BSave(missileavail[i]);
		for (i = 0; i < nummissiles; i++)
			SaveMissile(missileactive[i]);
		for (i = 0; i < MAXOBJECTS; i++)
			BSave(objectactive[i]);
		for (i = 0; i < MAXOBJECTS; i++)
			BSave(objectavail[i]);
		for (i = 0; i < numobjects; i++)
			SaveObject(objectactive[i]);

		WSave(numlights);

		for (i = 0; i < MAXLIGHTS; i++)
			BSave(lightactive[i]);
		for (i = 0; i < numlights; i++)
			SaveLighting(lightactive[i]);

		WSave(visionid);
		WSave(numvision);

		for (i = 0; i < numvision; i++)
			SaveVision(i);
	}

	for (i = 0; i < MAXITEMS; i++)
		BSave(itemactive[i]);
	for (i = 0; i < MAXITEMS; i++)
		BSave(itemavail[i]);
	for (i = 0; i < numitems; i++)
		SaveItem(itemactive[i]);
	for (j = 0; j < 128; j++)
		OSave(UniqueItemFlag[j]);

	for (j = 0; j < MAXDUNY; j++) {
		for (i = 0; i < MAXDUNX; i++)
			BSave(dLight[i][j]);
	}
	for (j = 0; j < MAXDUNY; j++) {
		for (i = 0; i < MAXDUNX; i++)
			BSave(dFlags[i][j] & ~(BFLAG_MISSILE | BFLAG_VISIBLE | BFLAG_DEAD_PLAYER));
	}
	for (j = 0; j < MAXDUNY; j++) {
		for (i = 0; i < MAXDUNX; i++)
			BSave(dPlayer[i][j]);
	}
	for (j = 0; j < MAXDUNY; j++) {
		for (i = 0; i < MAXDUNX; i++)
			BSave(dItem[i][j]);
	}

	DWORD dwLen; // VC4.2 needs it declared here for register allocation
	if (leveltype != DTYPE_TOWN) {
		for (i = 0; i < MAXDUNY; i++) {
			for (j = 0; j < MAXDUNX; j++)
				WSave(dMonster[j][i]);
		}
		for (j = 0; j < MAXDUNY; j++) {
			for (i = 0; i < MAXDUNX; i++)
				BSave(dDead[i][j]);
		}
		for (j = 0; j < MAXDUNY; j++) {
			for (i = 0; i < MAXDUNX; i++)
				BSave(dObject[i][j]);
		}
		for (j = 0; j < MAXDUNY; j++) {
			for (i = 0; i < MAXDUNX; i++)
				BSave(dLight[i][j]); // BUGFIX: dLight got saved already
		}
		for (j = 0; j < MAXDUNY; j++) {
			for (i = 0; i < MAXDUNX; i++)
				BSave(dSaveLight[i][j]);
		}
		for (j = 0; j < DMAXY; j++) {
			for (i = 0; i < DMAXX; i++)
				OSave(automapview[i][j]);
		}
		for (i = 0; i < MAXDUNY; i++) {
			for (j = 0; j < MAXDUNX; j++)
				BSave(dMissile[j][i]);
		}
	}

	WSave(numpremium);
	WSave(premiumlevel);

	for (i = 0; i < SMITH_PREMIUM_ITEMS; i++)
		SavePremium(i);

	OSave(automapflag);
	WSave(AutoMapScale);
	pfile_get_game_name(szName);
#if !defined(HELLFIRE) && VERSION < 105
	dwLen = tbuff - SaveBuff;
	pfile_write_save_file(szName, SaveBuff, dwLen, codec_get_encoded_len(dwLen));
#else
	dwLen = codec_get_encoded_len(tbuff - SaveBuff);
	pfile_write_save_file(szName, SaveBuff, tbuff - SaveBuff, dwLen);
#endif
	mem_free_dbg(SaveBuff);
	gbValidSaveFile = TRUE;
	pfile_rename_temp_to_perm();
	pfile_write_hero();
}

#if !defined(SPAWN) && VERSION == 100
PAD_NAMES(loadsave_SaveLevel, 0, 0, 4, 8)
#endif
void SaveLevel()
{
	BYTE *SaveBuff;
	char szName[MAX_PATH];
	DWORD dwLen;
	int j, i;

	assert(gbMaxPlayers == 1);
	if (currlevel == 0)
		glSeedTbl[0] = GetRndSeed();

	SaveBuff = DiabloAllocPtr(codec_get_encoded_len(FILEBUFF));
	tbuff = SaveBuff;

	if (leveltype != DTYPE_TOWN) {
		for (i = 0; i < MAXDUNY; i++) {
			for (j = 0; j < MAXDUNX; j++)
				BSave(dDead[j][i]);
		}
	}

	WSave(nummonsters);
	WSave(numitems);
	WSave(numobjects);

	if (leveltype != DTYPE_TOWN) {
		for (i = 0; i < MAXMONSTERS; i++)
			WSave(monstactive[i]);
		for (i = 0; i < nummonsters; i++)
			SaveMonster(monstactive[i]);
		for (i = 0; i < MAXOBJECTS; i++)
			BSave(objectactive[i]);
		for (i = 0; i < MAXOBJECTS; i++)
			BSave(objectavail[i]);
		for (i = 0; i < numobjects; i++)
			SaveObject(objectactive[i]);
	}

	for (i = 0; i < MAXITEMS; i++)
		BSave(itemactive[i]);
	for (i = 0; i < MAXITEMS; i++)
		BSave(itemavail[i]);
	for (j = 0; j < numitems; j++)
		SaveItem(itemactive[j]);

	for (j = 0; j < MAXDUNY; j++) {
		for (i = 0; i < MAXDUNX; i++)
			BSave(dFlags[i][j] & ~(BFLAG_MISSILE | BFLAG_VISIBLE | BFLAG_DEAD_PLAYER));
	}
	for (j = 0; j < MAXDUNY; j++) {
		for (i = 0; i < MAXDUNX; i++)
			BSave(dItem[i][j]);
	}

	if (leveltype != DTYPE_TOWN) {
		for (i = 0; i < MAXDUNY; i++) {
			for (j = 0; j < MAXDUNX; j++)
				WSave(dMonster[j][i]);
		}
		for (i = 0; i < MAXDUNY; i++) {
			for (j = 0; j < MAXDUNX; j++)
				BSave(dObject[j][i]);
		}
		for (i = 0; i < MAXDUNY; i++) {
			for (j = 0; j < MAXDUNX; j++)
				BSave(dLight[j][i]);
		}
		for (i = 0; i < MAXDUNY; i++) {
			for (j = 0; j < MAXDUNX; j++)
				BSave(dSaveLight[j][i]);
		}
		for (i = 0; i < DMAXY; i++) {
			for (j = 0; j < DMAXX; j++)
				OSave(automapview[j][i]);
		}
		for (i = 0; i < MAXDUNY; i++) {
			for (j = 0; j < MAXDUNX; j++)
				BSave(dMissile[j][i]);
		}
	}

	assert(FILEBUFF >= tbuff - SaveBuff);
	GetTempLevelNames(szName);
#if !defined(HELLFIRE) && VERSION < 105
	dwLen = tbuff - SaveBuff;
	pfile_write_save_file(szName, SaveBuff, dwLen, codec_get_encoded_len(dwLen));
#else
	dwLen = codec_get_encoded_len(tbuff - SaveBuff);
	pfile_write_save_file(szName, SaveBuff, tbuff - SaveBuff, dwLen);
#endif
	mem_free_dbg(SaveBuff);

	if (!setlevel)
		plr[myplr]._pLvlVisited[currlevel] = TRUE;
	else
		plr[myplr]._pSLvlVisited[setlvlnum] = TRUE;
}

#if !defined(SPAWN) && VERSION == 100
PAD_NAMES(loadsave_LoadLevel, 0, 0, 0, 1)
#endif
void LoadLevel()
{
	BYTE *LoadBuff;
	int ii;
	char szName[MAX_PATH];
	int i, j;
	DWORD dwLen;

	GetPermLevelNames(szName);
	LoadBuff = pfile_read(szName, &dwLen);
	tbuff = LoadBuff;

	if (leveltype != DTYPE_TOWN) {
		for (ii = 0; ii < MAXDUNY; ii++) {
			for (i = 0; i < MAXDUNX; i++)
				dDead[i][ii] = BLoad();
		}
		SyncUniqDead();
	}

	nummonsters = WLoad();
	i = WLoad(); // the original reads one count into a local
	numitems = i;
	numobjects = WLoad();

	if (leveltype != DTYPE_TOWN) {
		for (i = 0; i < MAXMONSTERS; i++)
			monstactive[i] = WLoad();
		for (ii = 0; ii < nummonsters; ii++)
			LoadMonster(monstactive[ii]);
		for (i = 0; i < MAXOBJECTS; i++)
			objectactive[i] = BLoad();
		for (i = 0; i < MAXOBJECTS; i++)
			objectavail[i] = BLoad();
		for (i = 0; i < numobjects; i++)
			LoadObject(objectactive[i]);
		for (i = 0; i < numobjects; i++)
			SyncObjectAnim(objectactive[i]);
	}

	for (i = 0; i < MAXITEMS; i++)
		itemactive[i] = BLoad();
	for (i = 0; i < MAXITEMS; i++)
		itemavail[i] = BLoad();
	for (i = 0; i < numitems; i++)
		LoadItem(itemactive[i]);

	for (j = 0; j < MAXDUNY; j++) {
		for (i = 0; i < MAXDUNX; i++)
			dFlags[i][j] = BLoad();
	}
	for (j = 0; j < MAXDUNY; j++) {
		for (i = 0; i < MAXDUNX; i++)
			dItem[i][j] = BLoad();
	}

	if (leveltype != DTYPE_TOWN) {
		for (j = 0; j < MAXDUNY; j++) {
			for (i = 0; i < MAXDUNX; i++)
				dMonster[i][j] = WLoad();
		}
		for (j = 0; j < MAXDUNY; j++) {
			for (i = 0; i < MAXDUNX; i++)
				dObject[i][j] = BLoad();
		}
		for (j = 0; j < MAXDUNY; j++) {
			for (i = 0; i < MAXDUNX; i++)
				dLight[i][j] = BLoad();
		}
		for (j = 0; j < MAXDUNY; j++) {
			for (i = 0; i < MAXDUNX; i++)
				dSaveLight[i][j] = BLoad();
		}
		for (j = 0; j < DMAXY; j++) {
			for (i = 0; i < DMAXX; i++)
				automapview[i][j] = OLoad();
		}
		for (j = 0; j < MAXDUNY; j++) {
			for (i = 0; i < MAXDUNX; i++)
				dMissile[i][j] = 0; /// BUGFIX: supposed to load saved missiles with "BLoad()"?
		}
	}

	AutomapZoomReset();
	ResyncQuests();
	SyncPortals();
	dolighting = TRUE;

	for (i = 0; i < MAX_PLRS; i++) {
		if (plr[i].plractive && currlevel == plr[i].plrlevel)
			LightList[plr[i]._plid]._lunflag = TRUE;
	}

	mem_free_dbg(LoadBuff);
}
