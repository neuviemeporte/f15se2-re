; egclip.asm - polygon outlines, projection of vertices, and clipping of lines in 32 bits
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

PUBLIC clampToClipEdge
PUBLIC clipComputeOutcode
PUBLIC clipLineMidpoint
PUBLIC clipLineSegment
PUBLIC clipLineSubdivP1Outside
PUBLIC clipMidpointSubdivide
PUBLIC clipPointInside
PUBLIC computeClipOutcode
PUBLIC fillPolygon
PUBLIC installDivZeroHandler
PUBLIC restoreDivZeroVector
PUBLIC pointOnClipEdge
PUBLIC projectVertexToScreen
PUBLIC rejectClippedLine
PUBLIC writeClippedEnd
PUBLIC writeClippedStart
PUBLIC _clampToClipEdge
PUBLIC _clipComputeOutcode
PUBLIC _clipLineMidpoint
PUBLIC _clipLineSegment
PUBLIC _clipLineSubdivP1Outside
PUBLIC _clipMidpointSubdivide
PUBLIC _clipPointInside
PUBLIC _computeClipOutcode
PUBLIC _fillPolygon
PUBLIC _installDivZeroHandler
PUBLIC _restoreDivZeroVector
PUBLIC _pointOnClipEdge
PUBLIC _projectVertexToScreen
PUBLIC _rejectClippedLine
PUBLIC _writeClippedEnd
PUBLIC _writeClippedStart
PUBLIC _savedDivZeroVecOff
PUBLIC _savedDivZeroVecSeg
PUBLIC _clipP1xLo
PUBLIC _clipP1xHi
PUBLIC _clipP1yLo
PUBLIC _clipP1yHi
PUBLIC _clipP2xLo
PUBLIC _clipP2xHi
PUBLIC _clipP2yLo
PUBLIC _clipP2yHi
PUBLIC _clipMidxLo
PUBLIC _clipMidxHi
PUBLIC _clipMidyLo
PUBLIC _clipMidyHi
PUBLIC _clipOutcode1
PUBLIC _clipOutcode2
PUBLIC _clipNeedsSubdiv
PUBLIC _clipSavedxLo
PUBLIC _clipSavedxHi
PUBLIC _clipSavedyLo
PUBLIC _clipSavedyHi
PUBLIC _clipSaved2xLo
PUBLIC _clipSaved2xHi
PUBLIC _clipSaved2yLo
PUBLIC _clipSaved2yHi

.DATA

_savedDivZeroVecOff dw 0
_savedDivZeroVecSeg dw 0
    dw 0 ; not used
; end points and middle of a line, 32 bits each
_clipP1xLo dw 0
_clipP1xHi dw 0
_clipP1yLo dw 0
_clipP1yHi dw 0
_clipP2xLo dw 0
_clipP2xHi dw 0
_clipP2yLo dw 0
_clipP2yHi dw 0
_clipMidxLo dw 0
_clipMidxHi dw 0
_clipMidyLo dw 0
_clipMidyHi dw 0
; which sides of the screen the end points are outside of
_clipOutcode1 db 0
_clipOutcode2 db 0
_clipNeedsSubdiv db 0
_clipSavedxLo dw 0
_clipSavedxHi dw 0
_clipSavedyLo dw 0
_clipSavedyHi dw 0
_clipSaved2xLo dw 0
_clipSaved2xHi dw 0
_clipSaved2yLo dw 0
_clipSaved2yHi dw 0

seg001 segment word public 'CODE'
    assume cs:seg001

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
loc_0025:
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
    LOOP short loc_0025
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

    db 0                            ; padding
projectVertexToScreenThunk proc near
    MOV BX,SP
    PUSH SI
    PUSH DI
    MOV BX,SS:[BX+2]                ; arg1 = vertex index (above near return addr)
    SHL BX,1
    SHL BX,1
    CALL projectVertexToScreen
    POP DI
    POP SI
    RET
projectVertexToScreenThunk endp

projectVertexToScreen proc near
    MOV CX,[BX+offset vtxDepth+2]
    CMP BYTE PTR [_halfScaleRender],0h
    JZ short loc_0085
    SHL CX,1
loc_0085:
    CMP BYTE PTR [_extraScaleShift],0h
    JZ short loc_0096
    db 087h, 0D1h
    MOV CL,[_extraScaleShift]
    SAR DX,CL
    db 087h, 0D1h
loc_0096:
    OR CX,CX
    JNG short loc_00E7
    MOV DX,[BX+offset vtxCamX+1h]
    MOV AL,[BX+offset vtxCamX+2+1h]
    CBW
    XCHG AX,DX
    IDIV CX
    CWD
    OR AX,AX
    ADD AX,[_viewCenterX]
    ADC DX,BYTE PTR +0x0
    MOV [BX+offset vtxScreenX+2h],DX
    MOV [BX+offset vtxScreenX],AX
    MOV DX,[BX+offset vtxCamY+1h]
    MOV AL,[BX+offset vtxCamY+2+1h]
    CBW
    XCHG AX,DX
    MOV SI,DX
    MOV DI,AX
    SAR DX,1
    RCR AX,1
    SAR DX,1
    RCR AX,1
    SUB AX,DI
    SBB DX,SI
    IDIV CX
    CWD
    OR AX,AX
    ADD AX,[_viewCenterY]
    ADC DX,BYTE PTR +0x0
    MOV [BX+offset vtxScreenY+2h],DX
    MOV [BX+offset vtxScreenY],AX
    RET
loc_00E7:
    MOV AX,8000h
    MOV [BX+offset vtxScreenX],AX
    MOV [BX+offset vtxScreenX+2h],AX
    MOV [BX+offset vtxScreenY],AX
    MOV [BX+offset vtxScreenY+2h],AX
    RET
projectVertexToScreen endp

; Divide-error (INT 0) handler stub, reached only via the INT 0 vector installed
; by installDivZeroHandler, reached when projectVertexToScreen's IDIV overflows
; (vertex too close to the camera). It advances the saved return IP past the
; 3-byte faulting IDIV (so it does not re-fault), then recomputes an approximate,
; overflow-safe quotient and IRETs. Lives at seg001 offset 0x00FB.
divZeroStub:
    PUSH BP
    MOV BP,SP
    ADD WORD PTR [BP+2],3   ; skip the 3-byte faulting IDIV in the interrupted code
    MOV AL,AH               ; -+ shift dividend DX:AX right one byte (~ /256)
    MOV AH,DL               ;  |   so the retried quotient fits in 16 bits
    MOV DL,DH               ; -+
    IDIV CX                 ; retry the divide with the scaled-down dividend
    CWD
    MOV DL,AH               ; -+ shift quotient left one byte (x256); low 8 bits dropped
    MOV AH,AL               ;  |
    SUB AL,AL               ; -+
    POP BP
    IRET
installDivZeroHandler proc near
    PUSH ES
    SUB AX,AX
    MOV ES,AX
    MOV AX,[ES:0h]
    MOV [_savedDivZeroVecOff],AX
    LEA AX,[divZeroStub]    ; INT 0 IP = seg001 offset of the stub
    MOV [ES:0h],AX
    MOV AX,[ES:2h]
    MOV [_savedDivZeroVecSeg],AX
    MOV AX,SEG divZeroStub  ; seg001 frame; SEG emits a relocation so the loader
    MOV [ES:2h],AX
    POP ES
    RET
installDivZeroHandler endp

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

clipLineSegment proc near
    MOV AX,[DI]
    MOV CX,[DI+2h]
    CWD
    CMP DX,CX
    JNZ short loc_01A7
    MOV SI,AX
    MOV AX,[DI+4h]
    MOV CX,[DI+6h]
    CWD
    CMP DX,CX
    JNZ short loc_01A7
    MOV CX,AX
    MOV AX,[DI+8h]
    MOV BX,[DI+0Ah]
    CWD
    CMP DX,BX
    JNZ short loc_01A7
    MOV BP,AX
    MOV AX,[DI+0Ch]
    MOV BX,[DI+0Eh]
    CWD
    CMP DX,BX
    JNZ short loc_01A7
    MOV DX,AX
    MOV AX,[_clipMaxX]
    CMP SI,AX
    JA short loc_01A7
    CMP BP,AX
    JA short loc_01A7
    MOV AX,[_clipMaxY]
    CMP CX,AX
    JA short loc_01A7
    CMP DX,AX
    JA short loc_01A7
    RET
loc_01A7:
    SUB AL,AL
    MOV [_clipNeedsSubdiv],AL
    MOV BX,[DI]
    MOV [_clipP1xLo],BX
    MOV CX,[DI+2h]
    MOV [_clipP1xHi],CX
    MOV SI,[DI+4h]
    MOV [_clipP1yLo],SI
    MOV DX,[DI+6h]
    MOV [_clipP1yHi],DX
    CALL clipComputeOutcode
    MOV [_clipOutcode1],AL
    JZ short loc_01D8
    CALL clampToClipEdge
    MOV [DI+2h],AX
    MOV [DI+6h],BP
loc_01D8:
    MOV BX,[DI+8h]
    MOV [_clipP2xLo],BX
    MOV CX,[DI+0Ah]
    MOV [_clipP2xHi],CX
    MOV SI,[DI+0Ch]
    MOV [_clipP2yLo],SI
    MOV DX,[DI+0Eh]
    MOV [_clipP2yHi],DX
    CALL clipComputeOutcode
    MOV [_clipOutcode2],AL
    JZ short loc_0205
    CALL clampToClipEdge
    MOV [DI+0Ah],AX
    MOV [DI+0Eh],BP
loc_0205:
    MOV AH,[_clipOutcode1]
    MOV AL,[_clipOutcode2]
    OR AH,AL
    TEST [_clipOutcode1],AL
    JNZ short loc_023B
    OR AL,AL
    JZ short loc_0223
    MOV AL,[_clipOutcode1]
    OR AL,AL
    JZ short loc_0227
    CALL clipLineSubdivP1Outside
    RET
loc_0223:
    CALL writeClippedStart
    RET
loc_0227:
    MOV BX,[_clipP1xLo]
    MOV CX,[_clipP1xHi]
    MOV SI,[_clipP1yLo]
    MOV DX,[_clipP1yHi]
    CALL writeClippedEnd
    RET
loc_023B:
    CALL rejectClippedLine
    RET
clipLineSegment endp

clipLineSubdivP1Outside proc near
    MOV AX,[_clipP1xLo]
    MOV [_clipMidxLo],AX
    MOV AX,[_clipP1xHi]
    MOV [_clipMidxHi],AX
    MOV AX,[_clipP1yLo]
    MOV [_clipMidyLo],AX
    MOV AX,[_clipP1yHi]
    MOV [_clipMidyHi],AX
    MOV BX,[_clipP2xLo]
    MOV CX,[_clipP2xHi]
    MOV SI,[_clipP2yLo]
    MOV DX,[_clipP2yHi]
    CALL clipLineMidpoint
    JZ short loc_0276
    MOV DX,[DI+0Eh]
    MOV [DI+4h],DX
    CALL rejectClippedLine
    RET
loc_0276:
    MOV [_clipSaved2xLo],BX
    MOV [_clipSaved2xHi],CX
    MOV [_clipSaved2yLo],SI
    MOV [_clipSaved2yHi],DX
    CALL writeClippedStart
    MOV BX,[_clipSaved2xLo]
    MOV CX,[_clipSaved2xHi]
    MOV SI,[_clipSaved2yLo]
    MOV DX,[_clipSaved2yHi]
    CALL writeClippedEnd
    RET
clipLineSubdivP1Outside endp

writeClippedStart proc near
    MOV [_clipMidxLo],BX
    MOV [_clipMidxHi],CX
    MOV [_clipMidyLo],SI
    MOV [_clipMidyHi],DX
    MOV BX,[_clipP1xLo]
    MOV CX,[_clipP1xHi]
    MOV SI,[_clipP1yLo]
    MOV DX,[_clipP1yHi]
    CALL clipMidpointSubdivide
    MOV [DI],BX
    MOV [DI+4h],SI
    MOV AX,[DI+4h]
    CMP AX,[DI+6h]
    JZ short loc_02D1
    OR BYTE PTR [DI+18h],20h
loc_02D1:
    RET
writeClippedStart endp

writeClippedEnd proc near
    MOV [_clipMidxLo],BX
    MOV [_clipMidxHi],CX
    MOV [_clipMidyLo],SI
    MOV [_clipMidyHi],DX
    MOV BX,[_clipP2xLo]
    MOV CX,[_clipP2xHi]
    MOV SI,[_clipP2yLo]
    MOV DX,[_clipP2yHi]
    CALL clipMidpointSubdivide
    MOV [DI+8h],BX
    MOV [DI+0Ch],SI
    MOV AX,[DI+0Ch]
    CMP AX,[DI+0Eh]
    JZ short loc_0307
    OR BYTE PTR [DI+18h],10h
loc_0307:
    RET
writeClippedEnd endp

rejectClippedLine proc near
    MOV CL,[DI+18h]
    OR CL,80h
    MOV DX,[DI+0Eh]
    MOV [DI+4h],DX
    TEST AL,9h
    JZ short loc_0330
    MOV DX,0h
    TEST AL,8h
    JNZ short loc_0323
    MOV DX,[_clipMaxX]
loc_0323:
    MOV [DI],DX
    MOV AX,[DI+4h]
    CMP AX,[DI+6h]
    JZ short loc_0330
    OR CL,20h
loc_0330:
    MOV [DI+18h],CL
    RET
rejectClippedLine endp

clipPointInside proc near
    OR CX,CX
    JNZ short loc_0343
    CMP BX,BYTE PTR +0x0
    JZ short loc_0355
    CMP BX,[_clipMaxX]
    JZ short loc_0355
loc_0343:
    OR DX,DX
    JNZ short loc_0352
    CMP SI,BYTE PTR +0x0
    JZ short loc_036C
    CMP SI,[_clipMaxY]
    JZ short loc_036C
loc_0352:
    SUB AX,AX
    RET
loc_0355:
    SUB AX,AX
    OR DX,DX
    JS short loc_0369
    JNZ short loc_0369
    CMP SI,BYTE PTR +0x0
    JC short loc_0369
    CMP SI,[_clipMaxY]
    JA short loc_0369
    INC AX
loc_0369:
    OR AX,AX
    RET
loc_036C:
    SUB AX,AX
    OR CX,CX
    JS short loc_0380
    JNZ short loc_0380
    CMP BX,BYTE PTR +0x0
    JC short loc_0380
    CMP BX,[_clipMaxX]
    JA short loc_0380
    INC AX
loc_0380:
    OR AX,AX
    RET
clipPointInside endp

clipComputeOutcode proc near
    MOV AL,0Ch
    OR CX,CX
    JS short loc_039E
    JNZ short loc_0390
    CMP BX,BYTE PTR +0x0
    JC short loc_039E
loc_0390:
    XOR AL,9h
    OR CX,CX
    JNZ short loc_039E
    CMP BX,[_clipMaxX]
    JA short loc_039E
    XOR AL,1h
loc_039E:
    OR DX,DX
    JS short loc_03B7
    JNZ short loc_03A9
    CMP SI,BYTE PTR +0x0
    JC short loc_03B7
loc_03A9:
    XOR AL,6h
    OR DX,DX
    JNZ short loc_03B7
    CMP SI,[_clipMaxY]
    JA short loc_03B7
    XOR AL,2h
loc_03B7:
    OR AL,AL
    RET
clipComputeOutcode endp

clampToClipEdge proc near
    MOV AH,1h
    MOV BP,CX
    INC BP
    CMP BP,BYTE PTR +0x1
    JA short loc_03E6
    MOV BP,CX
    SAR BP,1
    XOR BP,BX
    AND BP,0C000h
    JNZ short loc_03E6
    MOV BP,DX
    INC BP
    CMP BP,BYTE PTR +0x1
    JA short loc_03E6
    MOV BP,DX
    SAR BP,1
    XOR BP,SI
    AND BP,0C000h
    JNZ short loc_03E6
    SUB AH,AH
loc_03E6:
    OR [_clipNeedsSubdiv],AH
    MOV BP,SI
    TEST AL,4h
    JZ short loc_03F3
    MOV BP,0h
loc_03F3:
    TEST AL,2h
    JZ short loc_03FB
    MOV BP,[_clipMaxY]
loc_03FB:
    TEST AL,8h
    JZ short loc_0403
    MOV AX,0h
    RET
loc_0403:
    TEST AL,1h
    JZ short loc_040B
    MOV AX,[_clipMaxX]
    RET
loc_040B:
    MOV AX,BX
    RET
clampToClipEdge endp

clipMidpointSubdivide proc near
    MOV AL,[_clipNeedsSubdiv]
    OR AL,AL
    JNZ short loc_0418
    JMP near ptr loc_058A
loc_0418:
    MOV BP,20h
loc_041B:
    MOV [_clipSavedxLo],BX
    MOV [_clipSavedxHi],CX
    MOV [_clipSavedyLo],SI
    MOV [_clipSavedyHi],DX
loc_042B:
    ADD BX,[_clipMidxLo]
    ADC CX,[_clipMidxHi]
    SAR CX,1
    RCR BX,1
    ADD SI,[_clipMidyLo]
    ADC DX,[_clipMidyHi]
    SAR DX,1
    RCR SI,1
    CALL clipPointInside
    JNZ short loc_0472
    DEC BP
    JZ short loc_0473
    CALL clipComputeOutcode
    JNZ short loc_041B
    MOV [_clipMidxLo],BX
    MOV [_clipMidxHi],CX
    MOV [_clipMidyLo],SI
    MOV [_clipMidyHi],DX
    MOV BX,[_clipSavedxLo]
    MOV CX,[_clipSavedxHi]
    MOV SI,[_clipSavedyLo]
    MOV DX,[_clipSavedyHi]
    JMP short loc_042B
loc_0472:
    RET
loc_0473:
    MOV BX,[_clipMidxLo]
    MOV CX,[_clipMidxHi]
    MOV SI,[_clipMidyLo]
    MOV DX,[_clipMidyHi]
    RET
clipMidpointSubdivide endp

clipLineMidpoint proc near
    MOV AL,[_clipNeedsSubdiv]
    OR AL,AL
    JNZ short loc_048E
    JMP near ptr loc_0550
loc_048E:
    MOV BP,20h
loc_0491:
    MOV [_clipSavedxLo],BX
    MOV [_clipSavedxHi],CX
    MOV [_clipSavedyLo],SI
    MOV [_clipSavedyHi],DX
loc_04A1:
    ADD BX,[_clipMidxLo]
    ADC CX,[_clipMidxHi]
    SAR CX,1
    RCR BX,1
    ADD SI,[_clipMidyLo]
    ADC DX,[_clipMidyHi]
    SAR DX,1
    RCR SI,1
    CALL clipComputeOutcode
    JZ short loc_04EF
    DEC BP
    JZ short loc_04EF
    TEST [_clipOutcode1],AL
    JZ short loc_0491
    TEST [_clipOutcode2],AL
    JNZ short loc_04EF
    MOV [_clipMidxLo],BX
    MOV [_clipMidxHi],CX
    MOV [_clipMidyLo],SI
    MOV [_clipMidyHi],DX
    MOV BX,[_clipSavedxLo]
    MOV CX,[_clipSavedxHi]
    MOV SI,[_clipSavedyLo]
    MOV DX,[_clipSavedyHi]
    JMP short loc_04A1
loc_04EF:
    OR AL,AL
    RET
clipLineMidpoint endp

pointOnClipEdge proc near
    CMP BX,BYTE PTR +0x0
    JZ short loc_050B
    CMP BX,[_clipMaxX]
    JZ short loc_050B
    CMP SI,BYTE PTR +0x0
    JZ short loc_051C
    CMP SI,[_clipMaxY]
    JZ short loc_051C
    SUB AX,AX
    RET
loc_050B:
    SUB AX,AX
    CMP SI,BYTE PTR +0x0
    JL short loc_0519
    CMP SI,[_clipMaxY]
    JG short loc_0519
    INC AX
loc_0519:
    OR AX,AX
    RET
loc_051C:
    SUB AX,AX
    CMP BX,BYTE PTR +0x0
    JL short loc_052A
    CMP BX,[_clipMaxX]
    JG short loc_052A
    INC AX
loc_052A:
    OR AX,AX
    RET
pointOnClipEdge endp

computeClipOutcode proc near
    MOV AL,0Ch
    CMP BX,BYTE PTR +0x0
    JL short loc_053E
    XOR AL,9h
    CMP BX,[_clipMaxX]
    JG short loc_053E
    XOR AL,1h
loc_053E:
    CMP SI,BYTE PTR +0x0
    JL short loc_054D
    XOR AL,6h
    CMP SI,[_clipMaxY]
    JG short loc_054D
    XOR AL,2h
loc_054D:
    OR AL,AL
    RET
computeClipOutcode endp

loc_0550:
    PUSH DI
    MOV CX,[_clipMidxLo]
    MOV DX,[_clipMidyLo]
    MOV BP,10h
loc_055C:
    MOV DI,BX
    MOV ES,SI
loc_0560:
    ADD BX,CX
    SAR BX,1
    ADD SI,DX
    SAR SI,1
    CALL computeClipOutcode
    JZ short loc_0586
    DEC BP
    JZ short loc_0586
    TEST [_clipOutcode1],AL
    JZ short loc_055C
    TEST [_clipOutcode2],AL
    JNZ short loc_0586
    MOV CX,BX
    MOV DX,SI
    MOV BX,DI
    MOV SI,ES
    JMP short loc_0560
loc_0586:
    POP DI
    OR AL,AL
    RET
loc_058A:
    PUSH DI
    MOV CX,[_clipMidxLo]
    MOV DX,[_clipMidyLo]
    MOV BP,10h
loc_0596:
    MOV DI,BX
    MOV ES,SI
loc_059A:
    ADD BX,CX
    SAR BX,1
    ADD SI,DX
    SAR SI,1
    CALL pointOnClipEdge
    JNZ short loc_05B9
    DEC BP
    JZ short loc_05BB
    CALL computeClipOutcode
    JNZ short loc_0596
    MOV CX,BX
    MOV DX,SI
    MOV BX,DI
    MOV SI,ES
    JMP short loc_059A
loc_05B9:
    POP DI
    RET
loc_05BB:
    MOV BX,CX
    MOV SI,DX
    POP DI
    RET

seg001 ends

_clampToClipEdge equ clampToClipEdge
_clipComputeOutcode equ clipComputeOutcode
_clipLineMidpoint equ clipLineMidpoint
_clipLineSegment equ clipLineSegment
_clipLineSubdivP1Outside equ clipLineSubdivP1Outside
_clipMidpointSubdivide equ clipMidpointSubdivide
_clipPointInside equ clipPointInside
_computeClipOutcode equ computeClipOutcode
_fillPolygon equ fillPolygon
_installDivZeroHandler equ installDivZeroHandler
_restoreDivZeroVector equ restoreDivZeroVector
_pointOnClipEdge equ pointOnClipEdge
_projectVertexToScreen equ projectVertexToScreen
_rejectClippedLine equ rejectClippedLine
_writeClippedEnd equ writeClippedEnd
_writeClippedStart equ writeClippedStart

end
