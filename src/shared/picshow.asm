; picshow.asm - unpack 320x200 pictures onto a page or into a buffer
;
; The four routines do the same, but for where the picture comes from and goes to.
; Some of the calls do nothing with the MCGA driver, see docs/mgraphic.
.8086
.MODEL SMALL

EXTRN _gfx_getPageSeg:FAR
EXTRN _gfx_getRowOffset:FAR
EXTRN _gfx_clearPage:FAR
EXTRN _gfx_fillRow:FAR
EXTRN _gfx_fillRow2:FAR
EXTRN _gfx_copyRow:FAR
EXTRN _gfx_nop36:FAR
EXTRN _gfx_nop37:FAR
EXTRN decodePicRow:NEAR
EXTRN readFileSector:NEAR
EXTRN readMemorySector:NEAR
EXTRN fileHandle:WORD
EXTRN fileReadPos:WORD
EXTRN memReadSeg:WORD
EXTRN memReadOffset:WORD

PUBLIC _showPicFile
PUBLIC _decodePicRaw
PUBLIC _decodePicFromMemory
PUBLIC _decodePic
PUBLIC picNothing
PUBLIC picDecodedRowBuf
PUBLIC picPageIndex
PUBLIC picRowOffset
PUBLIC picReadFromFilePtr

ROW_LENGTH equ 320
PICTURE_SIZE equ ROW_LENGTH * 200
READ_BUF_SIZE equ 512

.DATA

picDecodedRowBuf db ROW_LENGTH dup(0)
picScreenBufSize dw 0 ; how much of the picture is left
picPageIndex dw 0
picRowOffset dw 0 ; of the row in the page
    dw 0 ; not used
picRow dw 0
picReadFromFilePtr dw 0 ; refills fileReadBuf

.CODE

; void showPicFile(int handle, int page)
; Show a picture from an open file on a page
_showPicFile proc near
    push bp
    mov bp, sp
    push di
    push si
    push es
    push bp

    mov ax, offset readFileSector
    mov picReadFromFilePtr, ax
    mov ax, [bp+4]
    mov fileHandle, ax
    mov ax, [bp+6]
    mov picPageIndex, ax
    call picNothing
    mov si, picPageIndex
    call far ptr _gfx_getPageSeg
    call far ptr _gfx_clearPage
    mov picRow, 0
    mov picScreenBufSize, PICTURE_SIZE

showPicNextRow:
    mov di, picRow
    call far ptr _gfx_getRowOffset
    mov picRowOffset, ax
    call decodePicRow
    mov di, picRowOffset
    mov bp, offset picDecodedRowBuf
    mov bx, picRow
    call far ptr _gfx_fillRow
    mov di, picRowOffset
    call far ptr _gfx_copyRow
    inc picRow
    sub picScreenBufSize, ROW_LENGTH
    jnz short showPicNextRow

    pop bp
    pop es
    pop si
    pop di
    mov sp, bp
    pop bp
    ret
_showPicFile endp

; void decodePicRaw(int handle, int segment)
; Unpack a picture from an open file into a buffer
_decodePicRaw proc near
    push bp
    mov bp, sp
    push di
    push si
    push es
    push bp

    mov ax, offset readFileSector
    mov picReadFromFilePtr, ax
    mov ax, [bp+4]
    mov fileHandle, ax
    mov ax, [bp+6]
    mov es, ax
    call far ptr _gfx_clearPage
    call picNothing
    mov picRow, 0
    mov picScreenBufSize, PICTURE_SIZE

rawNextRow:
    mov di, picRow
    call far ptr _gfx_getRowOffset
    mov picRowOffset, ax
    call decodePicRow
    mov di, picRowOffset
    mov bp, offset picDecodedRowBuf
    mov bx, picRow
    call far ptr _gfx_fillRow
    mov di, picRowOffset
    call far ptr _gfx_nop37
    inc picRow
    sub picScreenBufSize, ROW_LENGTH
    jnz short rawNextRow

    pop bp
    pop es
    pop si
    pop di
    mov sp, bp
    pop bp
    ret
_decodePicRaw endp

; void decodePicFromMemory(int sourceSegment, int segment)
; Unpack a picture that is already in memory into a buffer
_decodePicFromMemory proc near
    push bp
    mov bp, sp
    push di
    push si
    push es
    push bp

    mov ax, offset readMemorySector
    mov picReadFromFilePtr, ax
    mov fileReadPos, READ_BUF_SIZE ; nothing was read yet
    mov memReadOffset, 0
    mov ax, [bp+4]
    mov memReadSeg, ax
    mov ax, [bp+6]
    mov es, ax
    call far ptr _gfx_clearPage
    call picNothing
    mov picRow, 0
    mov picScreenBufSize, PICTURE_SIZE

memNextRow:
    mov di, picRow
    call far ptr _gfx_getRowOffset
    mov picRowOffset, ax
    call decodePicRow
    mov di, picRowOffset
    mov bp, offset picDecodedRowBuf
    mov bx, picRow
    call far ptr _gfx_fillRow
    mov di, picRowOffset
    call far ptr _gfx_nop37
    inc picRow
    sub picScreenBufSize, ROW_LENGTH
    jnz short memNextRow

    pop bp
    pop es
    pop si
    pop di
    mov sp, bp
    pop bp
    ret
_decodePicFromMemory endp

; void decodePic(int handle, int segment)
; Like decodePicRaw, but through other slots of the driver
_decodePic proc near
    push bp
    mov bp, sp
    push di
    push si
    push es
    push bp

    mov ax, offset readFileSector
    mov picReadFromFilePtr, ax
    mov ax, [bp+4]
    mov fileHandle, ax
    mov ax, [bp+6]
    mov es, ax
    call far ptr _gfx_clearPage
    call picNothing
    mov picRow, 0
    mov picScreenBufSize, PICTURE_SIZE

decodePicNextRow:
    mov di, picRow
    call far ptr _gfx_getRowOffset
    mov picRowOffset, ax
    call decodePicRow
    mov di, picRowOffset
    mov bp, offset picDecodedRowBuf
    mov bx, picRow
    call far ptr _gfx_fillRow2
    mov di, picRowOffset
    call far ptr _gfx_nop36
    inc picRow
    sub picScreenBufSize, ROW_LENGTH
    jnz short decodePicNextRow

    pop bp
    pop es
    pop si
    pop di
    mov sp, bp
    pop bp
    ret
_decodePic endp

; Does nothing
picNothing proc near
    ret
picNothing endp

END
