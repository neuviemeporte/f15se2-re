#ifndef F15_SE2_STTYPES
#define F15_SE2_STTYPES
/* start.exe hardware / comm-block / overlay constants. */

#define F15_SE2_START
#define OVL_HDR_CODESEG 0x18
#define OVL_HDR_FIRSTIDX 0x1c
#define OVL_HDR_SIZE1 0x1e
#define OVL_HDR_SIZE2 0x20
#define OVL_HDR_SLOTCOUNT 0x22
#define OVL_HDR_FIRSTPTR 0x24
#define SEGMENT_BDA 0x40
#define TIMEOUT_MPS 120
#define BDA_EGASW 0x88
#define TIMEOUT_ADV 180
#define BDA_CRTC 0x463
#define DOS_PRINT_STR 0x9
#define DOS_ERROR_RMDIR 0x10
#define DOS_SET_VECTOR 0x25
#define DOS_ALLOC_MEM 0x48
#define IRQ_PIT 0x8
#define INT_VIDEO 0x10
#define IRQ_KBD 0x16
#define IRQ_TIME 0x1a
#define INT_CTRL_BREAK 0x1b
#define IRQ_DOS 0x21
#define PORT_PIT_TIME0 0x40
#define PORT_PIT_CNTRL 0x43
#define SCREEN_MAXY 199
#define SCREEN_MAXX 319
#define FILE_READBUF_SIZE 0x200

#endif /* F15_SE2_STTYPES */
