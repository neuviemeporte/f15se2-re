; draw2d.asm - rectangles, and clipping for lines
;
; dirtyMinBuf and dirtyMaxBuf hold the leftmost and rightmost column to paint, for
; each of 220 rows. The overlay expects them right after each other.

.8086
; without .MODEL, because that aligns the code to a word
_DATA segment word public 'DATA'
_DATA ends
DGROUP group _DATA

EXTRN _gfx_getCurPageSeg:FAR
EXTRN _gfx_setCurPageSeg:FAR
EXTRN _gfx_setPage1:FAR
EXTRN _gfx_setDrawColor:FAR
EXTRN _gfx_nop22:FAR
EXTRN _gfx_drawLine:FAR
EXTRN _gfx_dirtyRect:FAR
EXTRN _gfx_dirtyRect2:FAR
EXTRN _gfx_nop51:FAR

PUBLIC _fillRect
PUBLIC _clearRect
PUBLIC _fillDirtyRows
PUBLIC _resetDirtyRows
PUBLIC clearDirtyRects
PUBLIC addRowSpan
PUBLIC addClampedColumn
PUBLIC addEdge
PUBLIC _drawLineFar
PUBLIC _drawClipLine
PUBLIC clipAndDrawLine
PUBLIC computeOutcode
PUBLIC clipDivideOverflow
PUBLIC _lineX1
PUBLIC _lineX2
PUBLIC _lineY1
PUBLIC _lineY2
PUBLIC _clipMaxX
PUBLIC _clipMaxY

_DATA segment

    dw 2 dup(0) ; not used
clearRectX dw 0
clearRectY dw 0
clearRectWidth dw 0
clearRectHeight dw 0
    db 0 ; not used
_lineX1 dw 0
_lineX2 dw 0
_lineY1 dw 0
_lineY2 dw 0
dirtyMinBuf dw 220 dup(0FFFFh)
dirtyMaxBuf dw 220 dup(0)
edgeDx dw 0
edgeDy dw 0
dirtyRectMin dw 0FFFFh ; first and last row in use
dirtyRectMax dw 0
    db 0 ; not used
clipOutcode db 0
clipDx dw 0
clipDy dw 0
clipDxHalf dw 0
clipDyHalf dw 0
_clipMaxX dw 319
_clipMaxY dw 111

_DATA ends

_TEXT segment byte public 'CODE'
    assume cs:_TEXT, ds:DGROUP

; void fillRect(struct PageDesc *page, int x1, int y1, int x2, int y2)
; Like clearRect, but uses color instead of bgColor
_fillRect proc near
    push bp
    mov bp,sp
    push di
    push si
    push bp
    push ds
    pop es
    call far ptr _gfx_getCurPageSeg
    push ax
    mov bx,word ptr [bp+4]
    mov ax,word ptr [bx]
    call far ptr _gfx_setPage1
    mov ah,byte ptr [bx+4]
    call far ptr _gfx_setDrawColor
    call clearDirtyRects
    mov ax,word ptr [bp+0Ah]
    sub ax,word ptr [bp+6]
    mov clearRectWidth,ax
    mov ax,word ptr [bp+0Ch]
    sub ax,word ptr [bp+8]
    inc ax
    mov clearRectHeight,ax
    mov cx,word ptr [bp+0Ch]
    mov si,word ptr [bp+8]
    mov clearRectY,si
    mov dirtyRectMax,cx
    mov dirtyRectMin,si
    sub cx,si
    inc cx
    lea di,dirtyMinBuf
    shl si,1h
    add di,si
    mov ax,word ptr [bp+6]
    mov clearRectX,ax
    mov dx,cx
    rep stosw
    mov cx,dx
    lea di,dirtyMaxBuf
    add di,si
    mov ax,word ptr [bp+0Ah]
    rep stosw
    mov bx,offset DGROUP:dirtyMinBuf
    mov ax,dirtyRectMin
    mov cx,dirtyRectMax
    call far ptr _gfx_dirtyRect2
    call far ptr _gfx_nop22
    mov ax,clearRectX
    mov bx,clearRectY
    mov cx,clearRectWidth
    mov dx,clearRectHeight
    call far ptr _gfx_nop51
    pop ax
    call far ptr _gfx_setCurPageSeg
    pop bp
    pop si
    pop di
    mov sp,bp
    pop bp
    ret
_fillRect endp

; void clearRect(struct PageDesc *page, int x1, int y1, int x2, int y2)
_clearRect proc near
    push bp
    mov bp,sp
    push di
    push si
    push bp
    push ds
    pop es
    call far ptr _gfx_getCurPageSeg
    push ax
    mov bx,word ptr [bp+4]
    mov ax,word ptr [bx]
    call far ptr _gfx_setPage1
    mov ah,byte ptr [bx+6]
    call far ptr _gfx_setDrawColor
    call clearDirtyRects
    mov ax,word ptr [bp+0Ah]
    sub ax,word ptr [bp+6]
    mov clearRectWidth,ax
    mov ax,word ptr [bp+0Ch]
    sub ax,word ptr [bp+8]
    inc ax
    mov clearRectHeight,ax
    mov cx,word ptr [bp+0Ch]
    mov si,word ptr [bp+8]
    mov clearRectY,si
    mov dirtyRectMax,cx
    mov dirtyRectMin,si
    sub cx,si
    inc cx
    lea di,dirtyMinBuf
    shl si,1h
    add di,si
    mov ax,word ptr [bp+6]
    mov clearRectX,ax
    mov dx,cx
    rep stosw
    mov cx,dx
    lea di,dirtyMaxBuf
    add di,si
    mov ax,word ptr [bp+0Ah]
    rep stosw
    mov bx,offset DGROUP:dirtyMinBuf
    mov ax,dirtyRectMin
    mov cx,dirtyRectMax
    call far ptr _gfx_dirtyRect2
    call far ptr _gfx_nop22
    mov ax,clearRectX
    mov bx,clearRectY
    mov cx,clearRectWidth
    mov dx,clearRectHeight
    call far ptr _gfx_nop51
    pop ax
    call far ptr _gfx_setCurPageSeg
    pop bp
    pop si
    pop di
    mov sp,bp
    pop bp
    ret
_clearRect endp

; void fillDirtyRows(void)
_fillDirtyRows proc near
    push di
    push si
    push bp
    mov ax, dirtyRectMin
    mov cx, dirtyRectMax
    mov bx, offset DGROUP:dirtyMinBuf
    call far ptr _gfx_dirtyRect
    pop bp
    pop si
    pop di
    ret
_fillDirtyRows endp

; void resetDirtyRows(void)
_resetDirtyRows proc near
    push di
    call clearDirtyRects
    pop di
    ret
_resetDirtyRows endp

clearDirtyRects proc near
    mov di, dirtyRectMin
    or di, di
    js short cdr_done
    mov cx, dirtyRectMax
    inc cx
    sub cx, di
    shl di, 1
    mov bx, cx
    mov dx, di
    add di, offset DGROUP:dirtyMinBuf
    mov ax, 0FFFFh
    rep stosw
    mov dirtyRectMin, ax
    mov cx, bx
    mov di, dx
    add di, offset DGROUP:dirtyMaxBuf
    sub ax, ax
    rep stosw
    mov dirtyRectMax, ax
cdr_done:
    ret
clearDirtyRects endp

; Rows di to dx start at column 0 (si = 0) or end at column clipMaxX (si = clipMaxX)
addRowSpan proc near
    mov cx, di
    or si, si
    lea di, dirtyMinBuf
    je short spanOrder
    cmp si, _clipMaxX
    jne short spanDone
    lea di, dirtyMaxBuf
spanOrder:
    cmp cx, dx
    jge short spanTop
    xchg cx, dx
spanTop:
    or dx, dx
    jns short spanBottom
    sub dx, dx
spanBottom:
    cmp cx, _clipMaxY
    jle short spanMax
    mov cx, _clipMaxY
spanMax:
    cmp cx, dirtyRectMax
    jbe short spanMin
    mov dirtyRectMax, cx
spanMin:
    cmp dx, dirtyRectMin
    jae short spanFill
    mov dirtyRectMin, dx
spanFill:
    add di, dx
    add di, dx
    sub cx, dx
    inc cx
    mov ax, si
    rep stosw
spanDone:
    ret
addRowSpan endp

; Same, if column bx is outside the screen; si is set to the side it is on
addClampedColumn proc near
    sub si, si
    or bx, bx
    js short addRowSpan
    mov si, _clipMaxX
    cmp bx, si
    jg short addRowSpan
    ret
addClampedColumn endp

; Widen the rows from lineY1 to lineY2 so they include the line, an edge of a polygon
addEdge proc near
    mov ax, _lineX2
    cmp ax, _lineX1
    jae short edgeOrdered
    mov bx, _lineX1
    mov _lineX2, bx
    mov _lineX1, ax
    mov ax, _lineY2
    mov bx, _lineY1
    mov _lineY2, bx
    mov _lineY1, ax
edgeOrdered:
    mov bx, _lineX2
    sub bx, _lineX1
    mov edgeDx, bx
    mov ax, _lineY2
    mov dx, ax
    mov cx, _lineY1
    sub ax, cx
    mov bp, 2
    jns short edgeDown
    xchg cx, dx
    neg bp
    neg ax
edgeDown:
    mov edgeDy, ax
    cmp dx, dirtyRectMax
    jbe short edgeMin
    mov dirtyRectMax, dx
edgeMin:
    cmp cx, dirtyRectMin
    jae short edgeSlope
    mov dirtyRectMin, cx
edgeSlope:
    cmp ax, bx
    jae short edgeSteep
    mov di, _lineY1
    shl di, 1
    mov ax, _lineX1
    mov dx, edgeDx
    mov cx, dx
    mov bx, cx
    inc bx
    shr bx, 1
    neg bx
    mov si, edgeDy
    jmp short flatRow
    nop
flatNextRow:
    cmp ax, dirtyMaxBuf[di]
    jbe short flatMaxDone
    mov dirtyMaxBuf[di], ax
flatMaxDone:
    inc ax
    sub bx, dx
    add di, bp
flatRow:
    cmp ax, dirtyMinBuf[di]
    jae short flatStep
    mov dirtyMinBuf[di], ax
flatStep:
    dec cx
    js short flatEnd
    add bx, si
    jns short flatNextRow
    inc ax
    jmp short flatStep
flatEnd:
    cmp ax, dirtyMaxBuf[di]
    jbe short flatDone
    mov dirtyMaxBuf[di], ax
flatDone:
    ret
edgeSteep:
    mov di, _lineY1
    shl di, 1
    mov ax, _lineX1
    mov dx, edgeDy
    mov cx, dx
    mov bx, cx
    inc bx
    shr bx, 1
    neg bx
    mov si, edgeDx
steepRow:
    cmp ax, dirtyMinBuf[di]
    jae short steepMinDone
    mov dirtyMinBuf[di], ax
steepMinDone:
    cmp ax, dirtyMaxBuf[di]
    jbe short steepMaxDone
    mov dirtyMaxBuf[di], ax
steepMaxDone:
    dec cx
    js short steepDone
    add di, bp
    add bx, si
    js short steepRow
    sub bx, dx
    inc ax
    jmp short steepRow
steepDone:
    ret
addEdge endp

_drawLineFar proc far
    call clipAndDrawLine
    ret
_drawLineFar endp

_drawClipLine proc near
    push bp
    push si
    push di
    push es
    call clipAndDrawLine
    pop es
    pop di
    pop si
    pop bp
    ret
_drawClipLine endp

clipAndDrawLine proc near
    sub ax, ax
    mov es, ax
    push word ptr es:0
    ; BUGFIX: this only replaces the offset in the vector of int 0, so an overflow
    ; jumps to this offset in whatever segment the old handler is in
    lea ax, clipDivideOverflow
    mov es:0, ax
    push ds
    pop es
    jmp short cadl_start
    nop
cadl_drawLine:
    sub ax, ax
    mov es, ax
    pop word ptr es:0
    push ds
    pop es
    mov ax, _lineX1
    mov bx, _lineY1
    mov cx, _lineX2
    mov dx, _lineY2
    call far ptr _gfx_drawLine
    clc
    ret
cadl_clipped:
    sub ax, ax
    mov es, ax
    pop word ptr es:0
    push ds
    pop es
    stc
    ret
cadl_dxOverflow:
    cmc
    rcr dx, 1
    mov clipDx, dx
    sar dx, 1
    mov clipDxHalf, dx
    mov dx, di
    sub dx, bp
    jno short cadl_storeDy
    cmc
    rcr dx, 1
    jmp short cadl_dyReady
    nop
cadl_storeDy:
    sar dx, 1
    jmp short cadl_dyReady
    nop
cadl_bothOverflow:
    cmc
    rcr dx, 1
    sar clipDx, 1
    sar clipDxHalf, 1
    jmp short cadl_dyReady
    nop
cadl_start:
    mov cx, _lineX1
    mov dx, _lineY1
    mov si, _lineX2
    mov di, _lineY2
    mov bx, cx
    mov bp, dx
    call computeOutcode
    mov clipOutcode, al
    mov bx, si
    mov bp, di
    call computeOutcode
    jnz short cadl_testBoth
    cmp clipOutcode, 0
    jnz short cadl_swap
    jmp cadl_drawLine
cadl_swap:
    xchg cx, si
    xchg dx, di
    xchg al, clipOutcode
    mov _lineX1, cx
    mov _lineY1, dx
cadl_testBoth:
    test clipOutcode, al
    jnz short cadl_clipped
    mov bp, dx
    mov dx, si
    sub dx, cx
    jo short cadl_dxOverflow
    mov clipDx, dx
    sar dx, 1
    mov clipDxHalf, dx
    mov dx, di
    sub dx, bp
    jo short cadl_bothOverflow
cadl_dyReady:
    mov clipDy, dx
    sar dx, 1
    mov clipDyHalf, dx
cadl_clipLoop:
    test al, 9
    jz short cadl_clipY
    sub bx, bx
    or si, si
    js short cadl_gotX
    mov bx, _clipMaxX
cadl_gotX:
    mov ax, bx
    sub ax, cx
    imul clipDy
    push bx
    mov bx, dx
    idiv clipDx
    mov bl, bh
    xor bl, byte ptr clipDx+1
    jns short cadl_noNegX
    neg dx
    dec ax
cadl_noNegX:
    sub dx, clipDxHalf
    xor dh, bh
    js short cadl_skipIncX
    inc ax
cadl_skipIncX:
    pop bx
    add ax, bp
    js short cadl_zeroBx
    cmp ax, _clipMaxY
    jle short cadl_storeResult
cadl_clipY:
    mov bx, _clipMaxY
    cmp di, bx
    jg short cadl_doClipY
cadl_zeroBx:
    sub bx, bx
cadl_doClipY:
    mov ax, bx
    sub ax, bp
    imul clipDx
    push bx
    mov bx, dx
clipDivideByDy:
    idiv clipDy
    mov bl, bh
    xor bl, byte ptr clipDy+1
    jns short cadl_noNegY
    neg dx
    dec ax
cadl_noNegY:
    sub dx, clipDyHalf
    xor dh, bh
    js short cadl_skipIncY
    inc ax
cadl_skipIncY:
    pop bx
    add ax, cx
    js short cadl_reject
    cmp ax, _clipMaxX
    jg short cadl_reject
    xchg ax, bx
cadl_storeResult:
    cmp clipOutcode, 0
    jnz short cadl_storeFirst
    mov _lineY2, ax
    mov _lineX2, bx
    jmp cadl_drawLine
cadl_reject:
    jmp cadl_clipped
cadl_storeFirst:
    mov _lineY1, ax
    mov _lineX1, bx
    xchg cx, si
    xchg bp, di
    mov al, clipOutcode
    mov clipOutcode, 0
    jmp cadl_clipLoop
clipAndDrawLine endp

computeOutcode proc near
    mov al, 0Fh
    or bx, bx
    js short co_skipRight
    and al, 0F7h
co_skipRight:
    cmp bx, _clipMaxX
    jg short co_skipLeft
    and al, 0FEh
co_skipLeft:
    or bp, bp
    js short co_skipBottom
    and al, 0FBh
co_skipBottom:
    cmp bp, _clipMaxY
    jg short co_skipTop
    and al, 0FDh
co_skipTop:
    or al, al
    ret
computeOutcode endp

; Divide overflow while clipping: return 7F00h with the sign of the result, and
; skip the idiv, which is 4 bytes long
clipDivideOverflow proc far
    push bp
    mov bp, sp
    cmp word ptr [bp+2], offset clipDivideByDy
    mov ax, clipDy
    je short overflowSign
    mov ax, clipDx
overflowSign:
    xor dx, ax
    mov ax, 7F00h
    jns short overflowReturn
    neg ax
overflowReturn:
    add word ptr [bp+2], 4
    sub dx, dx
    pop bp
    iret
clipDivideOverflow endp

_TEXT ends

END
