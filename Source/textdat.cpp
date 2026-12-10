/**
 * @file textdat.cpp
 *
 * Implementation of all dialog texts.
 */
#include "all.h"

#define SPEECH(id, text, scrolling, speed, sfx) static char sz##id[] = text;
#define SPEECH_AS(id, other, scrolling, speed, sfx)
#define SPEECH_TEXT(id, text) static char sz##id[] = text;
#ifdef HELLFIRE
#include "textdat_hf.inc"
#else
#include "textdat.inc"
#endif
#undef SPEECH
#undef SPEECH_AS
#undef SPEECH_TEXT

/** Contains the data related to each speech ID. */
const TextDataStruct alltext[] = {
#define SPEECH(id, text, scrolling, speed, sfx) { sz##id, scrolling, speed, sfx },
#define SPEECH_AS(id, other, scrolling, speed, sfx) { sz##other, scrolling, speed, sfx },
#define SPEECH_TEXT(id, text)
#include "textdat.inc"
#undef SPEECH
#undef SPEECH_AS
#undef SPEECH_TEXT
};
/** unused */
#ifdef HELLFIRE
extern const DWORD gdwAllTextEntries = 338;
#else
extern const DWORD gdwAllTextEntries = 259;
#endif
