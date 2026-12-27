; eghoriz.asm - sky and ground, and run-length encoded edges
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

PUBLIC decodeRleEdgeRow
PUBLIC drawFlatHorizon
PUBLIC renderHorizonSky
PUBLIC _decodeRleEdgeRow
PUBLIC _drawFlatHorizon
PUBLIC _renderHorizonSky
PUBLIC _rleRowBase
PUBLIC _horizonEdgeX
PUBLIC _horizonNegPitch
PUBLIC _horizonSkyColor
PUBLIC _horizonGroundColor
PUBLIC _horizonSideFlag

.DATA

_rleRowBase dw 0
_horizonEdgeX dw 0
_horizonNegPitch dw 0 ; view pitch, negated
_horizonSkyColor db 3
_horizonGroundColor db 6
_horizonSideFlag dw 0 ; which side of the horizon is being filled

seg001 segment word public 'CODE'
    assume cs:seg001

decodeRleEdgeRowThunk:
    PUSH BP
    MOV BP,SP
    PUSH SI
    PUSH DI
    MOV SI,[BP+4h]
    MOV AX,[BP+6h]
    MOV ES,AX
    MOV DI,[BP+8h]
    MOV BX,[BP+0Ah]
    CALL decodeRleEdgeRow
    POP DI
    POP SI
    POP BP
    RET
decodeRleEdgeRow proc near
    MOV [_rleRowBase],BX
    SUB BP,BP
    MOV AL,[ES:SI]
    INC SI
    SUB AH,AH
    MOV CX,AX
loc_05EA:
    MOV BX,[_rleRowBase]
    ADD BX,CX
    MOV AL,[BX]
    MOV BX,CX
    SHL BX,1
    SUB DX,DX
    CMP AL,0FFh
    JNZ short loc_05FF
    MOV DX,2h
loc_05FF:
    CMP DX,BYTE PTR +0x0
    JZ short loc_0616
    CMP DX,BYTE PTR +0x1
    JZ short loc_061C
    CMP DX,BYTE PTR +0x2
    JZ short loc_0625
    CMP DX,BYTE PTR +0x3
    JZ short loc_062B
    JMP short loc_0634
    NOP
loc_0616:
    MOV DX,1h
    JMP short loc_0658
    NOP
loc_061C:
    MOV [DI],CL
    INC DI
    MOV DX,4h
    JMP short loc_064C
    NOP
loc_0625:
    MOV DX,3h
    JMP short loc_064C
    NOP
loc_062B:
    MOV [DI],CL
    INC DI
    MOV DX,4h
    JMP short loc_0658
    NOP
loc_0634:
    SUB BP,BYTE PTR +0x1
    JS short loc_0648
    POP AX
    MOV DL,AL
    SUB DH,DH
    MOV CL,AH
    SUB CH,CH
    MOV BX,CX
    SHL BX,1
    JMP short loc_05FF
loc_0648:
    MOV BYTE PTR [DI],0FFh
    RET
loc_064C:
    MOV AL,[ES:BX+SI]
    CMP AL,0FFh
    JZ short loc_0656
    JMP short loc_0660
    NOP
loc_0656:
    JMP short loc_05FF
loc_0658:
    MOV AL,[ES:BX+SI+1h]
    CMP AL,0FFh
    JZ short loc_0656
loc_0660:
    SUB AH,AH
    XCHG AX,CX
    MOV AH,AL
    MOV AL,DL
    PUSH AX
    INC BP
    JMP near ptr loc_05EA
decodeRleEdgeRow endp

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

renderHorizonSky proc near
    MOV AX,[_rotSinRoll]
    NEG AX
    MOV [_horizonNegPitch],AX
    MOV AX,[_rotSinPitch]
    CWD
    MOV DL,AH
    MOV AH,AL
    SUB AL,AL
    MOV CX,[_rotCosPitch]
    CMP CX,1F0Bh
    JG short loc_06A0
    MOV AX,3FFh
    JMP short loc_06BE
    NOP
loc_06A0:
    IDIV CX
    CMP BYTE PTR [_graphicsDetails],2h
    JNZ short loc_06BE
MOV DL, byte ptr [_viewPosZ + 1]
    SUB DH,DH
    MOV CX,DX
    SHR CX,1
    ADD DX,CX
    MOV CL,3h
    SHR DX,CL
    ADD DX,BYTE PTR +0x4
    SUB AX,DX
loc_06BE:
    CMP BYTE PTR [_extraScaleShift],0h
    JZ short loc_06CB
    MOV CL,[_extraScaleShift]
    SHL AX,CL
loc_06CB:
    CMP BYTE PTR [_halfScaleRender],0h
    JZ short loc_06D4
    SAR AX,1
loc_06D4:
    MOV BP,AX
    IMUL WORD PTR [_horizonNegPitch]
    SHL AX,1
    RCL DX,1
    MOV BX,AX
    MOV CX,DX
    MOV AX,[_viewCenterX]
    SHL AX,1
    IMUL WORD PTR [_rotCosRoll]
    SHL AX,1
    RCL DX,1
    MOV SI,AX
    MOV DI,DX
    SUB AX,BX
    SBB DX,CX
    SHL AX,1
    ADC DX,[_viewCenterX]
    MOV [_lineX1],DX
    ADD BX,SI
    ADC CX,DI
    SHL BX,1
    ADC CX,BYTE PTR +0x0
    MOV DX,[_viewCenterX]
    SUB DX,CX
    MOV [_lineX2],DX
    MOV AX,BP
    IMUL WORD PTR [_rotCosRoll]
    SHL AX,1
    RCL DX,1
    MOV SI,AX
    MOV DI,DX
    MOV AX,[_viewCenterX]
    SHL AX,1
    IMUL WORD PTR [_horizonNegPitch]
    SHL AX,1
    RCL DX,1
    MOV BX,AX
    MOV CX,DX
    SUB AX,SI
    SBB DX,DI
    SHL AX,1
    ADC DX,BYTE PTR +0x0
    MOV AX,DX
    SAR AX,1
    SAR AX,1
    SUB DX,AX
    ADD DX,[_viewCenterY]
    MOV [_lineY2],DX
    ADD SI,BX
    ADC DI,CX
    SHL SI,1
    ADC DI,BYTE PTR +0x0
    MOV SI,DI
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
    JNC short loc_07C2
loc_077E:
    CMP WORD PTR [_rotSinPitch],BYTE PTR +0x0
    JS short loc_0798
    MOV AH,[_horizonGroundColor]
    call far ptr _gfx_setDrawColor
    CMP BYTE PTR [_graphicsDetails],2h
    JNZ short loc_0798
    JMP near ptr loc_087E
loc_0798:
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
    JMP near ptr loc_087E
loc_07C2:
    MOV AX,[_lineY1]
    CMP AX,[_lineY2]
    JNZ short loc_07D5
    OR AX,AX
    JZ short loc_077E
    CMP AX,[_clipMaxY]
    JZ short loc_077E
loc_07D5:
    PUSH WORD PTR [_lineX1]
    PUSH WORD PTR [_lineY1]
    PUSH WORD PTR [_lineX2]
    PUSH WORD PTR [_lineY2]
    CALL clipAndRasterizeEdgeImpl
    POP WORD PTR [_lineY2]
    POP WORD PTR [_lineX2]
    POP WORD PTR [_lineY1]
    POP WORD PTR [_lineX1]
    SUB AX,AX
    MOV SI,[_horizonSideFlag]
    XOR SI,[_horizonNegPitch]
    JNS short loc_0807
    MOV AX,[_clipMaxX]
loc_0807:
    MOV [_horizonEdgeX],AX
    SUB BX,BX
    MOV BP,[_clipMaxY]
    MOV SI,[_horizonSideFlag]
    XOR SI,[_rotCosRoll]
    JNS short loc_081C
    db 087h, 0DDh
loc_081C:
    MOV SI,[_lineX1]
    MOV DI,[_lineY1]
    CMP DI,BX
    JZ short loc_0837
    CMP DI,BP
    JNZ short loc_0832
    MOV DI,BP
    MOV SI,[_horizonEdgeX]
loc_0832:
    MOV DX,BX
    CALL clampScanlineSpan
loc_0837:
    MOV SI,[_lineX2]
    MOV DI,[_lineY2]
    CMP DI,BX
    JZ short loc_0852
    CMP DI,BP
    JNZ short loc_084D
    MOV DI,BP
    MOV SI,[_horizonEdgeX]
loc_084D:
    MOV DX,BX
    CALL clampScanlineSpan
loc_0852:
    MOV AX,[_dirtyRectMinY]
    MOV CX,[_dirtyRectMaxY]
    MOV BX,offset spanMinX
    call far ptr _gfx_dirtyRect
    CMP BYTE PTR [_graphicsDetails],2h
    JZ short loc_087E
    XOR WORD PTR [_horizonSideFlag],BYTE PTR -0x1
    JZ short loc_087E
    MOV AH,[_horizonGroundColor]
    call far ptr _gfx_setDrawColor
    CALL resetScanlineSpansImpl
    JMP near ptr loc_07D5
loc_087E:
    call far ptr _gfx_nop22
    RET
renderHorizonSky endp

seg001 ends

_decodeRleEdgeRow equ decodeRleEdgeRow
_drawFlatHorizon equ drawFlatHorizon
_renderHorizonSky equ renderHorizonSky

end
