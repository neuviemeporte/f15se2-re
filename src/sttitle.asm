; sttitle.asm - check which disk is in the drive, and show the title picture
.8086
.MODEL SMALL

EXTRN _gfx_getPageSeg:FAR
EXTRN _gfx_clearPage:FAR
EXTRN _gfx_fillRow:FAR
EXTRN _gfx_copyRow:FAR
EXTRN decodePicRow:NEAR
EXTRN readFileSector:NEAR
EXTRN fileHandle:WORD
EXTRN picDecodedRowBuf:BYTE
EXTRN picPageIndex:WORD
EXTRN picRowOffset:WORD
EXTRN picReadFromFilePtr:WORD

PUBLIC _checkDiskALabel
PUBLIC _picBlit

.DATA

    db '*.*', 0 ; not used
volumeLabel db 'I', 3, 'F15A', 0
; extended FCB that finds any volume label
searchFCB db 0FFh, 5 dup(0), 8
    db 0, 11 dup('?'), 25 dup(0)
diskTransferArea db 133 dup(0)
titleRow dw 0

.CODE

; int checkDiskALabel(void), 0 if the disk has the label of disk A
_checkDiskALabel proc near
    mov ah, 1Ah
    mov dx, offset diskTransferArea
    int 21h
    mov ah, 11h
    mov dx, offset searchFCB
    int 21h
    or al, al
    jnz short searchDone
    xor ah, ah
    mov bx, 0FFFFh
searchCompare:
    inc bx
    mov al, volumeLabel[bx]
    or al, al
    jz short searchDone
    sub al, diskTransferArea[bx+8]
    jz short searchCompare
searchDone:
    ret
_checkDiskALabel endp

; void picBlit(int handle, int page), for the 640x350 title: 700 rows of 40 bytes
_picBlit proc near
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
    mov si, picPageIndex
    call far ptr _gfx_getPageSeg
    call far ptr _gfx_clearPage
    mov titleRow, 0
    mov picRowOffset, 0
titleNextRow:
    mov di, titleRow
    shl di, 1
    call decodePicRow
    mov di, picRowOffset
    mov bp, offset picDecodedRowBuf
    mov bx, titleRow
    call far ptr _gfx_fillRow
    mov di, picRowOffset
    call far ptr _gfx_copyRow
    inc titleRow
    add picRowOffset, 40
    cmp titleRow, 700
    jnz short titleNextRow
    pop bp
    pop es
    pop si
    pop di
    mov sp, bp
    pop bp
    ret
_picBlit endp

END
