/**
 * @file textdat.cpp
 *
 * Implementation of all dialog texts.
 */
#include "all.h"

#define TEXT(id, text, scrolling, speed, sfx) static char sz##id[] = text;
#define TEXT_AS(id, other, scrolling, speed, sfx)
#define TEXT_STRING(id, text) static char sz##id[] = text;
#include "textdat.inc"
#undef TEXT
#undef TEXT_AS
#undef TEXT_STRING

/** Contains the data related to each speech ID. */
const TextDataStruct alltext[] = {
#define TEXT(id, text, scrolling, speed, sfx) { sz##id, scrolling, speed, sfx },
#define TEXT_AS(id, other, scrolling, speed, sfx) { sz##other, scrolling, speed, sfx },
#define TEXT_STRING(id, text)
#include "textdat.inc"
#undef TEXT
#undef TEXT_AS
#undef TEXT_STRING
};
/** unused */
const DWORD gdwAllTextEntries = 259;
