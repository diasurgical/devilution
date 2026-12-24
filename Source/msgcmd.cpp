/**
 * @file msgcmd.cpp
 *
 * Functions for sending commands to Battle.net.
 *
 * See http://classic.battle.net/info/commands.shtml for a list of commands.
 */
#include "all.h"
#include "../3rdParty/Storm/Source/storm.h"

#if !defined(HELLFIRE) && VERSION >= 105

#include <stddef.h> // for offsetof
#ifdef _MSC_VER
// for typeid: the CRT's type_info (VC5 cannot parse VC6's <typeinfo>)
class type_info {
public:
	virtual ~type_info();
private:
	void *_m_data;
	char _m_d_name[1];
};
#else
#include <typeinfo> // for typeid
#endif

#include "list.h"

#define COMMAND_LEN 128

// static float msgcmd_init_cpp_value = 0x7F800000;

struct EXTERNMESSAGE;
#if VERSION < 108
struct EXTERNMESSAGE {
	~EXTERNMESSAGE()
	{
		// BUGFIX: this is already called by m_Link's destructor
		m_Link.Unlink();
	}
#else
template <class T>
struct TDeletable {
	void *Delete(DWORD flags)
	{
		T *self = (T *)this;
		// BUGFIX: this is already called by m_Link's destructor
		self->m_Link.Unlink();
		self->~T();
		if ((flags & 0x1) && self) {
			SMemFree(self, "delete", SLOG_FUNCTION, 0);
		}
		return self;
	}
};

struct EXTERNMESSAGE : TDeletable<EXTERNMESSAGE> {
#endif
	LIST_LINK(EXTERNMESSAGE)
	m_Link;
	char command[COMMAND_LEN];
	void *operator new(size_t n, DWORD extralen, int flags)
	{
		return SMemAlloc(n + extralen, (char *)OBJECT_NAME(EXTERNMESSAGE), SLOG_OBJECT, flags | (1 << 3));
	}
	void operator delete(void *address)
	{
#if VERSION == 105
		if (address != NULL)
			SMemFree(address, "..\\h\\storm.h", 2784, 0);
#elif VERSION < 108
		if (address != NULL)
			SMemFree(address, "p:\\dev\\h\\sapi.h", 673, 0);
#endif
	}
};

static TList<EXTERNMESSAGE> sgChat_Cmd;

static void msgcmd_add_server_cmd(const char *command)
{
	size_t len = strlen(command);
	if (len && ++len <= COMMAND_LEN) {
		struct EXTERNMESSAGE *msg = sgChat_Cmd.Create();
		memcpy(msg->command, command, len);
	}
}

void msgcmd_cmd_cleanup()
{
	sgChat_Cmd.DeleteAll();
}

void msgcmd_send_chat()
{
	DWORD tick;
	struct EXTERNMESSAGE *msg = sgChat_Cmd.Head();

	if (msg) {
		static DWORD sgdwMsgCmdTimer = 0;
		tick = GetTickCount();
		if (tick - sgdwMsgCmdTimer >= 2000) {
			sgdwMsgCmdTimer = tick;
			SNetSendServerChatCommand(msg->command);
			sgChat_Cmd.Remove(msg);
		}
	}
}

BOOL msgcmd_add_server_cmd_W(const char *chat_message)
{
	if (chat_message[0] != '/')
		return FALSE;
	msgcmd_add_server_cmd(chat_message);
	return TRUE;
}
#endif
