; egraster.asm - lines and filled polygons for the 3D view and the HUD
;
; A polygon is filled a row at a time. For each of its edges, the leftmost and
; rightmost column on every row that it crosses go into the spans, spanMinX and
; spanMaxX. Then the overlay fills each row between the two. That works for any
; convex polygon, with the edges in any order.
;
; Lines and edges are clipped to the window, 0, 0 to clipMaxX, clipMaxY, with a
; division for each side that they cross.
;
; start and end have shared/draw2d.asm, which is almost the same.
.MODEL large

EXTRN _gfx_dirtyRect:far
EXTRN _gfx_dirtyRect2:far
EXTRN _gfx_drawLine:far
EXTRN _gfx_setCurPageSeg:far
EXTRN _gfx_getCurPageSeg:far
EXTRN _gfx_nop22:far
EXTRN _gfx_setPage1:far
EXTRN _gfx_setDrawColor:far
PUBLIC fillSpanRect
PUBLIC _fillSpanRect
PUBLIC clipLineFar
PUBLIC _clipLineFar
PUBLIC drawClipLineGlobal
PUBLIC _drawClipLineGlobal
PUBLIC clipToWindow
PUBLIC _clipToWindow
PUBLIC windowOutcode
PUBLIC _windowOutcode
PUBLIC fillScanlineSpans
PUBLIC _fillScanlineSpans
PUBLIC resetScanlineSpans
PUBLIC _resetScanlineSpans
PUBLIC resetScanlineSpansImpl
PUBLIC _resetScanlineSpansImpl
PUBLIC clampScanlineSpan
PUBLIC _clampScanlineSpan
PUBLIC rasterizeEdge
PUBLIC _rasterizeEdge
PUBLIC clipAndRasterizeEdge
PUBLIC _clipAndRasterizeEdge
PUBLIC clipAndRasterizeEdgeImpl
PUBLIC _clipAndRasterizeEdgeImpl

PUBLIC _clipOtherOutcode
PUBLIC _clipDeltaX
PUBLIC _clipDeltaY
PUBLIC _clipHalfDeltaX
PUBLIC _clipHalfDeltaY
PUBLIC _clipMaxX
PUBLIC _clipMaxY
PUBLIC _lineX1
PUBLIC _lineX2
PUBLIC _lineY1
PUBLIC _lineY2
PUBLIC spanMinX
PUBLIC spanMaxX
PUBLIC _rasterDeltaX
PUBLIC _rasterDeltaY
PUBLIC _dirtyRectMinY
PUBLIC _dirtyRectMaxY
PUBLIC _edgeOtherOutcode
PUBLIC _edgeDeltaX
PUBLIC _edgeDeltaY
PUBLIC _edgeHalfDeltaX
PUBLIC _edgeHalfDeltaY

.DATA

    dw 2 dup(0) ; not used
; For clipToWindow
_clipOtherOutcode db 0 ; of the end that is not being clipped
_clipDeltaX dw 0
_clipDeltaY dw 0
_clipHalfDeltaX dw 0
_clipHalfDeltaY dw 0
; The last column and row of the window
_clipMaxX dw 319
_clipMaxY dw 111
    dw 0 ; not used
; The line to draw, or the edge to add to the spans
_lineX1 dw 0
_lineX2 dw 0
_lineY1 dw 0
_lineY2 dw 0
; leftmost and rightmost column to paint, for each of 220 rows. The overlay expects
; them right after each other.
spanMinX dw 220 dup(-1)
spanMaxX dw 220 dup(0)
; For rasterizeEdge
_rasterDeltaX dw 0
_rasterDeltaY dw 0
; First and last row in use. -1 is above all others when it is unsigned.
_dirtyRectMinY dw -1
_dirtyRectMaxY dw 0
    db 0 ; not used
; For clipAndRasterizeEdge, the same as those of clipToWindow
_edgeOtherOutcode db 0
_edgeDeltaX dw 0
_edgeDeltaY dw 0
_edgeHalfDeltaX dw 0
_edgeHalfDeltaY dw 0

; Outcodes: the sides of the window that a point is outside of
OUT_RIGHT equ 1
OUT_BOTTOM equ 2
OUT_TOP equ 4
OUT_LEFT equ 8

DIVIDE_LIMIT equ 7F00h ; the result of a division that doesn't fit in 16 bits

; In a page descriptor, see PageDesc in struct.h
PAGE_COLOR equ 4
PAGE_BG_COLOR equ 6

seg001 segment word public 'CODE'
    assume cs:seg001

; void far fillSpanRect(int *page, int left, int top, int right, int bottom)
; Fill a rectangle with the color of the page. The current page is restored.
fillSpanRect proc far
    PUSH BP
    MOV BP,SP
    PUSH DI
    PUSH SI
    PUSH BP
    PUSH DS
    POP ES
    call far ptr _gfx_getCurPageSeg
    PUSH AX
    MOV BX,[BP+6h]
    MOV AX,[BX]
    call far ptr _gfx_setPage1
    MOV AH,[BX+PAGE_COLOR]
    call far ptr _gfx_setDrawColor
    CALL resetScanlineSpansImpl

    MOV CX,[BP+0Eh]
    MOV SI,[BP+0Ah]
    MOV [_dirtyRectMaxY],CX
    MOV [_dirtyRectMinY],SI
    SUB CX,SI
    INC CX                      ; the number of rows
    LEA DI,[spanMinX]
    SHL SI,1
    ADD DI,SI
    MOV AX,[BP+8h]
    MOV DX,CX
    REP stosw
    MOV CX,DX
    LEA DI,[spanMaxX]
    ADD DI,SI
    MOV AX,[BP+0Ch]
    REP stosw

    MOV BX,offset DGROUP:spanMinX
    MOV AX,[_dirtyRectMinY]
    MOV CX,[_dirtyRectMaxY]
    call far ptr _gfx_dirtyRect2
    call far ptr _gfx_nop22
    POP AX
    call far ptr _gfx_setCurPageSeg
    POP BP
    POP SI
    POP DI
    MOV SP,BP
    POP BP
    RETF
fillSpanRect endp

; The same with the background color of the page. Not used, and it wouldn't work: it
; returns like a near routine, but expects its arguments where a far call puts them.
fillSpanRectAlt:
    PUSH BP
    MOV BP,SP
    PUSH DI
    PUSH SI
    PUSH BP
    PUSH DS
    POP ES
    call far ptr _gfx_getCurPageSeg
    PUSH AX
    MOV BX,[BP+6h]
    MOV AX,[BX]
    call far ptr _gfx_setPage1
    MOV AH,[BX+PAGE_BG_COLOR]
    call far ptr _gfx_setDrawColor
    CALL resetScanlineSpansImpl

    MOV CX,[BP+0Eh]
    MOV SI,[BP+0Ah]
    MOV [_dirtyRectMaxY],CX
    MOV [_dirtyRectMinY],SI
    SUB CX,SI
    INC CX                      ; the number of rows
    LEA DI,[spanMinX]
    SHL SI,1
    ADD DI,SI
    MOV AX,[BP+8h]
    MOV DX,CX
    REP stosw
    MOV CX,DX
    LEA DI,[spanMaxX]
    ADD DI,SI
    MOV AX,[BP+0Ch]
    REP stosw

    MOV BX,offset DGROUP:spanMinX
    MOV AX,[_dirtyRectMinY]
    MOV CX,[_dirtyRectMaxY]
    call far ptr _gfx_dirtyRect2
    call far ptr _gfx_nop22
    POP AX
    call far ptr _gfx_setCurPageSeg
    POP BP
    POP SI
    POP DI
    MOV SP,BP
    POP BP
    retn

; Clip lineX1 to lineY2 to the window, for the code in other segments. This draws
; the line too, see clipToWindow.
clipLineFar proc far
    CALL clipToWindow
    RETF
clipLineFar endp

; void far drawClipLineGlobal(void)
; The same, and it saves the registers that C needs
drawClipLineGlobal proc far
    PUSH BP
    PUSH SI
    PUSH DI
    PUSH ES
    CALL clipToWindow
    POP ES
    POP DI
    POP SI
    POP BP
    RETF
drawClipLineGlobal endp

; Clip a line to the window, and draw what is left of it.
;
; In:   lineX1, lineY1, lineX2, lineY2
; Out:  the same, clipped
;       carry is set if the line is not in the window
; Uses: AX BX CX DX BP SI DI ES
;
; One end is clipped at a time. CX, BP is the end to keep, and SI, DI the one to
; clip, which is outside. AL is its outcode, and clipOtherOutcode that of the end
; to keep. If that one is outside too, they change places for a second round.
;
; While this runs, lineClipDivOverflowStub handles the divide error interrupt. The
; address of the previous handler is on the stack.
clipToWindow proc near
    SUB AX,AX
    MOV ES,AX
    PUSH WORD PTR [ES:0h]
    PUSH WORD PTR [ES:2h]
    LEA AX,[lineClipDivOverflowStub]
    MOV [ES:0h],AX
    MOV WORD PTR [ES:2h],SEG lineClipDivOverflowStub
    PUSH DS
    POP ES
    JMP short clipLineStart
    NOP

drawLine:
    SUB AX,AX
    MOV ES,AX
    POP WORD PTR [ES:2h]
    POP WORD PTR [ES:0h]
    PUSH DS
    POP ES
    MOV AX,[_lineX1]
    MOV BX,[_lineY1]
    MOV CX,[_lineX2]
    MOV DX,[_lineY2]
    call far ptr _gfx_drawLine
    CLC
    RET

lineOutside:
    SUB AX,AX
    MOV ES,AX
    POP WORD PTR [ES:2h]
    POP WORD PTR [ES:0h]
    PUSH DS
    POP ES
    STC
    RET

; A difference that doesn't fit in 16 bits. Only the ratio matters, so both are
; halved. After an overflow the sign is the opposite of the carry flag.
deltaXTooLarge:
    CMC
    RCR DX,1
    MOV [_clipDeltaX],DX
    SAR DX,1
    MOV [_clipHalfDeltaX],DX
    MOV DX,DI
    SUB DX,BP
    JNO short halveDeltaY
    CMC
    RCR DX,1
    JMP short setDeltaY
    NOP
halveDeltaY:
    SAR DX,1
    JMP short setDeltaY
    NOP
deltaYTooLarge:
    CMC
    RCR DX,1
    SAR WORD PTR [_clipDeltaX],1
    SAR WORD PTR [_clipHalfDeltaX],1
    JMP short setDeltaY
    NOP
jumpLineOutside:
    JMP short lineOutside

clipLineStart:
    MOV CX,[_lineX1]
    MOV DX,[_lineY1]
    MOV SI,[_lineX2]
    MOV DI,[_lineY2]
    MOV BX,CX
    MOV BP,DX
    CALL windowOutcode
    MOV [_clipOtherOutcode],AL
    MOV BX,SI
    MOV BP,DI
    CALL windowOutcode
    JNZ short secondIsOutside
    CMP BYTE PTR [_clipOtherOutcode],0h
    JNZ short swapEnds
    JMP near ptr drawLine       ; all of it is inside
swapEnds:
    XCHG CX,SI
    XCHG DX,DI
    XCHG [_clipOtherOutcode],AL
    MOV [_lineX1],CX
    MOV [_lineY1],DX

; Both ends outside of the same side: the line misses the window
secondIsOutside:
    TEST [_clipOtherOutcode],AL
    JNZ short jumpLineOutside

    MOV BP,DX
    MOV DX,SI
    SUB DX,CX
    JO short deltaXTooLarge
    MOV [_clipDeltaX],DX
    SAR DX,1
    MOV [_clipHalfDeltaX],DX
    MOV DX,DI
    SUB DX,BP
    JO short deltaYTooLarge
setDeltaY:
    MOV [_clipDeltaY],DX
    SAR DX,1
    MOV [_clipHalfDeltaY],DX

; Where does it cross the left or right side? With BX for the column of that side:
;   AX = BP + (BX - CX) * deltaY / deltaX
; IDIV rounds towards 0, the rest is to round to the nearest. BH has the sign of
; the product.
clipEnd:
    TEST AL,OUT_LEFT or OUT_RIGHT
    JZ short crossTopOrBottom
    SUB BX,BX
    OR SI,SI
    JS short crossSide
    MOV BX,[_clipMaxX]
crossSide:
    MOV AX,BX
    SUB AX,CX
    IMUL WORD PTR [_clipDeltaY]
    PUSH BX
    MOV BX,DX
    IDIV WORD PTR [_clipDeltaX]
    MOV BL,BH                   ; negative if the result is
    XOR BL, byte ptr [_clipDeltaX + 1]
    JNS short roundRow
    NEG DX
    DEC AX
roundRow:
    SUB DX,[_clipHalfDeltaX]
    XOR DH,BH
    JS short rowRounded
    INC AX
rowRounded:
    POP BX
    ADD AX,BP
    JS short crossTop           ; it passes above the corner
    CMP AX,[_clipMaxY]
    JNG short endClipped

; And where the top or bottom? With BX for the row:
;   AX = CX + (BX - BP) * deltaX / deltaY
crossTopOrBottom:
    MOV BX,[_clipMaxY]
    CMP DI,BX
    JG short crossRow
crossTop:
    SUB BX,BX
crossRow:
    MOV AX,BX
    SUB AX,BP
    IMUL WORD PTR [_clipDeltaX]
    PUSH BX
    MOV BX,DX
divideByDeltaY:
    IDIV WORD PTR [_clipDeltaY]
    MOV BL,BH                   ; negative if the result is
    XOR BL, byte ptr [_clipDeltaY + 1]
    JNS short roundColumn
    NEG DX
    DEC AX
roundColumn:
    SUB DX,[_clipHalfDeltaY]
    XOR DH,BH
    JS short columnRounded
    INC AX
columnRounded:
    POP BX
    ADD AX,CX
    JS short missesCorner
    CMP AX,[_clipMaxX]
    JG short missesCorner
    XCHG AX,BX

; The end is now at BX, AX
endClipped:
    CMP BYTE PTR [_clipOtherOutcode],0h
    JNZ short clipOtherEnd
    MOV [_lineY2],AX
    MOV [_lineX2],BX
    JMP near ptr drawLine
missesCorner:
    JMP near ptr lineOutside

clipOtherEnd:
    MOV [_lineY1],AX
    MOV [_lineX1],BX
    XCHG CX,SI
    XCHG BP,DI
    MOV AL,[_clipOtherOutcode]
    MOV BYTE PTR [_clipOtherOutcode],0h
    JMP near ptr clipEnd
clipToWindow endp

; Which sides of the window is a point outside of?
;
; In:   BX BP   the point
; Out:  AL      the outcode, and Z if it is inside
windowOutcode proc near
    MOV AL,OUT_LEFT or OUT_TOP or OUT_BOTTOM or OUT_RIGHT
    OR BX,BX
    JS short checkRight
    AND AL,not OUT_LEFT and 0FFh
checkRight:
    CMP BX,[_clipMaxX]
    JG short checkTop
    AND AL,not OUT_RIGHT and 0FFh
checkTop:
    OR BP,BP
    JS short checkBottom
    AND AL,not OUT_TOP and 0FFh
checkBottom:
    CMP BP,[_clipMaxY]
    JG short outcodeDone
    AND AL,not OUT_BOTTOM and 0FFh
outcodeDone:
    OR AL,AL
    RET
windowOutcode endp

; Handler for the divide error interrupt in clipToWindow, when a quotient doesn't
; fit in 16 bits: it becomes DIVIDE_LIMIT, or minus that, with a remainder of 0.
; Its sign is that of the dividend, in DX, times that of the divisor.
;
; BUGFIX: on an 8086 the return address is that of the instruction after the IDIV
; and not that of the IDIV itself, so there this takes the wrong divisor, and skips
; 4 bytes that it shouldn't. clipAndRasterizeEdge has a filler for that.
lineClipDivOverflowStub:
    PUSH BP
    MOV BP,SP
    CMP WORD PTR [BP+2],offset divideByDeltaY
    MOV AX,[_clipDeltaY]
    JZ short setLineLimit
    MOV AX,[_clipDeltaX]
setLineLimit:
    XOR DX,AX
    MOV AX,DIVIDE_LIMIT
    JNS short skipLineDivision
    NEG AX
skipLineDivision:
    ADD WORD PTR [BP+2],4       ; the length of the IDIV
    SUB DX,DX
    POP BP
    IRET

; void far fillScanlineSpans(void)
; Fill the rows between spanMinX and spanMaxX with the current color
fillScanlineSpans proc far
    PUSH DI
    PUSH SI
    PUSH BP
    MOV AX,[_dirtyRectMinY]
    MOV CX,[_dirtyRectMaxY]
    MOV BX,offset DGROUP:spanMinX
    call far ptr _gfx_dirtyRect
    POP BP
    POP SI
    POP DI
    RETF
fillScanlineSpans endp

; void far resetScanlineSpans(void)
resetScanlineSpans proc far
    PUSH DI
    CALL resetScanlineSpansImpl
    POP DI
    RETF
resetScanlineSpans endp

; Empty the spans for the next polygon. Only the rows that were in use are cleared.
;
; Uses: AX BX CX DX DI ES
resetScanlineSpansImpl proc near
    MOV DI,[_dirtyRectMinY]
    OR DI,DI
    JS short spansEmpty
    MOV AX,@data
    MOV ES,AX
    MOV CX,[_dirtyRectMaxY]
    INC CX
    SUB CX,DI
    SHL DI,1
    MOV BX,CX
    MOV DX,DI
    ADD DI, offset DGROUP:spanMinX
    MOV AX,0FFFFh
    REP stosw
    MOV [_dirtyRectMinY],AX
    MOV CX,BX
    MOV DI,DX
    ADD DI, offset DGROUP:spanMaxX
    SUB AX,AX
    REP stosw
    MOV [_dirtyRectMaxY],AX
spansEmpty:
    RET
resetScanlineSpansImpl endp

; Extend the spans to the left or right side of the window between two rows, where
; the polygon goes on outside of it.
;
; In:   SI      0 or clipMaxX for the side, nothing happens for any other column
;       DX DI   the rows, in any order
; Uses: AX CX DX DI ES
clampScanlineSpan proc near
    MOV AX,@data
    MOV ES,AX
    MOV CX,DI
    OR SI,SI
    LEA DI,[spanMinX]
    JZ short sortRows
    CMP SI,[_clipMaxX]
    JNZ short sideDone
    LEA DI,[spanMaxX]

; From here DX is the top row and CX the bottom one
sortRows:
    CMP CX,DX
    JNL short limitTop
    XCHG CX,DX
limitTop:
    OR DX,DX
    JNS short limitBottom
    SUB DX,DX
limitBottom:
    CMP CX,[_clipMaxY]
    JNG short extendMaxRow
    MOV CX,[_clipMaxY]

extendMaxRow:
    CMP CX,[_dirtyRectMaxY]
    JNA short extendMinRow
    MOV [_dirtyRectMaxY],CX
extendMinRow:
    CMP DX,[_dirtyRectMinY]
    JNC short setSide
    MOV [_dirtyRectMinY],DX

setSide:
    ADD DI,DX
    ADD DI,DX
    SUB CX,DX
    INC CX
    MOV AX,SI
    REP stosw
sideDone:
    RET
clampScanlineSpan endp

; The same for the side of the window that column BX is outside of, if any
fillOutsideColumn:
    SUB SI,SI
    OR BX,BX
    JS short clampScanlineSpan
    MOV SI,[_clipMaxX]
    CMP BX,SI
    JG short clampScanlineSpan
    RET

; Extend the spans to include a line that is inside the window (Bresenham).
;
; In:   lineX1, lineY1, lineX2, lineY2
; Uses: AX BX CX DX BP SI DI, and it can swap the ends
rasterizeEdge proc near

; Always from left to right
    MOV AX,[_lineX2]
    CMP AX,[_lineX1]
    JNC short setDeltas
    MOV BX,[_lineX1]
    MOV [_lineX2],BX
    MOV [_lineX1],AX
    MOV AX,[_lineY2]
    MOV BX,[_lineY1]
    MOV [_lineY2],BX
    MOV [_lineY1],AX

; BX and AX are the number of columns and rows, BP is the step to the next row,
; CX the top row and DX the bottom one
setDeltas:
    MOV BX,[_lineX2]
    SUB BX,[_lineX1]
    MOV [_rasterDeltaX],BX
    MOV AX,[_lineY2]
    MOV DX,AX
    MOV CX,[_lineY1]
    SUB AX,CX
    MOV BP,2h
    JNS short extendRows
    XCHG CX,DX
    NEG BP
    NEG AX
extendRows:
    MOV [_rasterDeltaY],AX
    CMP DX,[_dirtyRectMaxY]
    JNA short extendTopRow
    MOV [_dirtyRectMaxY],DX
extendTopRow:
    CMP CX,[_dirtyRectMinY]
    JNC short chooseDirection
    MOV [_dirtyRectMinY],CX
chooseDirection:
    CMP AX,BX
    JNC short steepEdge

; More columns than rows: take a step to the right each time, and go to the next
; row when the error, in BX, gets to 0. Only the first and last column of a row
; matter for its span.
;
; AX is the column, DI the offset of the row and CX the number of steps left.
    MOV DI,[_lineY1]
    SHL DI,1
    MOV AX,[_lineX1]
    MOV DX,[_rasterDeltaX]
    MOV CX,DX
    MOV BX,CX                   ; the error starts at half a step
    INC BX
    SHR BX,1
    NEG BX
    MOV SI,[_rasterDeltaY]
    JMP short firstOfRow
    NOP

lastOfRow:
    CMP AX,[DI+offset DGROUP:spanMaxX]
    JNA short toNextRow
    MOV [DI+offset DGROUP:spanMaxX],AX
toNextRow:
    INC AX
    SUB BX,DX
    ADD DI,BP
firstOfRow:
    CMP AX,[DI+offset DGROUP:spanMinX]
    JNC short nextColumn
    MOV [DI+offset DGROUP:spanMinX],AX
nextColumn:
    DEC CX
    JS short endOfEdge
    ADD BX,SI
    JNS short lastOfRow
    INC AX
    JMP short nextColumn

endOfEdge:
    CMP AX,[DI+offset DGROUP:spanMaxX]
    JNA short shallowDone
    MOV [DI+offset DGROUP:spanMaxX],AX
shallowDone:
    RET

; At least as many rows as columns: go to the next row each time, and take a step
; to the right when the error gets to 0
steepEdge:
    MOV DI,[_lineY1]
    SHL DI,1
    MOV AX,[_lineX1]
    MOV DX,[_rasterDeltaY]
    MOV CX,DX
    MOV BX,CX
    INC BX
    SHR BX,1
    NEG BX
    MOV SI,[_rasterDeltaX]
steepRow:
    CMP AX,[DI+offset DGROUP:spanMinX]
    JNC short steepMax
    MOV [DI+offset DGROUP:spanMinX],AX
steepMax:
    CMP AX,[DI+offset DGROUP:spanMaxX]
    JNA short steepNext
    MOV [DI+offset DGROUP:spanMaxX],AX
steepNext:
    DEC CX
    JS short steepDone
    ADD DI,BP
    ADD BX,SI
    JS short steepRow
    SUB BX,DX
    INC AX
    JMP short steepRow
steepDone:
    RET
rasterizeEdge endp

    db 0                        ; padding

; void far clipAndRasterizeEdge(void)
clipAndRasterizeEdge proc far
    PUSH ES
    PUSH SI
    PUSH DI
    PUSH BP
    CALL clipAndRasterizeEdgeImpl
    POP BP
    POP DI
    POP SI
    POP ES
    RETF
clipAndRasterizeEdge endp

; Clip an edge of a polygon to the window and add it to the spans.
;
; In:   lineX1, lineY1, lineX2, lineY2
; Uses: AX BX CX DX BP SI DI ES, and lineX1 to lineY2
;
; It works like clipToWindow, with the same registers. But the parts to the left
; and right of the window can't just be left out: the polygon goes on to that side
; of the window, so the spans have to as well.
clipAndRasterizeEdgeImpl proc near
    SUB AX,AX
    MOV ES,AX
    PUSH WORD PTR [ES:0h]
    PUSH WORD PTR [ES:2h]
    LEA AX,[clipRasterDivOverflowStub]
    MOV [ES:0h],AX
    MOV WORD PTR [ES:2h],SEG clipRasterDivOverflowStub
    PUSH DS
    POP ES
    JMP short clipEdgeStart
    NOP

edgeOutside:
    SUB AX,AX
    MOV ES,AX
    POP WORD PTR [ES:2h]
    POP WORD PTR [ES:0h]
    PUSH DS
    POP ES
    RET

; Both ends are outside of the same side. Above and below the window there is
; nothing to fill.
sameSide:
    AND AL,[_edgeOtherOutcode]
    TEST AL,OUT_TOP or OUT_BOTTOM
    JNZ short edgeOutside
    MOV BX,CX
    JMP near ptr fillSideOnly
jumpRasterize:
    JMP near ptr rasterizeClipped

; See deltaXTooLarge
deltaXTooLarge2:
    CMC
    RCR DX,1
    MOV [_edgeDeltaX],DX
    SAR DX,1
    MOV [_edgeHalfDeltaX],DX
    MOV DX,DI
    SUB DX,BP
    JNO short halveDeltaY2
    CMC
    RCR DX,1
    JMP short setDeltaY2
    NOP
halveDeltaY2:
    SAR DX,1
    JMP short setDeltaY2
    NOP
deltaYTooLarge2:
    CMC
    RCR DX,1
    SAR WORD PTR [_edgeDeltaX],1
    SAR WORD PTR [_edgeHalfDeltaX],1
    JMP short setDeltaY2
    NOP

clipEdgeStart:
    MOV CX,[_lineX1]
    MOV DX,[_lineY1]
    MOV SI,[_lineX2]
    MOV DI,[_lineY2]
    MOV BX,CX
    MOV BP,DX
    CALL windowOutcode
    MOV [_edgeOtherOutcode],AL
    MOV BX,SI
    MOV BP,DI
    CALL windowOutcode
    JNZ short secondIsOutside2
    CMP BYTE PTR [_edgeOtherOutcode],0h
    JZ short jumpRasterize      ; all of it is inside
    XCHG CX,SI
    XCHG DX,DI
    XCHG [_edgeOtherOutcode],AL
    MOV [_lineX1],CX
    MOV [_lineY1],DX
secondIsOutside2:
    MOV BP,DX
    TEST [_edgeOtherOutcode],AL
    JNZ short sameSide

    MOV DX,SI
    SUB DX,CX
    JO short deltaXTooLarge2
    MOV [_edgeDeltaX],DX
    SAR DX,1
    MOV [_edgeHalfDeltaX],DX
    MOV DX,DI
    SUB DX,BP
    JO short deltaYTooLarge2
setDeltaY2:
    MOV [_edgeDeltaY],DX
    SAR DX,1
    MOV [_edgeHalfDeltaY],DX

; AX = BP + (BX - CX) * deltaY / deltaX, the row where it crosses the side at BX
clipEnd2:
    TEST AL,OUT_LEFT or OUT_RIGHT
    JZ short crossTopOrBottom2
    SUB BX,BX
    OR SI,SI
    JS short crossSide2
    MOV BX,[_clipMaxX]
crossSide2:
    MOV AX,BX
    SUB AX,CX
    IMUL WORD PTR [_edgeDeltaY]
    PUSH BX
    MOV BX,DX
    IDIV WORD PTR [_edgeDeltaX]
    OR AX,AX                    ; filler, see clipRasterDivOverflowStub
    OR AX,AX
    MOV BL,BH                   ; negative if the result is
    XOR BL, byte ptr [_edgeDeltaX + 1]
    JNS short roundRow2
    NEG DX
    DEC AX
roundRow2:
    SUB DX,[_edgeHalfDeltaX]
    XOR DH,BH
    JS short rowRounded2
    INC AX
rowRounded2:
    POP BX
    ADD AX,BP
    JS short crossTop2
    CMP AX,[_clipMaxY]
    JNG short fillClippedPart

; AX = CX + (BX - BP) * deltaX / deltaY, the column where it crosses the row BX
crossTopOrBottom2:
    MOV BX,[_clipMaxY]
    CMP DI,BX
    JG short crossRow2
crossTop2:
    SUB BX,BX
crossRow2:
    MOV AX,BX
    SUB AX,BP
    IMUL WORD PTR [_edgeDeltaX]
    PUSH BX
    MOV BX,DX
divideByDeltaY2:
    IDIV WORD PTR [_edgeDeltaY]
    OR AX,AX                    ; filler, see clipRasterDivOverflowStub
    OR AX,AX
    MOV BL,BH                   ; negative if the result is
    XOR BL, byte ptr [_edgeDeltaY + 1]
    JNS short roundColumn2
    NEG DX
    DEC AX
roundColumn2:
    SUB DX,[_edgeHalfDeltaY]
    XOR DH,BH
    JS short columnRounded2
    INC AX
columnRounded2:
    POP BX
    ADD AX,CX
    XCHG AX,BX
    JS short fillSideOnly
    CMP BX,[_clipMaxX]
    JG short fillSideOnly

; The end is now at BX, AX. If that is on the left or right side of the window,
; fill that side for the rows of the part that was cut off.
fillClippedPart:
    PUSH AX
    PUSH BX
    PUSH CX
    PUSH SI
    PUSH DI
    MOV DX,DI
    MOV DI,AX
    MOV SI,BX
    CALL clampScanlineSpan
    POP DI
    POP SI
    POP CX
    POP BX
    POP AX
    CMP BYTE PTR [_edgeOtherOutcode],0h
    JNZ short clipOtherEnd2
    MOV [_lineY2],AX
    MOV [_lineX2],BX
    JMP short rasterizeClipped
    NOP

; The edge misses the window, and passes it at column BX: only fill that side
fillSideOnly:
    MOV DX,BP
    SUB AX,AX
    MOV ES,AX
    POP WORD PTR [ES:2h]
    POP WORD PTR [ES:0h]
    PUSH DS
    POP ES
    JMP near ptr fillOutsideColumn

clipOtherEnd2:
    MOV [_lineY1],AX
    MOV [_lineX1],BX
    XCHG CX,SI
    XCHG BP,DI
    MOV AL,[_edgeOtherOutcode]
    MOV BYTE PTR [_edgeOtherOutcode],0h
    JMP near ptr clipEnd2

rasterizeClipped:
    SUB AX,AX
    MOV ES,AX
    POP WORD PTR [ES:2h]
    POP WORD PTR [ES:0h]
    PUSH DS
    POP ES
    JMP near ptr rasterizeEdge
clipAndRasterizeEdgeImpl endp

; The same as lineClipDivOverflowStub, for clipAndRasterizeEdge. On an 8086 adding 4
; to the return address skips the filler after the IDIV, which is as long as the
; IDIV, but BUGFIX: the sign of the limit is still wrong there for divideByDeltaY2.
clipRasterDivOverflowStub:
    PUSH BP
    MOV BP,SP
    CMP WORD PTR [BP+2],offset divideByDeltaY2
    MOV AX,[_edgeDeltaY]
    JZ short setEdgeLimit
    MOV AX,[_edgeDeltaX]
setEdgeLimit:
    XOR DX,AX
    MOV AX,DIVIDE_LIMIT
    JNS short skipEdgeDivision
    NEG AX
skipEdgeDivision:
    ADD WORD PTR [BP+2],4
    SUB DX,DX
    POP BP
    IRET

seg001 ends

_fillSpanRect EQU fillSpanRect
_clipLineFar EQU clipLineFar
_drawClipLineGlobal EQU drawClipLineGlobal
_clipToWindow EQU clipToWindow
_windowOutcode EQU windowOutcode
_fillScanlineSpans EQU fillScanlineSpans
_resetScanlineSpans EQU resetScanlineSpans
_resetScanlineSpansImpl EQU resetScanlineSpansImpl
_clampScanlineSpan EQU clampScanlineSpan
_rasterizeEdge EQU rasterizeEdge
_clipAndRasterizeEdge EQU clipAndRasterizeEdge
_clipAndRasterizeEdgeImpl EQU clipAndRasterizeEdgeImpl

end
