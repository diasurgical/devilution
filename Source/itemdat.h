/**
 * @file itemdat.h
 *
 * Interface of all item data.
 */
#ifndef __ITEMDAT_H__
#define __ITEMDAT_H__

extern ItemDataStruct AllItemsList[];
extern const PLStruct PL_Prefix[];
#if !defined(SPAWN) && VERSION == 100
PAD_NAMES(itemdat_PL_Suffix, 0, 0, 0, 7)
#endif
extern const PLStruct PL_Suffix[];
extern const UItemStruct UniqueItemList[];

#endif /* __ITEMDAT_H__ */
