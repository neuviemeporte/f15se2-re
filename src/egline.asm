; egline.asm - draws lines and pixels at the position of a page, not used
.8086
EXTRN _gfx_getCurPageSeg:FAR
EXTRN _gfx_setCurPageSeg:FAR
EXTRN _gfx_setPage1:FAR
EXTRN _gfx_setDrawColor:FAR
EXTRN _gfx_drawLine:FAR
EXTRN _gfx_plotPixel:FAR
EXTRN _gfx_nop23:FAR

_DATA segment word public 'DATA'
EXTRN _lineX1:WORD
EXTRN _lineX2:WORD
EXTRN _lineY1:WORD
EXTRN _lineY2:WORD
_DATA ends
DGROUP group _DATA

; In a page descriptor, see PageDesc in struct.h
PAGE_NUMBER equ 0
PAGE_COLOR equ 4
PAGE_X equ 8
PAGE_Y equ 0Ah

_TEXT segment word public 'CODE'
    assume cs:_TEXT, ds:DGROUP

PUBLIC _drawLineTo
PUBLIC _drawPixelAtPos

; void drawLineTo(int *page, int x, int y)
; Draw a line from the position of the page to x, y, which becomes its position.
; The current page is restored.
_drawLineTo proc near
    push bp
    mov bp, sp
    push di
    push si
    push bp
    call far ptr _gfx_getCurPageSeg
    push ax

    mov bx, [bp+4]
    mov ax, [bx+PAGE_X]
    mov _lineX1, ax
    mov ax, [bx+PAGE_Y]
    mov _lineY1, ax
    mov ax, [bp+6]
    mov _lineX2, ax
    mov [bx+PAGE_X], ax
    mov ax, [bp+8]
    mov _lineY2, ax
    mov [bx+PAGE_Y], ax

    mov ax, [bx+PAGE_NUMBER]
    call far ptr _gfx_setPage1
    mov ah, [bx+PAGE_COLOR]
    call far ptr _gfx_setDrawColor
    mov ax, _lineX1
    mov bx, _lineY1
    mov cx, _lineX2
    mov dx, _lineY2
    call far ptr _gfx_drawLine
    call far ptr _gfx_nop23

    pop ax
    call far ptr _gfx_setCurPageSeg
    pop bp
    pop si
    pop di
    pop bp
    ret
_drawLineTo endp

; void drawPixelAtPos(int *page)
; Set the pixel at the position of the page. The current page is restored.
; BUGFIX: this gives the number of the page to a slot that takes a segment
_drawPixelAtPos proc near
    push bp
    mov bp, sp
    push di
    push si
    push bp
    call far ptr _gfx_getCurPageSeg
    push ax

    mov bx, [bp+4]
    mov ax, [bx+PAGE_X]
    mov _lineX1, ax
    mov ax, [bx+PAGE_Y]
    mov _lineY1, ax

    mov ax, [bx+PAGE_NUMBER]
    call far ptr _gfx_setCurPageSeg
    mov ah, [bx+PAGE_COLOR]
    call far ptr _gfx_setDrawColor
    mov ax, _lineX1
    mov bx, _lineY1
    call far ptr _gfx_plotPixel
    call far ptr _gfx_nop23

    pop ax
    call far ptr _gfx_setCurPageSeg
    pop bp
    pop si
    pop di
    pop bp
    ret
_drawPixelAtPos endp

_TEXT ends

END
