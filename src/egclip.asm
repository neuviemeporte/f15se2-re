; egclip.asm - polygons, projection of vertices, and clipping of the edges of models
;
; A vertex just in front of the viewer lands far outside of the window, so the
; edges of models are clipped with 32-bit coordinates. That is done by bisection:
; halve the line until the middle is on the border of the window. It takes only
; additions and shifts, as the 8086 has no division for numbers of that size.
; Everything else is clipped by clipToWindow in egraster.asm.
.MODEL large

EXTRN _clipMaxX:word
EXTRN _clipMaxY:word
EXTRN _dirtyRectMaxY:word
EXTRN _dirtyRectMinY:word
EXTRN _extraScaleShift:byte
EXTRN _halfScaleRender:byte
EXTRN _lineX1:word
EXTRN _lineX2:word
EXTRN _lineY1:word
EXTRN _lineY2:word
EXTRN _viewCenterX:word
EXTRN _viewCenterY:word
EXTRN _gfx_dirtyRect:far
EXTRN _gfx_nop22:far
EXTRN _gfx_setDrawColor:far
EXTRN spanMinX:byte
EXTRN vtxCamX:word
EXTRN vtxCamY:word
EXTRN vtxDepth:word
EXTRN vtxScreenX:word
EXTRN vtxScreenY:word
EXTRN resetScanlineSpansImpl:near
EXTRN clipAndRasterizeEdgeImpl:near

PUBLIC limitToWindow
PUBLIC windowOutcode32
PUBLIC findInsidePoint
PUBLIC clipLineSegment
PUBLIC clipBothEnds
PUBLIC findBorderCrossing
PUBLIC pointOnBorder32
PUBLIC windowOutcode16
PUBLIC fillPolygon
PUBLIC installDivZeroHandler
PUBLIC restoreDivZeroVector
PUBLIC pointOnBorder16
PUBLIC projectVertexToScreen
PUBLIC hideEdge
PUBLIC clipSecondEnd
PUBLIC clipFirstEnd
PUBLIC _limitToWindow
PUBLIC _windowOutcode32
PUBLIC _findInsidePoint
PUBLIC _clipLineSegment
PUBLIC _clipBothEnds
PUBLIC _findBorderCrossing
PUBLIC _pointOnBorder32
PUBLIC _windowOutcode16
PUBLIC _fillPolygon
PUBLIC _installDivZeroHandler
PUBLIC _restoreDivZeroVector
PUBLIC _pointOnBorder16
PUBLIC _projectVertexToScreen
PUBLIC _hideEdge
PUBLIC _clipSecondEnd
PUBLIC _clipFirstEnd
PUBLIC _savedDivZeroVecOff
PUBLIC _savedDivZeroVecSeg
PUBLIC _clipP1XLo
PUBLIC _clipP1XHi
PUBLIC _clipP1YLo
PUBLIC _clipP1YHi
PUBLIC _clipP2XLo
PUBLIC _clipP2XHi
PUBLIC _clipP2YLo
PUBLIC _clipP2YHi
PUBLIC _clipToXLo
PUBLIC _clipToXHi
PUBLIC _clipToYLo
PUBLIC _clipToYHi
PUBLIC _clipOutcode1
PUBLIC _clipOutcode2
PUBLIC _clipUse32Bit
PUBLIC _clipFromXLo
PUBLIC _clipFromXHi
PUBLIC _clipFromYLo
PUBLIC _clipFromYHi
PUBLIC _clipInsideXLo
PUBLIC _clipInsideXHi
PUBLIC _clipInsideYLo
PUBLIC _clipInsideYHi

.DATA

_savedDivZeroVecOff dw 0
_savedDivZeroVecSeg dw 0
    dw 0 ; not used
; The ends of the edge
_clipP1XLo dw 0
_clipP1XHi dw 0
_clipP1YLo dw 0
_clipP1YHi dw 0
_clipP2XLo dw 0
_clipP2XHi dw 0
_clipP2YLo dw 0
_clipP2YHi dw 0
; The part of the edge that is left to search goes from clipFrom to clipTo
_clipToXLo dw 0
_clipToXHi dw 0
_clipToYLo dw 0
_clipToYHi dw 0
; The sides of the window that the ends are outside of
_clipOutcode1 db 0
_clipOutcode2 db 0
_clipUse32Bit db 0 ; not 0 if an end is too far away to add two coordinates in 16 bits
_clipFromXLo dw 0
_clipFromXHi dw 0
_clipFromYLo dw 0
_clipFromYHi dw 0
; A point of the edge inside the window, when both ends are outside
_clipInsideXLo dw 0
_clipInsideXHi dw 0
_clipInsideYLo dw 0
_clipInsideYHi dw 0

; Outcodes: the sides of the window that a point is outside of
OUT_RIGHT equ 1
OUT_BOTTOM equ 2
OUT_TOP equ 4
OUT_LEFT equ 8

; An edge of a model. The ends start out in 32 bits. After clipping the low words
; are the part inside the window, and the high words of an end that was outside
; are its place before that, limited to the window.
EDGE_X1 equ 0
EDGE_OUTSIDE_X1 equ 2
EDGE_Y1 equ 4
EDGE_OUTSIDE_Y1 equ 6
EDGE_X2 equ 8
EDGE_OUTSIDE_X2 equ 0Ah
EDGE_Y2 equ 0Ch
EDGE_OUTSIDE_Y2 equ 0Eh
EDGE_FLAGS equ 18h

EDGE_HIDDEN equ 80h ; no part is inside the window
EDGE_SIDE1 equ 20h ; the first end was clipped to another row
EDGE_SIDE2 equ 10h ; the second end was

STEPS_32 equ 32 ; how often to halve before giving up
STEPS_16 equ 16

BEHIND_VIEWER equ 8000h ; both words of the screen position

seg001 segment word public 'CODE'
    assume cs:seg001

; void far fillPolygon(int fillColor, int pointCount, int *points, int edgeColor)
; Fill a polygon with edgeColor. fillColor is not used. The points are x and y.
;
; Clipping changes lineX1 to lineY2, so the points are kept on the stack: the
; first one until the last edge, the end of each edge as the start of the next.
fillPolygon proc far
    PUSH BP
    MOV BP,SP
    PUSH ES
    PUSH DS
    PUSH SI
    PUSH DI
    MOV AH,[BP+0Ch]
    call far ptr _gfx_setDrawColor
    CALL resetScanlineSpansImpl
    MOV SI,[BP+0Ah]
    MOV CX,[BP+8h]
    DEC CX
    LODSW
    MOV [_lineX1],AX
    PUSH AX
    LODSW
    MOV [_lineY1],AX
    PUSH AX

nextPoint:
    PUSH CX
    LODSW
    MOV [_lineX2],AX
    PUSH AX
    LODSW
    MOV [_lineY2],AX
    PUSH AX
    PUSH SI
    CALL clipAndRasterizeEdgeImpl
    POP SI
    POP WORD PTR [_lineY1]
    POP WORD PTR [_lineX1]
    POP CX
    LOOP short nextPoint

; Back to the first point
    POP WORD PTR [_lineY2]
    POP WORD PTR [_lineX2]
    CALL clipAndRasterizeEdgeImpl

    MOV AX,[_dirtyRectMinY]
    MOV CX,[_dirtyRectMaxY]
    MOV BX,offset spanMinX
    call far ptr _gfx_dirtyRect
    call far ptr _gfx_nop22
    POP DI
    POP SI
    POP DS
    POP ES
    POP BP
    RETF
fillPolygon endp

    db 0                        ; padding

; projectVertexToScreen for C, with the number of the vertex on the stack. Not used.
projectVertexToScreenThunk proc near
    MOV BX,SP
    PUSH SI
    PUSH DI
    MOV BX,SS:[BX+2]
    SHL BX,1
    SHL BX,1
    CALL projectVertexToScreen
    POP DI
    POP SI
    RET
projectVertexToScreenThunk endp

; Perspective projection of a vertex:
;   vtxScreenX = viewCenterX + (vtxCamX / 256) / depth
;   vtxScreenY = viewCenterY - (vtxCamY / 256) * 3/4 / depth
; where depth is the high word of vtxDepth, scaled for the zoom. Rows go down
; while Y goes up, and pixels are taller than wide, hence the -3/4.
;
; In:   BX      the number of the vertex * 4, as all of these have 32 bits
; Out:  vtxScreenX and vtxScreenY, or BEHIND_VIEWER
; Uses: AX CX DX SI DI
;
; A quotient that doesn't fit in 16 bits ends up in divZeroStub.
projectVertexToScreen proc near
    MOV CX,[BX+offset vtxDepth+2]
    CMP BYTE PTR [_halfScaleRender],0h
    JZ short checkExtraScale
    SHL CX,1
checkExtraScale:
    CMP BYTE PTR [_extraScaleShift],0h
    JZ short checkDepth
    XCHG DX,CX
    MOV CL,[_extraScaleShift]
    SAR DX,CL
    XCHG DX,CX
checkDepth:
    OR CX,CX
    JNG short behindViewer

; Reading from the second byte on divides by 256
    MOV DX,[BX+offset vtxCamX+1h]
    MOV AL,[BX+offset vtxCamX+2+1h]
    CBW
    XCHG AX,DX
    IDIV CX
    CWD
    OR AX,AX                    ; filler, see divZeroStub
    ADD AX,[_viewCenterX]
    ADC DX,0
    MOV [BX+offset vtxScreenX+2h],DX
    MOV [BX+offset vtxScreenX],AX

    MOV DX,[BX+offset vtxCamY+1h]
    MOV AL,[BX+offset vtxCamY+2+1h]
    CBW
    XCHG AX,DX
    MOV SI,DX                   ; y / 4 - y = -3/4 * y
    MOV DI,AX
    SAR DX,1
    RCR AX,1
    SAR DX,1
    RCR AX,1
    SUB AX,DI
    SBB DX,SI
    IDIV CX
    CWD
    OR AX,AX                    ; filler, see divZeroStub
    ADD AX,[_viewCenterY]
    ADC DX,0
    MOV [BX+offset vtxScreenY+2h],DX
    MOV [BX+offset vtxScreenY],AX
    RET

behindViewer:
    MOV AX,BEHIND_VIEWER
    MOV [BX+offset vtxScreenX],AX
    MOV [BX+offset vtxScreenX+2h],AX
    MOV [BX+offset vtxScreenY],AX
    MOV [BX+offset vtxScreenY+2h],AX
    RET
projectVertexToScreen endp

; Handler for the divide error interrupt, while installDivZeroHandler has it
; installed. It is for the two divisions in projectVertexToScreen, when the
; vertex is so near that the quotient has more than 16 bits. This divides
; DX:AX / 256 instead, and returns that quotient * 256 in DX:AX.
;
; From the 286 on, the return address is that of the IDIV, and adding 3 skips the
; IDIV and the CWD. On an 8086 it is the instruction after the IDIV, and adding 3
; skips the CWD and the filler.
divZeroStub:
    PUSH BP
    MOV BP,SP
    ADD WORD PTR [BP+2],3
    MOV AL,AH
    MOV AH,DL
    MOV DL,DH
    IDIV CX
    CWD
    MOV DL,AH
    MOV AH,AL
    SUB AL,AL
    POP BP
    IRET

; Point the divide error interrupt, vector 0, at divZeroStub. Uses AX.
installDivZeroHandler proc near
    PUSH ES
    SUB AX,AX
    MOV ES,AX
    MOV AX,[ES:0h]
    MOV [_savedDivZeroVecOff],AX
    LEA AX,[divZeroStub]
    MOV [ES:0h],AX
    MOV AX,[ES:2h]
    MOV [_savedDivZeroVecSeg],AX
    MOV AX,SEG divZeroStub
    MOV [ES:2h],AX
    POP ES
    RET
installDivZeroHandler endp

; Undo installDivZeroHandler. Uses AX.
restoreDivZeroVector proc near
    PUSH ES
    SUB AX,AX
    MOV ES,AX
    MOV AX,[_savedDivZeroVecOff]
    MOV [ES:0h],AX
    MOV AX,[_savedDivZeroVecSeg]
    MOV [ES:2h],AX
    POP ES
    RET
restoreDivZeroVector endp

; clipLineSegment for C, with the address of the edge as the second argument. Not used.
clipLineSegmentThunk proc near
    PUSH BP
    MOV BP,SP
    PUSH SI
    PUSH DI
    PUSH ES
    MOV DI,[BP+6h]
    CALL clipLineSegment
    POP ES
    POP DI
    POP SI
    POP BP
    RET
clipLineSegmentThunk endp

; Clip an edge of a model to the window.
;
; In:   DI      the edge, with its ends in 32 bits
; Out:  the edge as described at EDGE_X1, with EDGE_HIDDEN, EDGE_SIDE1 and
;       EDGE_SIDE2 added to its flags where they apply
; Uses: AX BX CX DX BP SI ES
;
; From here on, a point in registers has its x in CX:BX and its y in DX:SI, or in
; BX and SI when 16 bits are enough.
clipLineSegment proc near

; Nothing to do if all four fit in 16 bits and are inside the window. As unsigned
; numbers, those below 0 are above the limit too.
    MOV AX,[DI+EDGE_X1]
    MOV CX,[DI+EDGE_X1+2]
    CWD
    CMP DX,CX
    JNZ short clipEnds
    MOV SI,AX
    MOV AX,[DI+EDGE_Y1]
    MOV CX,[DI+EDGE_Y1+2]
    CWD
    CMP DX,CX
    JNZ short clipEnds
    MOV CX,AX
    MOV AX,[DI+EDGE_X2]
    MOV BX,[DI+EDGE_X2+2]
    CWD
    CMP DX,BX
    JNZ short clipEnds
    MOV BP,AX
    MOV AX,[DI+EDGE_Y2]
    MOV BX,[DI+EDGE_Y2+2]
    CWD
    CMP DX,BX
    JNZ short clipEnds
    MOV DX,AX
    MOV AX,[_clipMaxX]
    CMP SI,AX
    JA short clipEnds
    CMP BP,AX
    JA short clipEnds
    MOV AX,[_clipMaxY]
    CMP CX,AX
    JA short clipEnds
    CMP DX,AX
    JA short clipEnds
    RET

clipEnds:
    SUB AL,AL
    MOV [_clipUse32Bit],AL

    MOV BX,[DI+EDGE_X1]
    MOV [_clipP1XLo],BX
    MOV CX,[DI+EDGE_X1+2]
    MOV [_clipP1XHi],CX
    MOV SI,[DI+EDGE_Y1]
    MOV [_clipP1YLo],SI
    MOV DX,[DI+EDGE_Y1+2]
    MOV [_clipP1YHi],DX
    CALL windowOutcode32
    MOV [_clipOutcode1],AL
    JZ short checkSecondEnd
    CALL limitToWindow
    MOV [DI+EDGE_OUTSIDE_X1],AX
    MOV [DI+EDGE_OUTSIDE_Y1],BP

checkSecondEnd:
    MOV BX,[DI+EDGE_X2]
    MOV [_clipP2XLo],BX
    MOV CX,[DI+EDGE_X2+2]
    MOV [_clipP2XHi],CX
    MOV SI,[DI+EDGE_Y2]
    MOV [_clipP2YLo],SI
    MOV DX,[DI+EDGE_Y2+2]
    MOV [_clipP2YHi],DX
    CALL windowOutcode32
    MOV [_clipOutcode2],AL
    JZ short compareOutcodes
    CALL limitToWindow
    MOV [DI+EDGE_OUTSIDE_X2],AX
    MOV [DI+EDGE_OUTSIDE_Y2],BP

; Both ends outside of the same side: no part of the edge is in the window
compareOutcodes:
    MOV AH,[_clipOutcode1]
    MOV AL,[_clipOutcode2]
    OR AH,AL
    TEST [_clipOutcode1],AL
    JNZ short edgeOutside

    OR AL,AL
    JZ short secondInside
    MOV AL,[_clipOutcode1]
    OR AL,AL
    JZ short firstInside
    CALL clipBothEnds
    RET
secondInside:
    CALL clipFirstEnd
    RET
firstInside:
    MOV BX,[_clipP1XLo]
    MOV CX,[_clipP1XHi]
    MOV SI,[_clipP1YLo]
    MOV DX,[_clipP1YHi]
    CALL clipSecondEnd
    RET
edgeOutside:
    CALL hideEdge
    RET
clipLineSegment endp

; Clip an edge with both ends outside. That needs a point in between that is
; inside, if there is one.
;
; In:   DI      the edge
;       clipP1, clipP2 and their outcodes
; Uses: AX BX CX DX BP SI ES
clipBothEnds proc near
    MOV AX,[_clipP1XLo]
    MOV [_clipToXLo],AX
    MOV AX,[_clipP1XHi]
    MOV [_clipToXHi],AX
    MOV AX,[_clipP1YLo]
    MOV [_clipToYLo],AX
    MOV AX,[_clipP1YHi]
    MOV [_clipToYHi],AX
    MOV BX,[_clipP2XLo]
    MOV CX,[_clipP2XHi]
    MOV SI,[_clipP2YLo]
    MOV DX,[_clipP2YHi]
    CALL findInsidePoint
    JZ short clipToInside
    MOV DX,[DI+EDGE_OUTSIDE_Y2]
    MOV [DI+EDGE_Y1],DX
    CALL hideEdge
    RET

clipToInside:
    MOV [_clipInsideXLo],BX
    MOV [_clipInsideXHi],CX
    MOV [_clipInsideYLo],SI
    MOV [_clipInsideYHi],DX
    CALL clipFirstEnd
    MOV BX,[_clipInsideXLo]
    MOV CX,[_clipInsideXHi]
    MOV SI,[_clipInsideYLo]
    MOV DX,[_clipInsideYHi]
    CALL clipSecondEnd
    RET
clipBothEnds endp

; Move the first end of the edge to the border of the window.
;
; In:   DI      the edge
;       CX:BX DX:SI  a point of the edge that is inside
; Uses: AX BX CX DX BP SI ES
clipFirstEnd proc near
    MOV [_clipToXLo],BX
    MOV [_clipToXHi],CX
    MOV [_clipToYLo],SI
    MOV [_clipToYHi],DX
    MOV BX,[_clipP1XLo]
    MOV CX,[_clipP1XHi]
    MOV SI,[_clipP1YLo]
    MOV DX,[_clipP1YHi]
    CALL findBorderCrossing
    MOV [DI+EDGE_X1],BX
    MOV [DI+EDGE_Y1],SI
    MOV AX,[DI+EDGE_Y1]
    CMP AX,[DI+EDGE_OUTSIDE_Y1]
    JZ short firstEndDone
    OR BYTE PTR [DI+EDGE_FLAGS],EDGE_SIDE1
firstEndDone:
    RET
clipFirstEnd endp

; The same for the second end
clipSecondEnd proc near
    MOV [_clipToXLo],BX
    MOV [_clipToXHi],CX
    MOV [_clipToYLo],SI
    MOV [_clipToYHi],DX
    MOV BX,[_clipP2XLo]
    MOV CX,[_clipP2XHi]
    MOV SI,[_clipP2YLo]
    MOV DX,[_clipP2YHi]
    CALL findBorderCrossing
    MOV [DI+EDGE_X2],BX
    MOV [DI+EDGE_Y2],SI
    MOV AX,[DI+EDGE_Y2]
    CMP AX,[DI+EDGE_OUTSIDE_Y2]
    JZ short secondEndDone
    OR BYTE PTR [DI+EDGE_FLAGS],EDGE_SIDE2
secondEndDone:
    RET
clipSecondEnd endp

; An edge with no part inside the window. To the left or right of the window it
; still bounds the polygon, so its rows are kept, on that side of the window.
;
; In:   DI      the edge
;       AL      an outcode for all of it
; Uses: AX CX DX
hideEdge proc near
    MOV CL,[DI+EDGE_FLAGS]
    OR CL,EDGE_HIDDEN
    MOV DX,[DI+EDGE_OUTSIDE_Y2]
    MOV [DI+EDGE_Y1],DX
    TEST AL,OUT_LEFT or OUT_RIGHT
    JZ short setHidden

    MOV DX,0h
    TEST AL,OUT_LEFT
    JNZ short setHiddenSide
    MOV DX,[_clipMaxX]
setHiddenSide:
    MOV [DI+EDGE_X1],DX
    MOV AX,[DI+EDGE_Y1]
    CMP AX,[DI+EDGE_OUTSIDE_Y1]
    JZ short setHidden
    OR CL,EDGE_SIDE1
setHidden:
    MOV [DI+EDGE_FLAGS],CL
    RET
hideEdge endp

; Is a point on the border of the window? In 32 bits.
;
; In:   CX:BX DX:SI  the point
; Out:  NZ if it is
; Uses: AX
pointOnBorder32 proc near
    OR CX,CX
    JNZ short checkRowBorder32
    CMP BX,0
    JZ short columnOnBorder32
    CMP BX,[_clipMaxX]
    JZ short columnOnBorder32
checkRowBorder32:
    OR DX,DX
    JNZ short notOnBorder32
    CMP SI,0
    JZ short rowOnBorder32
    CMP SI,[_clipMaxY]
    JZ short rowOnBorder32
notOnBorder32:
    SUB AX,AX
    RET

; On the line of the left or right side, but is it between the top and bottom?
columnOnBorder32:
    SUB AX,AX
    OR DX,DX
    JS short columnChecked32
    JNZ short columnChecked32
    CMP SI,0
    JC short columnChecked32
    CMP SI,[_clipMaxY]
    JA short columnChecked32
    INC AX
columnChecked32:
    OR AX,AX
    RET

rowOnBorder32:
    SUB AX,AX
    OR CX,CX
    JS short rowChecked32
    JNZ short rowChecked32
    CMP BX,0
    JC short rowChecked32
    CMP BX,[_clipMaxX]
    JA short rowChecked32
    INC AX
rowChecked32:
    OR AX,AX
    RET
pointOnBorder32 endp

; Which sides of the window is a point outside of? In 32 bits.
;
; In:   CX:BX DX:SI  the point
; Out:  AL      the outcode, and Z if it is inside
;
; This starts with left and top set. Each XOR replaces a side by the opposite one,
; or clears that one again.
windowOutcode32 proc near
    MOV AL,OUT_LEFT or OUT_TOP
    OR CX,CX
    JS short checkRow32
    JNZ short notLeft32
    CMP BX,0
    JC short checkRow32
notLeft32:
    XOR AL,OUT_LEFT or OUT_RIGHT
    OR CX,CX
    JNZ short checkRow32
    CMP BX,[_clipMaxX]
    JA short checkRow32
    XOR AL,OUT_RIGHT

checkRow32:
    OR DX,DX
    JS short outcodeDone32
    JNZ short notAbove32
    CMP SI,0
    JC short outcodeDone32
notAbove32:
    XOR AL,OUT_TOP or OUT_BOTTOM
    OR DX,DX
    JNZ short outcodeDone32
    CMP SI,[_clipMaxY]
    JA short outcodeDone32
    XOR AL,OUT_BOTTOM
outcodeDone32:
    OR AL,AL
    RET
windowOutcode32 endp

; Move a point to the nearest place in the window, and check if it is so far away
; that the bisection has to use 32 bits.
;
; In:   CX:BX DX:SI  the point
;       AL      its outcode
; Out:  AX BP   x and y
;       clipUse32Bit is set if x or y is outside of -4000h to 3FFFh
limitToWindow proc near
    MOV AH,1h
    MOV BP,CX                   ; the high word has to be 0 or -1
    INC BP
    CMP BP,1
    JA short setUse32Bit
    MOV BP,CX                   ; and the top two bits of the low word equal to it
    SAR BP,1
    XOR BP,BX
    AND BP,0C000h
    JNZ short setUse32Bit
    MOV BP,DX
    INC BP
    CMP BP,1
    JA short setUse32Bit
    MOV BP,DX
    SAR BP,1
    XOR BP,SI
    AND BP,0C000h
    JNZ short setUse32Bit
    SUB AH,AH
setUse32Bit:
    OR [_clipUse32Bit],AH

    MOV BP,SI
    TEST AL,OUT_TOP
    JZ short limitBottom
    MOV BP,0h
limitBottom:
    TEST AL,OUT_BOTTOM
    JZ short limitLeft
    MOV BP,[_clipMaxY]
limitLeft:
    TEST AL,OUT_LEFT
    JZ short limitRight
    MOV AX,0h
    RET
limitRight:
    TEST AL,OUT_RIGHT
    JZ short keepColumn
    MOV AX,[_clipMaxX]
    RET
keepColumn:
    MOV AX,BX
    RET
limitToWindow endp

; Find where a line crosses the border of the window, by bisection.
;
; In:   CX:BX DX:SI  a point that is outside
;       clipTo  one that is inside
; Out:  BX SI   the crossing, or the last point inside if it isn't hit exactly
; Uses: AX CX DX BP ES
findBorderCrossing proc near
    MOV AL,[_clipUse32Bit]
    OR AL,AL
    JNZ short findCrossing32
    JMP near ptr findCrossing16

findCrossing32:
    MOV BP,STEPS_32
crossingFromMiddle32:
    MOV [_clipFromXLo],BX
    MOV [_clipFromXHi],CX
    MOV [_clipFromYLo],SI
    MOV [_clipFromYHi],DX
crossingHalve32:
    ADD BX,[_clipToXLo]
    ADC CX,[_clipToXHi]
    SAR CX,1
    RCR BX,1
    ADD SI,[_clipToYLo]
    ADC DX,[_clipToYHi]
    SAR DX,1
    RCR SI,1
    CALL pointOnBorder32
    JNZ short crossingFound32
    DEC BP
    JZ short crossingGiveUp32
    CALL windowOutcode32
    JNZ short crossingFromMiddle32

; The middle is inside: it becomes the new clipTo
    MOV [_clipToXLo],BX
    MOV [_clipToXHi],CX
    MOV [_clipToYLo],SI
    MOV [_clipToYHi],DX
    MOV BX,[_clipFromXLo]
    MOV CX,[_clipFromXHi]
    MOV SI,[_clipFromYLo]
    MOV DX,[_clipFromYHi]
    JMP short crossingHalve32
crossingFound32:
    RET
crossingGiveUp32:
    MOV BX,[_clipToXLo]
    MOV CX,[_clipToXHi]
    MOV SI,[_clipToYLo]
    MOV DX,[_clipToYHi]
    RET
findBorderCrossing endp

; Both ends are outside: find a point of the line that is inside, by bisection.
;
; In:   CX:BX DX:SI  the second end
;       clipTo  the first end
;       clipOutcode1, clipOutcode2
; Out:  Z and the point in CX:BX DX:SI, or only BX SI when it is done in 16 bits
;       NZ if there is none, and the outcode of the last middle in AL
; Uses: BP ES
findInsidePoint proc near
    MOV AL,[_clipUse32Bit]
    OR AL,AL
    JNZ short findInside32
    JMP near ptr findInside16

findInside32:
    MOV BP,STEPS_32
insideFromMiddle32:
    MOV [_clipFromXLo],BX
    MOV [_clipFromXHi],CX
    MOV [_clipFromYLo],SI
    MOV [_clipFromYHi],DX
insideHalve32:
    ADD BX,[_clipToXLo]
    ADC CX,[_clipToXHi]
    SAR CX,1
    RCR BX,1
    ADD SI,[_clipToYLo]
    ADC DX,[_clipToYHi]
    SAR DX,1
    RCR SI,1
    CALL windowOutcode32
    JZ short insideDone32
    DEC BP
    JZ short insideDone32

; The half to go on with is the one with ends that aren't outside of the same side
    TEST [_clipOutcode1],AL
    JZ short insideFromMiddle32
    TEST [_clipOutcode2],AL
    JNZ short insideDone32
    MOV [_clipToXLo],BX
    MOV [_clipToXHi],CX
    MOV [_clipToYLo],SI
    MOV [_clipToYHi],DX
    MOV BX,[_clipFromXLo]
    MOV CX,[_clipFromXHi]
    MOV SI,[_clipFromYLo]
    MOV DX,[_clipFromYHi]
    JMP short insideHalve32
insideDone32:
    OR AL,AL
    RET
findInsidePoint endp

; Is a point on the border of the window? In 16 bits.
;
; In:   BX SI   the point
; Out:  NZ if it is
; Uses: AX
pointOnBorder16 proc near
    CMP BX,0
    JZ short columnOnBorder16
    CMP BX,[_clipMaxX]
    JZ short columnOnBorder16
    CMP SI,0
    JZ short rowOnBorder16
    CMP SI,[_clipMaxY]
    JZ short rowOnBorder16
    SUB AX,AX
    RET

columnOnBorder16:
    SUB AX,AX
    CMP SI,0
    JL short columnChecked16
    CMP SI,[_clipMaxY]
    JG short columnChecked16
    INC AX
columnChecked16:
    OR AX,AX
    RET

rowOnBorder16:
    SUB AX,AX
    CMP BX,0
    JL short rowChecked16
    CMP BX,[_clipMaxX]
    JG short rowChecked16
    INC AX
rowChecked16:
    OR AX,AX
    RET
pointOnBorder16 endp

; Which sides of the window is a point outside of? In 16 bits, see windowOutcode32.
;
; In:   BX SI   the point
; Out:  AL      the outcode, and Z if it is inside
windowOutcode16 proc near
    MOV AL,OUT_LEFT or OUT_TOP
    CMP BX,0
    JL short checkRow16
    XOR AL,OUT_LEFT or OUT_RIGHT
    CMP BX,[_clipMaxX]
    JG short checkRow16
    XOR AL,OUT_RIGHT
checkRow16:
    CMP SI,0
    JL short outcodeDone16
    XOR AL,OUT_TOP or OUT_BOTTOM
    CMP SI,[_clipMaxY]
    JG short outcodeDone16
    XOR AL,OUT_BOTTOM
outcodeDone16:
    OR AL,AL
    RET
windowOutcode16 endp

; The rest of findInsidePoint, in 16 bits. The part left to search goes from DI, ES
; to CX, DX, and the middle is in BX, SI.
findInside16:
    PUSH DI
    MOV CX,[_clipToXLo]
    MOV DX,[_clipToYLo]
    MOV BP,STEPS_16
insideFromMiddle16:
    MOV DI,BX
    MOV ES,SI
insideHalve16:
    ADD BX,CX
    SAR BX,1
    ADD SI,DX
    SAR SI,1
    CALL windowOutcode16
    JZ short insideDone16
    DEC BP
    JZ short insideDone16
    TEST [_clipOutcode1],AL
    JZ short insideFromMiddle16
    TEST [_clipOutcode2],AL
    JNZ short insideDone16
    MOV CX,BX
    MOV DX,SI
    MOV BX,DI
    MOV SI,ES
    JMP short insideHalve16
insideDone16:
    POP DI
    OR AL,AL
    RET

; The rest of findBorderCrossing, in 16 bits, with the same registers
findCrossing16:
    PUSH DI
    MOV CX,[_clipToXLo]
    MOV DX,[_clipToYLo]
    MOV BP,STEPS_16
crossingFromMiddle16:
    MOV DI,BX
    MOV ES,SI
crossingHalve16:
    ADD BX,CX
    SAR BX,1
    ADD SI,DX
    SAR SI,1
    CALL pointOnBorder16
    JNZ short crossingFound16
    DEC BP
    JZ short crossingGiveUp16
    CALL windowOutcode16
    JNZ short crossingFromMiddle16
    MOV CX,BX
    MOV DX,SI
    MOV BX,DI
    MOV SI,ES
    JMP short crossingHalve16
crossingFound16:
    POP DI
    RET
crossingGiveUp16:
    MOV BX,CX
    MOV SI,DX
    POP DI
    RET

seg001 ends

_limitToWindow equ limitToWindow
_windowOutcode32 equ windowOutcode32
_findInsidePoint equ findInsidePoint
_clipLineSegment equ clipLineSegment
_clipBothEnds equ clipBothEnds
_findBorderCrossing equ findBorderCrossing
_pointOnBorder32 equ pointOnBorder32
_windowOutcode16 equ windowOutcode16
_fillPolygon equ fillPolygon
_installDivZeroHandler equ installDivZeroHandler
_restoreDivZeroVector equ restoreDivZeroVector
_pointOnBorder16 equ pointOnBorder16
_projectVertexToScreen equ projectVertexToScreen
_hideEdge equ hideEdge
_clipSecondEnd equ clipSecondEnd
_clipFirstEnd equ clipFirstEnd

end
