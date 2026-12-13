/**
 * @file nthread.h
 *
 * Interface of functions for managing game ticks.
 */
#ifndef __NTHREAD_H__
#define __NTHREAD_H__

#if (!defined(SPAWN) && VERSION == 100) || VERSION == 104
// 1.00's and 1.04's name (its place in the .bss order)
#define player_state gnPlayer_state
#endif

#if VERSION < 102 || VERSION == 104
extern int player_state[MAX_PLRS];
#endif
extern BYTE gbGameLoopsPerPacket;
extern DWORD gdwMsgLenTbl[MAX_PLRS];
extern DWORD gdwDeltaBytesSec;
extern DWORD gdwTurnsInTransit;
extern int glpMsgTbl[MAX_PLRS];
extern int sgdwRequestDeltaFlag;
extern DWORD gdwLargestMsgSize;
extern DWORD gdwNormalMsgSize;

void nthread_terminate_game(const char *pszFcn);
DWORD nthread_send_and_recv_turn(DWORD cur_turn, int turn_delta);
BOOL nthread_recv_turns(BOOL *pfSendAsync);
void nthread_set_turn_upper_bit();
void nthread_start(BOOL set_turn_upper_bit);
void nthread_cleanup();
void nthread_ignore_mutex(BOOL bStart);
BOOL nthread_has_500ms_passed(BOOL unused);

#endif /* __NTHREAD_H__ */
