/**
 * @file defs.h
 *
 * Global definitions and Macros.
 */

// VERSION: the Diablo release, 100-109. HELLFIRE: the Hellfire release, 100 or 101; Hellfire forked from 1.04,
// so it builds with VERSION 104 and only HELLFIRE marks where it differs.
#if defined(HELLFIRE) && HELLFIRE < 100
#error HELLFIRE is the Hellfire release: 100 or 101
#endif
#ifndef VERSION
#ifdef HELLFIRE
#define VERSION 104
#else
#define VERSION 109
#endif
#endif

#ifdef HELLFIRE
#define DIABOOL					BOOLEAN
#define GAME_NAME				"HELLFIRE"
#define APP_NAME				"Hellfire"
#else
#define DIABOOL					BOOL
#define GAME_NAME				"DIABLO"
#define APP_NAME				"Diablo"
#endif

// 1.00-1.04 left most globals uninitialized, later versions zero them explicitly
#if !defined(HELLFIRE) && VERSION < 105
#define ZERO
#else
#define ZERO = { 0 }
#endif

#if HELLFIRE >= 101
#define HFAND &&
#else
#define HFAND &
#endif
#ifdef MAC
// the Mac keeps a CEL frame group as a pair: the file and the group's offset in it
#define CEL_GROUPS(n)			((n) * 2)
#else
#define CEL_GROUPS(n)			(n)
#endif
#ifdef MAC
// the Mac allocates the level arrays and keeps a pointer to their rows; dPiece and dMonster are short
#define LEVEL_ARRAY(type, name)	type(*name)[MAXDUNY]
#define LEVEL_INT				short
#else
#define LEVEL_ARRAY(type, name)	type name[MAXDUNX][MAXDUNY]
#define LEVEL_INT				int
#endif

#if VERSION < 105
#define DERROR					GetLastError
#else
#define DERROR					SErrGetLastError
#endif

#define DMAXX					40
#define DMAXY					40

#define LIGHTSIZE				6912 // 27 * 256

#define GMENU_SLIDER			0x40000000
#define GMENU_ENABLED			0x80000000

// must be unsigned to generate unsigned comparisons with pnum
#define MAX_PLRS				4

#define MAX_CHARACTERS			10
#ifdef HELLFIRE
#define MAX_LVLS				24
#define MAX_LVLMTYPES			24
#define MAX_SPELLS				52
#else
#define MAX_LVLS				16
#define MAX_LVLMTYPES			16
#define MAX_SPELLS				37
#endif
#define MAX_SPELL_LEVEL			15
#define SPELLBIT(s) ((__int64)1 << (s - 1))

#define MAX_CHUNKS				(MAX_LVLS + 5)
#define BUFFER_PROCESS			2 // gbBufferMsgs while the buffered messages are played back
#define MIN_MSG_SIZE			128
#define MIN_SLIDER_TICKS		2
#define MAX_SLIDER_TICKS		0xFFF
#define BLOCK_TBL_OFFSET		104
#define HASH_TBL_OFFSET			32872

// #define MAX_PATH				260
#define MAX_SEND_STR_LEN		80

#define MAXDEAD					31
#define MAXDUNX					112
#define MAXDUNY					112
#define MAXITEMS				127
#define MAXBELTITEMS			8
#define MAXLIGHTS				32
#define MAXMISSILES				125
#define MAXMONSTERS				200
#define MAXOBJECTS				127
#define MAXPORTAL				4
#ifdef HELLFIRE
#define MAXQUESTS				24
#if HELLFIRE >= 101
#define MAXMULTIQUESTS			10
#else
#define MAXMULTIQUESTS			9
#endif
#else
#define MAXQUESTS				16
#define MAXMULTIQUESTS			4
#endif
#define MAXTHEMES				50
#define MAXTILES				2048
#ifdef HELLFIRE
#define MAXTRIGGERS				7
#else
#define MAXTRIGGERS				5
#endif
#define MAXVISION				32
#define MDMAXX					40
#define MDMAXY					40
#define MAXCHARLEVEL			51
#ifdef HELLFIRE
#define ITEMTYPES				43
#else
#define ITEMTYPES				35
#endif

// number of inventory grid cells
#define NUM_INV_GRID_ELEM		40
#define INV_SLOT_SIZE_PX		28

// Item indestructible durability
#define DUR_INDESTRUCTIBLE		255

#define VOLUME_MIN				-1600
#define VOLUME_MAX				0

#define NUM_TOWNERS				16

// todo: enums
#ifdef HELLFIRE
#define NUMLEVELS				25
#if HELLFIRE >= 101
#define BOY_MAX_VALUE			200000
#else
#define BOY_MAX_VALUE			90000
#endif
#define WITCH_ITEMS				25
#if HELLFIRE >= 101
#define WITCH_MAX_VALUE			200000
#else
#define WITCH_MAX_VALUE			140000
#endif
#define SMITH_ITEMS				25
#define SMITH_PREMIUM_ITEMS		15
#if HELLFIRE >= 101
#define SMITH_MAX_VALUE			200000
#else
#define SMITH_MAX_VALUE			140000
#endif
#if HELLFIRE >= 101
#define SMITH_MAX_PREMIUM_VALUE 200000
#else
#define SMITH_MAX_PREMIUM_VALUE 140000
#endif
#define STORE_LINES				104
#else
#define NUMLEVELS				17
#define BOY_MAX_VALUE			90000
#define WITCH_ITEMS				20
#define WITCH_MAX_VALUE			140000
#define SMITH_ITEMS				20
#define SMITH_PREMIUM_ITEMS		6
#define SMITH_MAX_VALUE			140000
#define SMITH_MAX_PREMIUM_VALUE 140000
#define STORE_LINES				24
#endif

// from diablo 2 beta
#define MAXEXP					2000000000
#define MAXRESIST				75

#define GOLD_SMALL_LIMIT		1000
#define GOLD_MEDIUM_LIMIT		2500
#define GOLD_MAX_LIMIT			5000

#define PLR_NAME_LEN			32

#define MAXPATHNODES			300

#define MAX_PATH_LENGTH			25

// 256 kilobytes + 3 bytes (demo leftover) for file magic (262147)
// final game uses 4-byte magic instead of 3
#ifdef HELLFIRE
#define FILEBUFF				362147
#else
#define FILEBUFF				((256 * 1024) + 3)
#endif

#define PMSG_COUNT				8

// Directory each release was compiled in, for the file names in error reports
#if VERSION == 100
#define SRC_DIR					"C:\\DIABLO\\retail\\"
#elif VERSION == 103
#define SRC_DIR					"C:\\diablo\\retail\\"
#elif !defined(HELLFIRE) && VERSION < 105
#define SRC_DIR					"C:\\DIABLO\\"
#elif VERSION == 105
#define SRC_DIR					"D:\\Diablo\\Source\\"
#elif VERSION == 107
#define SRC_DIR					"U:\\projects\\diablo\\Source\\"
#else
#define SRC_DIR					"C:\\Src\\Diablo\\Source\\"
#endif

// Diablo Retail Version Game ID
#ifdef HELLFIRE
#define GAME_ID					((int)'HRTL')
#define GAME_VERSION			34
#define PROGRAM_NAME			"Hellfire Retail"
#elif defined(SPAWN)
#define GAME_ID					((int)'DSHR')
#if VERSION == 100
#define GAME_VERSION			30
#elif VERSION == 108
#define GAME_VERSION			40
#else
#define GAME_VERSION			42
#endif
#define PROGRAM_NAME			"Diablo Shareware"
#else
#define GAME_ID					((int)'DRTL')
#if VERSION == 100
#define GAME_VERSION			30
#elif VERSION < 107
#define GAME_VERSION			34
#elif VERSION == 107
#define GAME_VERSION			38
#elif VERSION == 108
#define GAME_VERSION			40
#else
#define GAME_VERSION			42
#endif
#define PROGRAM_NAME			"Diablo Retail"
#endif

// Diablo uses a 256 color palette
// Entry 0-127 (0x00-0x7F) are level specific
// Entry 128-255 (0x80-0xFF) are global

// standard palette for all levels
// 8 or 16 shades per color
// example (dark blue): PAL16_BLUE+14, PAL8_BLUE+7
// example (light red): PAL16_RED+2, PAL8_RED
// example (orange): PAL16_ORANGE+8, PAL8_ORANGE+4
#define PAL8_BLUE		128
#define PAL8_RED		136
#define PAL8_YELLOW		144
#define PAL8_ORANGE		152
#define PAL16_BEIGE		160
#define PAL16_BLUE		176
#define PAL16_YELLOW	192
#define PAL16_ORANGE	208
#define PAL16_RED		224
#define PAL16_GRAY		240

#define SCREEN_WIDTH	640
#define SCREEN_HEIGHT	480

#define ZOOM_WIDTH		(SCREEN_WIDTH / 2 + TILE_WIDTH)
#define ZOOM_HEIGHT		(VIEWPORT_HEIGHT / 2 + TILE_HEIGHT + TILE_HEIGHT / 2)

// If defined, use 32-bit colors instead of 8-bit [Default -> Undefined]
//#define RGBMODE

#ifndef RGBMODE
#define SCREEN_BPP		8
#else
#define SCREEN_BPP		32
#endif

#define BORDER_LEFT		64
#define BORDER_TOP		160
#define BORDER_RIGHT	64
#define BORDER_BOTTOM	16

#define SCREEN_X		BORDER_LEFT
#define SCREEN_Y		BORDER_TOP

#define BUFFER_WIDTH	(BORDER_LEFT + SCREEN_WIDTH + BORDER_RIGHT)
#define BUFFER_HEIGHT	(BORDER_TOP + SCREEN_HEIGHT + BORDER_BOTTOM)

#define TILE_WIDTH		64
#define TILE_HEIGHT		32

#define PANEL_WIDTH     640
#define PANEL_HEIGHT    128
#define PANEL_TOP		(SCREEN_HEIGHT - PANEL_HEIGHT)
#define PANEL_LEFT		(SCREEN_WIDTH - PANEL_WIDTH) / 2
#define PANEL_X			(SCREEN_X + PANEL_LEFT)
#define PANEL_Y			(SCREEN_Y + PANEL_TOP)

#define SPANEL_WIDTH	 320
#define SPANEL_HEIGHT	 352

#define RIGHT_PANEL		(SCREEN_WIDTH - SPANEL_WIDTH)
#define RIGHT_PANEL_X	(SCREEN_X + RIGHT_PANEL)

#if SCREEN_WIDTH <= PANEL_WIDTH
#define VIEWPORT_HEIGHT	(SCREEN_HEIGHT - PANEL_HEIGHT)
#else
#define VIEWPORT_HEIGHT	SCREEN_HEIGHT
#endif

#define DIALOG_TOP		((SCREEN_HEIGHT - PANEL_HEIGHT) / 2 - 18)
#define DIALOG_Y		(SCREEN_Y + DIALOG_TOP)

#define SCREENXY(x, y) ((x) + SCREEN_X + ((y) + SCREEN_Y) * BUFFER_WIDTH)

#define MemFreeDbg(p)       \
	{                       \
		void *p__p;         \
		p__p = p;           \
		p    = NULL;        \
		mem_free_dbg(p__p); \
	}

#undef assert

#ifndef _DEBUG
// A bare expression: VC4.2 drops it where it has no side effect, a cast to void stays in its way.
// VC5 warns about one (C4552), and Hellfire needs the cast
#if !defined(HELLFIRE) && VERSION < 105
#define assert(exp) (exp)
#else
#define assert(exp) ((void)(exp))
#endif
#else
#define assert(exp) (void)((exp) || (assert_fail(__LINE__, __FILE__, #exp), 0))
#endif

#ifndef INVALID_FILE_ATTRIBUTES
#define INVALID_FILE_ATTRIBUTES ((DWORD)-1)
#endif

// Typedef for the function pointer
typedef void (*_PVFV)(void);

#if defined(_MSC_VER) && !defined(__APPLE__)
// Define our segment names
#define SEGMENT_C_INIT ".CRT$XCU"

// Build our various function tables and insert them into the correct segments.
#pragma data_seg(SEGMENT_C_INIT)
#pragma data_seg() // Switch back to the default segment
// Call function pointer arrays and place them in the segments created above
#define SEG_ALLOCATE(SEGMENT) __declspec(allocate(SEGMENT))
#else
#define SEG_ALLOCATE(SEGMENT)
#endif

#if (_MSC_VER == 1200)
#define __FINLINE __forceinline
#elif VERSION == 105
#define __FINLINE __inline
#else
#define __FINLINE
#endif

#ifndef _BIG_ENDIAN_
#define SwapLE32
#else
#define SwapLE32(value) (value << 24 | (value & 0xFF00) << 8 | (value & 0xFF0000) >> 8 | value >> 24);
#endif

// PAD_NAMES(id, a, b, c, d) declares 0xabcd unused prototypes. VC4.2 and VC5 generate different code for the same
// function depending on its symbol keys, which are numbered in declaration order, so a .cpp that needs it puts
// one right after its includes to stand in for declarations the original build had and ours lacks.
#define PAD_1(p) void p();
#define PAD_16(p) \
	PAD_1(p##0) PAD_1(p##1) PAD_1(p##2) PAD_1(p##3) PAD_1(p##4) PAD_1(p##5) PAD_1(p##6) PAD_1(p##7) PAD_1(p##8) \
	PAD_1(p##9) PAD_1(p##a) PAD_1(p##b) PAD_1(p##c) PAD_1(p##d) PAD_1(p##e) PAD_1(p##f)
#define PAD_256(p) \
	PAD_16(p##0) PAD_16(p##1) PAD_16(p##2) PAD_16(p##3) PAD_16(p##4) PAD_16(p##5) PAD_16(p##6) PAD_16(p##7) \
	PAD_16(p##8) PAD_16(p##9) PAD_16(p##a) PAD_16(p##b) PAD_16(p##c) PAD_16(p##d) PAD_16(p##e) PAD_16(p##f)
#define PAD_4096(p) \
	PAD_256(p##0) PAD_256(p##1) PAD_256(p##2) PAD_256(p##3) PAD_256(p##4) PAD_256(p##5) PAD_256(p##6) PAD_256(p##7) \
	PAD_256(p##8) PAD_256(p##9) PAD_256(p##a) PAD_256(p##b) PAD_256(p##c) PAD_256(p##d) PAD_256(p##e) PAD_256(p##f)
#define PAD_D0(p, f)
#define PAD_D1(p, f) f(p##0)
#define PAD_D2(p, f) PAD_D1(p, f) f(p##1)
#define PAD_D3(p, f) PAD_D2(p, f) f(p##2)
#define PAD_D4(p, f) PAD_D3(p, f) f(p##3)
#define PAD_D5(p, f) PAD_D4(p, f) f(p##4)
#define PAD_D6(p, f) PAD_D5(p, f) f(p##5)
#define PAD_D7(p, f) PAD_D6(p, f) f(p##6)
#define PAD_D8(p, f) PAD_D7(p, f) f(p##7)
#define PAD_D9(p, f) PAD_D8(p, f) f(p##8)
#define PAD_Da(p, f) PAD_D9(p, f) f(p##9)
#define PAD_Db(p, f) PAD_Da(p, f) f(p##a)
#define PAD_Dc(p, f) PAD_Db(p, f) f(p##b)
#define PAD_Dd(p, f) PAD_Dc(p, f) f(p##c)
#define PAD_De(p, f) PAD_Dd(p, f) f(p##d)
#define PAD_Df(p, f) PAD_De(p, f) f(p##e)
#define PAD_NAMES(id, a, b, c, d) \
	PAD_D##a(zz##id##_w, PAD_4096) PAD_D##b(zz##id##_x, PAD_256) PAD_D##c(zz##id##_y, PAD_16) \
	PAD_D##d(zz##id##_z, PAD_1)
// The same for some versions only: PAD_100 is also Spawn 1.00, PAD_102 is 1.02 to 1.04 (PAD_103 and PAD_104 add to it),
// PAD_102_ONLY just 1.02, PAD_S100_ONLY just Spawn 1.00. PAD_100_102, PAD_100_103, PAD_102_103 and PAD_103_104 are ranges, PAD_S100_104 is PAD_102 and Spawn 1.00, PAD_HF is
// Hellfire 1.01 and PAD_HF100 1.00. Two on one line with the same id declare the same names, a build that sees both gets each once.
#if VERSION == 100
#define PAD_100(id, a, b, c, d) PAD_NAMES(id, a, b, c, d)
#else
#define PAD_100(id, a, b, c, d)
#endif
#if VERSION <= 102
#define PAD_100_102(id, a, b, c, d) PAD_NAMES(id, a, b, c, d)
#else
#define PAD_100_102(id, a, b, c, d)
#endif
#if VERSION <= 103
#define PAD_100_103(id, a, b, c, d) PAD_NAMES(id, a, b, c, d)
#else
#define PAD_100_103(id, a, b, c, d)
#endif
#if VERSION == 100 && defined(SPAWN)
#define PAD_S100_ONLY(id, a, b, c, d) PAD_NAMES(id, a, b, c, d)
#else
#define PAD_S100_ONLY(id, a, b, c, d)
#endif
#if (defined(SPAWN) && VERSION == 100) || (VERSION > 100 && VERSION < 105 && !defined(HELLFIRE))
#define PAD_S100_104(id, a, b, c, d) PAD_NAMES(id, a, b, c, d)
#else
#define PAD_S100_104(id, a, b, c, d)
#endif
#if VERSION == 102
#define PAD_102_ONLY(id, a, b, c, d) PAD_NAMES(id, a, b, c, d)
#else
#define PAD_102_ONLY(id, a, b, c, d)
#endif
#if VERSION == 102 || VERSION == 103
#define PAD_102_103(id, a, b, c, d) PAD_NAMES(id, a, b, c, d)
#else
#define PAD_102_103(id, a, b, c, d)
#endif
#if VERSION == 103
#define PAD_103(id, a, b, c, d) PAD_NAMES(id, a, b, c, d)
#else
#define PAD_103(id, a, b, c, d)
#endif
#if (VERSION == 103 || VERSION == 104) && !defined(HELLFIRE)
#define PAD_103_104(id, a, b, c, d) PAD_NAMES(id, a, b, c, d)
#else
#define PAD_103_104(id, a, b, c, d)
#endif
#if VERSION > 100 && VERSION < 105 && !defined(HELLFIRE)
#define PAD_102(id, a, b, c, d) PAD_NAMES(id, a, b, c, d)
#else
#define PAD_102(id, a, b, c, d)
#endif
#if VERSION == 104 && !defined(HELLFIRE)
#define PAD_104(id, a, b, c, d) PAD_NAMES(id, a, b, c, d)
#else
#define PAD_104(id, a, b, c, d)
#endif
#if VERSION == 105
#define PAD_105(id, a, b, c, d) PAD_NAMES(id, a, b, c, d)
#else
#define PAD_105(id, a, b, c, d)
#endif
#if VERSION == 107
#define PAD_107(id, a, b, c, d) PAD_NAMES(id, a, b, c, d)
#else
#define PAD_107(id, a, b, c, d)
#endif
#if VERSION == 108
#define PAD_108(id, a, b, c, d) PAD_NAMES(id, a, b, c, d)
#else
#define PAD_108(id, a, b, c, d)
#endif
#if HELLFIRE >= 101
#define PAD_HF(id, a, b, c, d) PAD_NAMES(id, a, b, c, d)
#else
#define PAD_HF(id, a, b, c, d)
#endif
#if defined(HELLFIRE) && HELLFIRE < 101
#define PAD_HF100(id, a, b, c, d) PAD_NAMES(id, a, b, c, d)
#else
#define PAD_HF100(id, a, b, c, d)
#endif
