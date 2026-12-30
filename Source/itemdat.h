/**
 * @file itemdat.h
 *
 * Interface of all item data.
 */
#ifndef __ITEMDAT_H__
#define __ITEMDAT_H__

extern ItemDataStruct AllItemsList[];
extern const PLStruct PL_Prefix[];
PAD_100(itemdat_PL_Suffix, 0, 0, 0, 7)
extern const PLStruct PL_Suffix[];
extern const UItemStruct UniqueItemList[];

#endif /* __ITEMDAT_H__ */
