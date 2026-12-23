/**
 * @file track.cpp
 *
 * Implementation of functionality tracking what the mouse cursor is pointing at.
 */
#include "all.h"
#include "../3rdParty/Storm/Source/storm.h"
#if VERSION == 102
PAD_NAMES(track, 0, 0, 0, 2)
#elif defined(SPAWN) && VERSION == 100
PAD_NAMES(track, 0, 0, 0, 2)
#endif

static BYTE sgbTrackMode;
static DWORD sgdwLastWalk ZERO;
static BOOL sgbIsWalking ZERO;

#if !defined(SPAWN) && VERSION == 100
PAD_NAMES(track_track_process, 0, 0, 0, 4)
#endif
void track_process()
{
	int unused; // the original has one more local here

	if (!sgbIsWalking)
		return;

	if (cursmx < 0 || cursmx >= MAXDUNX - 1 || cursmy < 0 || cursmy >= MAXDUNY - 1)
		return;

	if (plr[myplr]._pVar8 <= 6 && plr[myplr]._pmode != PM_STAND)
		return;

	if (cursmx != plr[myplr]._ptargx || cursmy != plr[myplr]._ptargy) {
		DWORD tick = GetTickCount();
		if ((int)(tick - sgdwLastWalk) >= 300) {
			sgdwLastWalk = tick;
			NetSendCmdLoc(TRUE, CMD_WALKXY, cursmx, cursmy);
			if (!sgbTrackMode)
				sgbTrackMode = TRUE;
		}
	}
}

void track_repeat_walk(BOOL rep)
{
	if (sgbIsWalking == rep)
		return;

	sgbIsWalking = rep;
	if (rep) {
		sgbTrackMode = FALSE;
		sgdwLastWalk = GetTickCount() - 50;
		NetSendCmdLoc(TRUE, CMD_WALKXY, cursmx, cursmy);
	} else if (sgbTrackMode) {
		sgbTrackMode = FALSE;
	}
}

BOOL track_isscrolling()
{
	return sgbTrackMode;
}
