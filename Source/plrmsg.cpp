/**
 * @file plrmsg.cpp
 *
 * Implementation of functionality for printing the ingame chat messages.
 */
#include "all.h"
#if !defined(SPAWN) && VERSION == 100
PAD_NAMES(plrmsg, 0, 0, 0, 2)
#elif VERSION == 104
PAD_NAMES(plrmsg, 0, 0, 0, 1)
#elif VERSION == 103
PAD_NAMES(plrmsg, 0, 0, 0, 1)
#elif VERSION == 102
PAD_NAMES(plrmsg, 0, 0, 0, 1)
#elif defined(SPAWN) && VERSION == 100
PAD_NAMES(plrmsg, 0, 0, 9, 5)
#endif

static BYTE plr_msg_slot ZERO;
_plrmsg plr_msglist[PMSG_COUNT] ZERO;
/** Maps from player_num to text colour, as used in chat messages. */
const char text_color_from_player_num[MAX_PLRS + 1] = { COL_WHITE, COL_WHITE, COL_WHITE, COL_WHITE, COL_GOLD };

#if !defined(SPAWN) && VERSION == 100
PAD_NAMES(plrmsg_plrmsg_delay, 0, 0, 7, d)
#endif
void plrmsg_delay(BOOL delay)
{
	_plrmsg *pMsg;
	int i;
	static DWORD plrmsg_ticks;

	if (delay) {
		plrmsg_ticks = -GetTickCount();
		return;
	}

	plrmsg_ticks += GetTickCount();
	pMsg = plr_msglist;
	for (i = PMSG_COUNT; i--; pMsg++)
		pMsg->time += plrmsg_ticks;
}

char *ErrorPlrMsg(const char *pszMsg)
{
	char *result;
	_plrmsg *pMsg = &plr_msglist[plr_msg_slot];
	plr_msg_slot++;
	plr_msg_slot &= PMSG_COUNT - 1;
	pMsg->player = MAX_PLRS;
	pMsg->time = GetTickCount();
	result = strncpy(pMsg->str, pszMsg, sizeof(pMsg->str));
	pMsg->str[sizeof(pMsg->str) - 1] = '\0';
	return result;
}

size_t __cdecl EventPlrMsg(const char *pszFmt, ...)
{
	_plrmsg *pMsg;
	va_list va;

	va_start(va, pszFmt);
	pMsg = &plr_msglist[plr_msg_slot];
	plr_msg_slot++;
	plr_msg_slot &= PMSG_COUNT - 1;
	pMsg->player = MAX_PLRS;
	pMsg->time = GetTickCount();
	vsprintf(pMsg->str, pszFmt, va);
	va_end(va);
	return strlen(pMsg->str);
}

void SendPlrMsg(int pnum, const char *pszStr)
{
	_plrmsg *pMsg = &plr_msglist[plr_msg_slot];
	plr_msg_slot++;
	plr_msg_slot &= PMSG_COUNT - 1;
	pMsg->player = pnum;
	pMsg->time = GetTickCount();
	strlen(plr[pnum]._pName); /* these are used in debug */
	strlen(pszStr);
	sprintf(pMsg->str, "%s (lvl %d): %s", plr[pnum]._pName, plr[pnum]._pLevel, pszStr);
}

void ClearPlrMsg()
{
	int i;
	_plrmsg *pMsg = plr_msglist;
	DWORD tick = GetTickCount();

	for (i = PMSG_COUNT; i--; pMsg++) {
		if ((int)(tick - pMsg->time) > 10000)
			pMsg->str[0] = '\0';
	}
}

void InitPlrMsg()
{
	ZeroMemory(plr_msglist, sizeof(plr_msglist));
	plr_msg_slot = 0;
}

static void PrintPlrMsg(DWORD x, DWORD y, DWORD width, const char *str, BYTE col)
{
	int line = 0;

	while (*str) {
		BYTE c;
		int screen = nBuffWTbl[y] + x;
		DWORD len = 0;
		const char *sstr = str;
		const char *endstr = sstr;

		while (1) {
			if (*sstr) {
				c = gbFontTransTbl[(BYTE)*sstr++];
				c = fontframe[c];
				len += fontkern[c] + 1;
				if (!c) // allow wordwrap on blank glyph
					endstr = sstr;
				else if (len >= width)
					break;
			} else {
				endstr = sstr;
				break;
			}
		}

		while (str < endstr) {
			c = gbFontTransTbl[(BYTE)*str++];
			c = fontframe[c];
			if (c)
				PrintChar(screen, c, col);
			screen += fontkern[c] + 1;
		}

		y += 10;
		line++;
		if (line == 3)
			break;
	}
}

void DrawPlrMsg()
{
	DWORD x = 10 + SCREEN_X;
	DWORD y = 70 + SCREEN_Y;
	DWORD width = SCREEN_WIDTH - 20;
	_plrmsg *pMsg;
	int i;

	if (chrflag || questlog) {
		if (invflag || sbookflag)
			return;
		x += SPANEL_WIDTH;
		width -= SPANEL_WIDTH;
	} else if (invflag || sbookflag)
		width -= SPANEL_WIDTH;

	pMsg = plr_msglist;
#if !defined(HELLFIRE) && VERSION < 105
	i = PMSG_COUNT;
	while (i--) {
#else
	for (i = 0; i < PMSG_COUNT; i++) {
#endif
		if (pMsg->str[0])
			PrintPlrMsg(x, y, width, pMsg->str, text_color_from_player_num[pMsg->player]);
		pMsg++;
		y += 35;
	}
}
