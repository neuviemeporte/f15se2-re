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

_TEXT segment word public 'CODE'
    assume cs:_TEXT, ds:DGROUP

PUBLIC _drawLineTo
PUBLIC _drawPixelAtPos

; ==== seg000:0xdc00 ====
; void drawLineTo(int *page, int x, int y)
; The line starts at the position in words 4 and 5 of the page, which moves to its end
_drawLineTo proc near
    push bp
    mov bp, sp
    push di
    push si
    push bp
    call far ptr _gfx_getCurPageSeg
    push ax
    mov bx, [bp+4]
    mov ax, [bx+8]
    mov _lineX1, ax
    mov ax, [bx+0Ah]
    mov _lineY1, ax
    mov ax, [bp+6]
    mov _lineX2, ax
    mov [bx+8], ax
    mov ax, [bp+8]
    mov _lineY2, ax
    mov [bx+0Ah], ax
    mov ax, [bx]
    call far ptr _gfx_setPage1
    mov ah, [bx+4]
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

; ==== seg000:0xdc60 ====
; void drawPixelAtPos(int *page)
_drawPixelAtPos proc near
    push bp
    mov bp, sp
    push di
    push si
    push bp
    call far ptr _gfx_getCurPageSeg
    push ax
    mov bx, [bp+4]
    mov ax, [bx+8]
    mov _lineX1, ax
    mov ax, [bx+0Ah]
    mov _lineY1, ax
    mov ax, [bx]
    call far ptr _gfx_setCurPageSeg
    mov ah, [bx+4]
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
