#ifndef OFFSETS_H
#define OFFSETS_H

#define SIZE_PARAGRAPH 16
#define PARA_TO_BYTES(para) ((uint32)(para) * SIZE_PARAGRAPH)

#define SEG_LOWMEM 0
#define OFF_BDA_KEYFLAGS 0x417
#define OFF_IACA_START 0x4f0
#define OFF_IACA_NEEDSPLASH 0x4f2
/* 1 once the graphics mode has been set: f15.com sets it to 0, START.EXE to 1.
   DS.EXE also sets it to 1 if the COMM monochrome flag is 1. */
#define OFF_IACA_FLAG2 0x4f4
/* segment of the digitised speech, egame passes it on to the sound overlay */
#define OFF_IACA_SPEECH 0x4fe

#define SEG_BDA 0x40
#define OFF_BDA_FLOPPYMOTOR 0x440
#define OFF_BDA_EGASWITCH 0x88

#endif /* OFFSETS_H */
