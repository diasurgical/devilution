/**
 * @file error.h
 *
 * Interface of in-game message functions.
 */
#ifndef __ERROR_H__
#define __ERROR_H__

PAD_100(error_msgdelay, 0, 0, 1, 0)
extern char msgdelay;
extern char msgflag;

void InitDiabloMsg(char e);
void ClrDiabloMsg();
void DrawDiabloMsg();

#endif /* __ERROR_H__ */
