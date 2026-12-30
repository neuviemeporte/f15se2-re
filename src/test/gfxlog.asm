; gfxlog.asm - graphics slots for the tests, which write down their arguments
;
; Like the ones of the driver, these take their arguments in registers. All registers
; are saved, so that a caller can't depend on what the driver does to them.
.8086
.MODEL SMALL

PUBLIC _logSetPage1
PUBLIC _logSetPageN
PUBLIC _logSetCurPageSeg
PUBLIC _logGetCurPageSeg
PUBLIC _logDrawLine
PUBLIC _logSetDrawColor
PUBLIC _logSetColor
PUBLIC _logDirtyRect
PUBLIC _logNothing
PUBLIC _logGetPageSeg
PUBLIC _logGetRowOffset
PUBLIC _logClearPage
PUBLIC _logFillRow
PUBLIC _logPageSegs
PUBLIC _logCurPageSeg

EXTRN _logPage:near
EXTRN _logPageSeg:near
EXTRN _logLine:near
EXTRN _logColor:near
EXTRN _logSpans:near

PAGE_WIDTH equ 320
PAGE_WORDS equ 32000

.DATA

_logPageSegs dw 2 dup(0)
_logCurPageSeg dw 1234h ; what gfx_getCurPageSeg returns, a test can put its own page here

.CODE

saveRegs MACRO
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    push bp
    push es
    pushf
ENDM

restoreRegs MACRO
    popf
    pop es
    pop bp
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
ENDM

; Slot 0dh, AX = the number of the page
_logSetPage1 proc far
    saveRegs
    push ax
    call _logPage
    add sp, 2
    restoreRegs
    retf
_logSetPage1 endp

; Slot 0eh, the same with the number on the stack
_logSetPageN proc far
    push bp
    mov bp, sp
    push ax
    mov ax, [bp+6]
    push cs
    call near ptr _logSetPage1
    pop ax
    pop bp
    retf
_logSetPageN endp

; Slot 0fh, AX = the segment of the page
_logSetCurPageSeg proc far
    saveRegs
    push ax
    call _logPageSeg
    add sp, 2
    restoreRegs
    retf
_logSetCurPageSeg endp

; Slot 10h
_logGetCurPageSeg proc far
    mov ax, _logCurPageSeg
    retf
_logGetCurPageSeg endp

; Slot 1fh, a line from AX, BX to CX, DX
_logDrawLine proc far
    saveRegs
    push dx
    push cx
    push bx
    push ax
    call _logLine
    add sp, 8
    restoreRegs
    retf
_logDrawLine endp

; Slot 20h, AH = the color
_logSetDrawColor proc far
    saveRegs
    mov al, ah
    sub ah, ah
    push ax
    call _logColor
    add sp, 2
    restoreRegs
    retf
_logSetDrawColor endp

; Slot 21h, the same with the color on the stack
_logSetColor proc far
    push bp
    mov bp, sp
    push ax
    mov ah, [bp+6]
    push cs
    call near ptr _logSetDrawColor
    pop ax
    pop bp
    retf
_logSetColor endp

; Slots 25h and 28h, BX = the spans, AX and CX = the first and last row
_logDirtyRect proc far
    saveRegs
    push cx
    push ax
    push bx
    call _logSpans
    add sp, 6
    restoreRegs
    retf
_logDirtyRect endp

; Slot 22h
_logNothing proc far
    retf
_logNothing endp

; Slot 38h, SI = the number of the page, returns its segment in ES. It isn't selected.
_logGetPageSeg proc far
    push bx
    mov bx, si
    shl bx, 1
    mov es, _logPageSegs[bx]
    pop bx
    retf
_logGetPageSeg endp

; Slot 3ah, DI = the row, returns its offset in AX, and DI * 2 in DI
_logGetRowOffset proc far
    push dx
    mov ax, PAGE_WIDTH
    mul di
    pop dx
    shl di, 1
    retf
_logGetRowOffset endp

; Slot 3bh, ES = the segment of the page
_logClearPage proc far
    sub ax, ax
    sub di, di
    mov cx, PAGE_WORDS
    rep stosw
    retf
_logClearPage endp

; Slots 33h and 34h, SS:BP = the pixels, ES:DI = where they go
_logFillRow proc far
    push ds
    push ss
    pop ds
    mov si, bp
    mov cx, PAGE_WIDTH / 2
    rep movsw
    pop ds
    retf
_logFillRow endp

END
