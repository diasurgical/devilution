/**
 * @file nthread.cpp
 *
 * Implementation of functions for managing game ticks.
 */
#include "all.h"
#include "../3rdParty/Storm/Source/storm.h"

#if !defined(HELLFIRE) && VERSION < 105
// 1.00 keeps it here (multi.cpp uses it)
int player_state[MAX_PLRS];
#endif
BYTE gbGameLoopsPerPacket;
DWORD gdwTurnsInTransit;
DWORD gdwNormalMsgSize;
DWORD gdwLargestMsgSize;
DWORD gdwDeltaBytesSec;
DWORD gdwMsgLenTbl[MAX_PLRS];
int glpMsgTbl[MAX_PLRS];
static unsigned int sgThreadID;
int sgdwRequestDeltaFlag;
static BOOLEAN sgbRunThread;
static BOOLEAN sgbThreadIsRunning;
static CCritSect sgCrit;
static BOOLEAN sgbGotPacketOK;
static char sgbPacketCountdown;
static char sgbSyncCountdown;
static HANDLE sghThread = INVALID_HANDLE_VALUE;
static int sglGameClock = 0;

/* data */

void nthread_terminate_game(const char *pszFcn)
{
	DWORD sErr;

	assert(pszFcn);
	sErr = DERROR();
	if (sErr == STORM_ERROR_INVALID_PLAYER) {
		return;
	} else if (sErr == STORM_ERROR_GAME_TERMINATED) {
		gbGameDestroyed = TRUE;
	} else if (sErr == STORM_ERROR_NOT_IN_GAME) {
		gbGameDestroyed = TRUE;
	} else {
		app_fatal("%s:\n%s", pszFcn, TraceLastError());
	}
}

DWORD nthread_send_and_recv_turn(DWORD cur_turn, int turn_delta)
{
	DWORD new_cur_turn;
	int turn, turn_tmp;
	int curTurnsInTransit;

	new_cur_turn = cur_turn;
	if (!SNetGetTurnsInTransit(&curTurnsInTransit)) {
		nthread_terminate_game("SNetGetTurnsInTransit");
		return 0;
	}
	assert(gdwTurnsInTransit);
	while (curTurnsInTransit++ < gdwTurnsInTransit) {

		turn_tmp = sgdwRequestDeltaFlag | new_cur_turn & 0x7FFFFFFF;
		turn = turn_tmp;
		sgdwRequestDeltaFlag = 0;

		if (!SNetSendTurn((char *)&turn, sizeof(turn))) {
			nthread_terminate_game("SNetSendTurn");
			return 0;
		}

		new_cur_turn += turn_delta;
		if (new_cur_turn >= 0x7FFFFFFF)
			new_cur_turn &= 0xFFFF;
	}
	return new_cur_turn;
}

BOOL nthread_recv_turns(BOOL *pfSendAsync)
{
	assert(pfSendAsync);
	*pfSendAsync = FALSE;
	assert(sgbPacketCountdown);
	sgbPacketCountdown--;
	if (sgbPacketCountdown) {
		sglGameClock += 50;
		return TRUE;
	}
	assert(sgbSyncCountdown);
	sgbSyncCountdown--;
	sgbPacketCountdown = gbGameLoopsPerPacket;
	if (sgbSyncCountdown != 0) {

		*pfSendAsync = TRUE;
		sglGameClock += 50;
		return TRUE;
	}
	if (!SNetReceiveTurns(0, MAX_PLRS, (char **)glpMsgTbl, gdwMsgLenTbl, (LPDWORD)player_state)) {
		if (DERROR() != STORM_ERROR_NO_MESSAGES_WAITING)
			nthread_terminate_game("SNetReceiveTurns");
		sgbSyncCountdown = 1;
		sgbPacketCountdown = 1;
		sgbGotPacketOK = FALSE;
		return FALSE;
	} else {
		if (!sgbGotPacketOK) {
			sgbGotPacketOK = TRUE;
			sglGameClock = GetTickCount();
		}
		sgbSyncCountdown = 4;
		multi_msg_countdown();
		*pfSendAsync = TRUE;
		sglGameClock += 50;
		return TRUE;
	}
}

static unsigned int __stdcall nthread_handler(void *data)
{
	int delta;
	BOOL received;

	while (sgbRunThread) {
		sgCrit.Enter();
		if (!sgbRunThread) {
			sgCrit.Leave();
			return 0;
		}
		nthread_send_and_recv_turn(0, 0);
		if (nthread_recv_turns(&received))
			delta = sglGameClock - GetTickCount();
		else
			delta = 50;
		sgCrit.Leave();
		if (delta > 0)
			Sleep(delta);
	}
	return 0;
}

void nthread_set_turn_upper_bit()
{
	sgdwRequestDeltaFlag = 0x80000000;
}

void nthread_start(BOOL set_turn_upper_bit)
{
	const char *err, *err2;
	_SNETCAPS caps;

	sglGameClock = GetTickCount();
	sgbPacketCountdown = 1;
	sgbSyncCountdown = 1;
	sgbGotPacketOK = TRUE;
	if (set_turn_upper_bit)
		nthread_set_turn_upper_bit();
	else
		sgdwRequestDeltaFlag = 0;
	caps.size = 36;
	if (!SNetGetProviderCaps(&caps)) {
		err = TraceLastError();
		app_fatal("SNetGetProviderCaps:\n%s", err);
	}
	if (caps.defaultturnsintransit)
		gdwTurnsInTransit = caps.defaultturnsintransit;
	else
		gdwTurnsInTransit = 1;
	if (caps.defaultturnssec <= 20 && caps.defaultturnssec)
		gbGameLoopsPerPacket = 20 / caps.defaultturnssec;
	else
		gbGameLoopsPerPacket = 1;
	gdwLargestMsgSize = min(caps.maxmessagesize, 512);
	assert(gdwLargestMsgSize >= MIN_MSG_SIZE);
	gdwDeltaBytesSec = caps.bytessec >> 2;
	gdwNormalMsgSize = caps.bytessec * gbGameLoopsPerPacket / 20;
	gdwNormalMsgSize *= 3;
	gdwNormalMsgSize >>= 2;
	assert(caps.maxplayers);
	if (caps.maxplayers > MAX_PLRS)
		caps.maxplayers = MAX_PLRS;
	gdwNormalMsgSize /= caps.maxplayers;
	while (gdwNormalMsgSize < 0x80) {
		gdwNormalMsgSize *= 2;
		gbGameLoopsPerPacket *= 2;
	}
	if (gdwNormalMsgSize > gdwLargestMsgSize)
		gdwNormalMsgSize = gdwLargestMsgSize;
	if (gbMaxPlayers > 1) {
		sgbThreadIsRunning = FALSE;
		sgCrit.Enter();
		sgbRunThread = TRUE;
		assert(sghThread == INVALID_HANDLE_VALUE);
		sghThread = (HANDLE)_beginthreadex(NULL, 0, nthread_handler, NULL, 0, &sgThreadID);
		if (sghThread == INVALID_HANDLE_VALUE) {
			err2 = TraceLastError();
			app_fatal("nthread2:\n%s", err2);
		}
		SetThreadPriority(sghThread, THREAD_PRIORITY_HIGHEST);
	}
}

void nthread_cleanup()
{
	sgbRunThread = FALSE;
	gdwTurnsInTransit = 0;
	gdwNormalMsgSize = 0;
	gdwLargestMsgSize = 0;
	if (sghThread != INVALID_HANDLE_VALUE && sgThreadID != GetCurrentThreadId()) {
		if (!sgbThreadIsRunning)
			sgCrit.Leave();
		if (WaitForSingleObject(sghThread, INFINITE) == -1) {
			app_fatal("nthread3:\n(%s)", TraceLastError());
		}
		CloseHandle(sghThread);
		sghThread = INVALID_HANDLE_VALUE;
	}
}

void nthread_ignore_mutex(BOOL bStart)
{
	assert(sgbThreadIsRunning != bStart);
	if (sghThread != INVALID_HANDLE_VALUE) {
		if (bStart)
			sgCrit.Leave();
		else
			sgCrit.Enter();
		sgbThreadIsRunning = bStart;
	}
}

/**
 * @brief Checks if it's time for the logic to advance
 * @param unused
 * @return True if the engine should tick

 */
BOOL nthread_has_500ms_passed(BOOL unused)
{
	DWORD currentTickCount;
	int ticksElapsed;

	currentTickCount = GetTickCount();
	ticksElapsed = currentTickCount - sglGameClock;
	if (gbMaxPlayers == 1 && ticksElapsed > 500) {
		sglGameClock = currentTickCount;
		ticksElapsed = 0;
	}
	return ticksElapsed >= 0;
}
