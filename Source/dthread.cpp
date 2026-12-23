/**
 * @file dthread.cpp
 *
 * Implementation of functions for updating game state from network commands.
 */
#include "all.h"
#include "../3rdParty/Storm/Source/storm.h"

static CCritSect sgMemCrit;
static unsigned int glpDThreadId ZERO;
static TMegaPkt *sgpDataQueue ZERO; /* may not be right struct */
static BOOLEAN dthread_running = 0;
static HANDLE sghThread = INVALID_HANDLE_VALUE;
static HANDLE sghWorkToDoEvent = 0;

/* rdata */

#if !defined(SPAWN) && VERSION == 100
PAD_NAMES(dthread_dthread_handler, 0, 0, 1, 4)
#elif VERSION == 104
// not above the globals: a #if right after the #includes changes the precompiled header 1.00's next files reuse
PAD_NAMES(dthread, 0, 0, 0, 1)
#endif
static unsigned int __stdcall dthread_handler(void *data)
{
	const char *error_buf;
	TMegaPkt *pkt;
	DWORD dwMilliseconds;

	while (dthread_running) {
		if (!sgpDataQueue && WaitForSingleObject(sghWorkToDoEvent, INFINITE) == WAIT_FAILED) {
			error_buf = TraceLastError();
			app_fatal("dthread4:\n%s", error_buf);
		}

		sgMemCrit.Enter();
		pkt = sgpDataQueue;
		if (sgpDataQueue)
			sgpDataQueue = sgpDataQueue->pNext;
		else
			ResetEvent(sghWorkToDoEvent);
		sgMemCrit.Leave();

		if (pkt) {
			if (pkt->dwSpaceLeft != MAX_PLRS)
				multi_send_zero_packet(pkt->dwSpaceLeft, pkt->data[0], &pkt->data[8], *(DWORD *)&pkt->data[4]);

			assert(gdwDeltaBytesSec);
			dwMilliseconds = 1000 * *(DWORD *)&pkt->data[4] / gdwDeltaBytesSec;
			if (dwMilliseconds >= 1)
				dwMilliseconds = 1;

			mem_free_dbg(pkt);

#if VERSION >= 103
			if (dwMilliseconds)
#endif
				Sleep(dwMilliseconds);
		}
	}

	return 0;
}

void dthread_remove_player(int pnum)
{
	TMegaPkt *pkt;

	sgMemCrit.Enter();
	for (pkt = sgpDataQueue; pkt; pkt = pkt->pNext) {
		if (pkt->dwSpaceLeft == pnum)
			pkt->dwSpaceLeft = MAX_PLRS;
	}
	sgMemCrit.Leave();
}

void dthread_send_delta(int pnum, char cmd, void *pbSrc, int dwLen)
{
	TMegaPkt *pkt;
	TMegaPkt *p;

#if defined(HELLFIRE) || VERSION >= 103
	if (gbMaxPlayers == 1) {
		return;
	}
#endif

	pkt = (TMegaPkt *)DiabloAllocPtr(dwLen + 20);
	pkt->pNext = NULL;
	pkt->dwSpaceLeft = pnum;
	pkt->data[0] = cmd;
	*(DWORD *)&pkt->data[4] = dwLen;
	memcpy(&pkt->data[8], pbSrc, dwLen);
	sgMemCrit.Enter();
	p = (TMegaPkt *)&sgpDataQueue;
	while (p->pNext) {
		p = p->pNext;
	}
	p->pNext = pkt;

	SetEvent(sghWorkToDoEvent);
	sgMemCrit.Leave();
}

void dthread_start()
{
	const char *error_buf;

	assert(sghThread == INVALID_HANDLE_VALUE);
	if (gbMaxPlayers == 1) {
		return;
	}

	assert(!sgpDataQueue);
	assert(!sghWorkToDoEvent);
	sghWorkToDoEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
	if (sghWorkToDoEvent == NULL) {
		error_buf = TraceLastError();
		app_fatal("dthread:1\n%s", error_buf);
	}

	dthread_running = TRUE;

	assert(sghThread == INVALID_HANDLE_VALUE);
	sghThread = (HANDLE)_beginthreadex(NULL, 0, dthread_handler, NULL, 0, &glpDThreadId);
	if (sghThread == INVALID_HANDLE_VALUE) {
		error_buf = TraceLastError();
		app_fatal("dthread2:\n%s", error_buf);
	}
}

void dthread_cleanup()
{
	const char *error_buf;
	TMegaPkt *tmp;

	if (sghWorkToDoEvent == NULL) {
		return;
	}

	dthread_running = FALSE;
	SetEvent(sghWorkToDoEvent);
	if (sghThread != INVALID_HANDLE_VALUE && glpDThreadId != GetCurrentThreadId()) {
		if (WaitForSingleObject(sghThread, INFINITE) == WAIT_FAILED) {
			error_buf = TraceLastError();
			app_fatal("dthread3:\n(%s)", error_buf);
		}
		CloseHandle(sghThread);
		sghThread = INVALID_HANDLE_VALUE;
	}
	CloseHandle(sghWorkToDoEvent);
	sghWorkToDoEvent = NULL;

	while (sgpDataQueue) {
		tmp = sgpDataQueue->pNext;
		MemFreeDbg(sgpDataQueue);
		sgpDataQueue = tmp;
	}
}
