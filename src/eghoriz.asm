; eghoriz.asm - the flat horizon, and the drawing order of the planes of a model
;
; A NOP after a short JMP is what MASM leaves behind when it reserves three
; bytes for a forward jump and needs only two.
.MODEL large

EXTRN _clipMaxX:word
EXTRN _clipMaxY:word
EXTRN _graphicsDetails:word
EXTRN _dirtyRectMaxY:word
EXTRN _dirtyRectMinY:word
EXTRN _extraScaleShift:byte
EXTRN _halfScaleRender:byte
EXTRN _lineX1:word
EXTRN _lineX2:word
EXTRN _lineY1:word
EXTRN _lineY2:word
EXTRN _rotCosPitch:word
EXTRN _rotSinRoll:word
EXTRN _rotSinPitch:word
EXTRN _rotCosRoll:word
EXTRN _viewCenterX:word
EXTRN _viewCenterY:word
EXTRN _viewPosZ:word
EXTRN _gfx_dirtyRect:far
EXTRN _gfx_nop22:far
EXTRN _gfx_setDrawColor:far
EXTRN spanMinX:byte
EXTRN clipAndRasterizeEdgeImpl:near
EXTRN resetScanlineSpansImpl:near
EXTRN clipToWindow:near
EXTRN clampScanlineSpan:near

PUBLIC sortModelPlanes
PUBLIC drawFlatHorizon
PUBLIC renderHorizonSky
PUBLIC _sortModelPlanes
PUBLIC _drawFlatHorizon
PUBLIC _renderHorizonSky
PUBLIC _planeHiddenFlags
PUBLIC _horizonCornerX
PUBLIC _horizonNegSinRoll
PUBLIC _horizonSkyColor
PUBLIC _horizonGroundColor
PUBLIC _horizonSideFlag

.DATA

_planeHiddenFlags dw 0 ; address of a byte for each plane, see sortModelPlanes
_horizonCornerX dw 0 ; left or right side of the window, on the side being filled
_horizonNegSinRoll dw 0
_horizonSkyColor db 3
_horizonGroundColor db 6
_horizonSideFlag dw 0 ; 0 while filling the sky, -1 for the ground

DETAIL_HIGH equ 2
MIN_COS_PITCH equ 1F0Bh ; the horizon is out of view when looking up or down further than this
MAX_HORIZON_DIST equ 3FFh

NO_NODE equ 0FFh
; What is left to do for a node of the tree
VISIBLE_START equ 0
VISIBLE_SELF equ 1
HIDDEN_START equ 2
HIDDEN_SELF equ 3
NODE_DONE equ 4

seg001 segment word public 'CODE'
    assume cs:seg001

; sortModelPlanes for C, with (tree, order, hiddenFlags) on the stack. Not used.
sortModelPlanesNear:
    PUSH BP
    MOV BP,SP
    PUSH SI
    PUSH DI
    MOV SI,[BP+4h]
    MOV AX,[BP+6h]
    MOV ES,AX
    MOV DI,[BP+8h]
    MOV BX,[BP+0Ah]
    CALL sortModelPlanes
    POP DI
    POP SI
    POP BP
    RET

; List the planes of a model from back to front.
;
; The planes are the nodes of a binary space partition tree. For each one this
; lists what is on the far side of the plane, the plane, and what is on the near
; side. That is a recursive walk, with the nodes to return to on the stack.
;
; In:   ES:SI   the number of the root node, then two bytes for each node: the
;               node in front of the plane and the one behind it, or NO_NODE
;       BX      a byte for each plane, 0 if it faces the viewer or 0FFh
;       DI      where to put the list
; Out:  the list, with 0FFh at the end
; Uses: AX BX CX DX BP SI DI
;
; CX is the current node, BX twice that, DX what is left to do for it, and BP
; the number of nodes on the stack.
sortModelPlanes proc near
    MOV [_planeHiddenFlags],BX
    SUB BP,BP
    MOV AL,[ES:SI]
    INC SI
    SUB AH,AH
    MOV CX,AX

enterNode:
    MOV BX,[_planeHiddenFlags]
    ADD BX,CX
    MOV AL,[BX]
    MOV BX,CX
    SHL BX,1
    SUB DX,DX                   ; VISIBLE_START
    CMP AL,0FFh
    JNZ short continueNode
    MOV DX,HIDDEN_START

continueNode:
    CMP DX,VISIBLE_START
    JZ short visibleStart
    CMP DX,VISIBLE_SELF
    JZ short visibleSelf
    CMP DX,HIDDEN_START
    JZ short hiddenStart
    CMP DX,HIDDEN_SELF
    JZ short hiddenSelf
    JMP short leaveNode
    NOP

; The plane faces the viewer: behind, plane, in front
visibleStart:
    MOV DX,VISIBLE_SELF
    JMP short visitBehind
    NOP
visibleSelf:
    MOV [DI],CL
    INC DI
    MOV DX,NODE_DONE
    JMP short visitFront
    NOP

; The plane faces away: in front, plane, behind
hiddenStart:
    MOV DX,HIDDEN_SELF
    JMP short visitFront
    NOP
hiddenSelf:
    MOV [DI],CL
    INC DI
    MOV DX,NODE_DONE
    JMP short visitBehind
    NOP

; Back to the node above, or finish at the root
leaveNode:
    SUB BP,1
    JS short endOfTree
    POP AX
    MOV DL,AL
    SUB DH,DH
    MOV CL,AH
    SUB CH,CH
    MOV BX,CX
    SHL BX,1
    JMP short continueNode
endOfTree:
    MOV BYTE PTR [DI],0FFh
    RET

visitFront:
    MOV AL,[ES:BX+SI]
    CMP AL,NO_NODE
    JZ short noChild
    JMP short visitChild
    NOP
noChild:
    JMP short continueNode
visitBehind:
    MOV AL,[ES:BX+SI+1h]
    CMP AL,NO_NODE
    JZ short noChild

; Save the current node in AH and what is left to do for it in AL
visitChild:
    SUB AH,AH
    XCHG AX,CX
    MOV AH,AL
    MOV AL,DL
    PUSH AX
    INC BP
    JMP near ptr enterNode
sortModelPlanes endp

; void far drawFlatHorizon(int skyColor)
drawFlatHorizon proc far
    PUSH BP
    MOV BP,SP
    MOV AL,[BP+6h]
    MOV [_horizonSkyColor],AL
    PUSH SI
    PUSH DI
    CALL renderHorizonSky
    POP DI
    POP SI
    POP BP
    RETF
drawFlatHorizon endp

; Fill the window with sky and ground, on both sides of a straight horizon.
; With DETAIL_HIGH only the sky is filled.
;
; In:   the rot* terms of the view, viewPosZ, viewCenterX and viewCenterY
; Uses: all registers
;
; Sines and cosines have 15 fraction bits. An IMUL with one, and then a shift of
; DX:AX to the left, leaves the whole part of the product in DX.
renderHorizonSky proc near
    MOV AX,[_rotSinRoll]
    NEG AX
    MOV [_horizonNegSinRoll],AX

; AX = sin(pitch) * 256 / cos(pitch), how far the horizon is from the middle
    MOV AX,[_rotSinPitch]
    CWD
    MOV DL,AH
    MOV AH,AL
    SUB AL,AL
    MOV CX,[_rotCosPitch]
    CMP CX,MIN_COS_PITCH
    JG short divideByCosPitch
    MOV AX,MAX_HORIZON_DIST
    JMP short scaleDistance
    NOP
divideByCosPitch:
    IDIV CX

; From higher up the horizon is lower: altitude * 3 / 16 + 4, in units of 256
    CMP BYTE PTR [_graphicsDetails],DETAIL_HIGH
    JNZ short scaleDistance
    MOV DL, byte ptr [_viewPosZ + 1]
    SUB DH,DH
    MOV CX,DX
    SHR CX,1
    ADD DX,CX
    MOV CL,3h
    SHR DX,CL
    ADD DX,4
    SUB AX,DX

scaleDistance:
    CMP BYTE PTR [_extraScaleShift],0h
    JZ short checkHalfScale
    MOV CL,[_extraScaleShift]
    SHL AX,CL
checkHalfScale:
    CMP BYTE PTR [_halfScaleRender],0h
    JZ short findEndPoints
    SAR AX,1

; The horizon is a line through that point, turned by the roll. Its ends are a
; window width away from it on each side, so they are outside of the window:
;   lineX1 = viewCenterX + 2 * viewCenterX * cos(roll) - distance * -sin(roll)
;   lineX2 = viewCenterX - 2 * viewCenterX * cos(roll) - distance * -sin(roll)
;   lineY1 = viewCenterY - 2 * viewCenterX * -sin(roll) - distance * cos(roll)
;   lineY2 = viewCenterY + 2 * viewCenterX * -sin(roll) - distance * cos(roll)
; What is added to viewCenterY is scaled by 3/4, for the shape of the pixels.
findEndPoints:
    MOV BP,AX
    IMUL WORD PTR [_horizonNegSinRoll]
    SHL AX,1
    RCL DX,1
    MOV BX,AX                   ; CX:BX = distance * -sin(roll)
    MOV CX,DX
    MOV AX,[_viewCenterX]
    SHL AX,1
    IMUL WORD PTR [_rotCosRoll]
    SHL AX,1
    RCL DX,1
    MOV SI,AX                   ; DI:SI = half length * cos(roll)
    MOV DI,DX
    SUB AX,BX
    SBB DX,CX
    SHL AX,1                    ; round
    ADC DX,[_viewCenterX]
    MOV [_lineX1],DX
    ADD BX,SI
    ADC CX,DI
    SHL BX,1
    ADC CX,0
    MOV DX,[_viewCenterX]
    SUB DX,CX
    MOV [_lineX2],DX

    MOV AX,BP
    IMUL WORD PTR [_rotCosRoll]
    SHL AX,1
    RCL DX,1
    MOV SI,AX                   ; DI:SI = distance * cos(roll)
    MOV DI,DX
    MOV AX,[_viewCenterX]
    SHL AX,1
    IMUL WORD PTR [_horizonNegSinRoll]
    SHL AX,1
    RCL DX,1
    MOV BX,AX                   ; CX:BX = half length * -sin(roll)
    MOV CX,DX
    SUB AX,SI
    SBB DX,DI
    SHL AX,1
    ADC DX,0
    MOV AX,DX                   ; * 3/4
    SAR AX,1
    SAR AX,1
    SUB DX,AX
    ADD DX,[_viewCenterY]
    MOV [_lineY2],DX
    ADD SI,BX
    ADC DI,CX
    SHL SI,1
    ADC DI,0
    MOV SI,DI                   ; * 3/4
    SAR SI,1
    SAR SI,1
    SUB DI,SI
    MOV DX,[_viewCenterY]
    SUB DX,DI
    MOV [_lineY1],DX

    MOV WORD PTR [_horizonSideFlag],0h
    MOV AH,[_horizonSkyColor]
    call far ptr _gfx_setDrawColor
    CALL resetScanlineSpansImpl
    CALL clipToWindow
    JNC short horizonInWindow

; The window is all sky or all ground
fillWindow:
    CMP WORD PTR [_rotSinPitch],0
    JS short fillBothSides
    MOV AH,[_horizonGroundColor]
    call far ptr _gfx_setDrawColor
    CMP BYTE PTR [_graphicsDetails],DETAIL_HIGH
    JNZ short fillBothSides
    JMP near ptr horizonDone
fillBothSides:
    SUB SI,SI
    MOV DI,SI
    MOV DX,[_clipMaxY]
    CALL clampScanlineSpan
    MOV SI,[_clipMaxX]
    SUB DI,DI
    MOV DX,[_clipMaxY]
    CALL clampScanlineSpan
    MOV AX,[_dirtyRectMinY]
    MOV CX,[_dirtyRectMaxY]
    MOV BX,offset spanMinX
    call far ptr _gfx_dirtyRect
    JMP near ptr horizonDone

; A level horizon on the first or last row doesn't divide the window either
horizonInWindow:
    MOV AX,[_lineY1]
    CMP AX,[_lineY2]
    JNZ short fillSide
    OR AX,AX
    JZ short fillWindow
    CMP AX,[_clipMaxY]
    JZ short fillWindow

; Fill one side of the horizon. The spans get the horizon as one edge, and the
; sides of the window from its end points to the row BX for the rest.
fillSide:
    PUSH WORD PTR [_lineX1]
    PUSH WORD PTR [_lineY1]
    PUSH WORD PTR [_lineX2]
    PUSH WORD PTR [_lineY2]
    CALL clipAndRasterizeEdgeImpl
    POP WORD PTR [_lineY2]
    POP WORD PTR [_lineX2]
    POP WORD PTR [_lineY1]
    POP WORD PTR [_lineX1]

; The corner of the window on this side: horizonCornerX, and BX for the row.
; BP is the opposite row.
    SUB AX,AX
    MOV SI,[_horizonSideFlag]
    XOR SI,[_horizonNegSinRoll]
    JNS short setCornerX
    MOV AX,[_clipMaxX]
setCornerX:
    MOV [_horizonCornerX],AX
    SUB BX,BX
    MOV BP,[_clipMaxY]
    MOV SI,[_horizonSideFlag]
    XOR SI,[_rotCosRoll]
    JNS short firstEnd
    XCHG BX,BP

; An end on the opposite row is moved to the corner first
firstEnd:
    MOV SI,[_lineX1]
    MOV DI,[_lineY1]
    CMP DI,BX
    JZ short secondEnd
    CMP DI,BP
    JNZ short fillFirstEnd
    MOV DI,BP
    MOV SI,[_horizonCornerX]
fillFirstEnd:
    MOV DX,BX
    CALL clampScanlineSpan
secondEnd:
    MOV SI,[_lineX2]
    MOV DI,[_lineY2]
    CMP DI,BX
    JZ short drawSide
    CMP DI,BP
    JNZ short fillSecondEnd
    MOV DI,BP
    MOV SI,[_horizonCornerX]
fillSecondEnd:
    MOV DX,BX
    CALL clampScanlineSpan

drawSide:
    MOV AX,[_dirtyRectMinY]
    MOV CX,[_dirtyRectMaxY]
    MOV BX,offset spanMinX
    call far ptr _gfx_dirtyRect
    CMP BYTE PTR [_graphicsDetails],DETAIL_HIGH
    JZ short horizonDone

; Again for the ground
    XOR WORD PTR [_horizonSideFlag],-1
    JZ short horizonDone
    MOV AH,[_horizonGroundColor]
    call far ptr _gfx_setDrawColor
    CALL resetScanlineSpansImpl
    JMP near ptr fillSide

horizonDone:
    call far ptr _gfx_nop22
    RET
renderHorizonSky endp

seg001 ends

_sortModelPlanes equ sortModelPlanes
_drawFlatHorizon equ drawFlatHorizon
_renderHorizonSky equ renderHorizonSky

end
