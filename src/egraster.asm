; egraster.asm - lines and filled polygons for the 3D view and the HUD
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

PUBLIC _clipSwapFlag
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
PUBLIC _rasterClipFlags
PUBLIC _clipDivisorX
PUBLIC _clipDivisorY
PUBLIC _clipMidpointX
PUBLIC _clipMidpointY

.DATA

    dw 2 dup(0) ; not used
_clipSwapFlag db 0
_clipDeltaX dw 0
_clipDeltaY dw 0
_clipHalfDeltaX dw 0
_clipHalfDeltaY dw 0
_clipMaxX dw 319
_clipMaxY dw 111
    dw 0 ; not used
_lineX1 dw 0
_lineX2 dw 0
_lineY1 dw 0
_lineY2 dw 0
; leftmost and rightmost column to paint, for each of 220 rows. The overlay expects
; them right after each other.
spanMinX dw 220 dup(-1)
spanMaxX dw 220 dup(0)
_rasterDeltaX dw 0
_rasterDeltaY dw 0
_dirtyRectMinY dw -1 ; first and last row in use
_dirtyRectMaxY dw 0
    db 0 ; not used
_rasterClipFlags db 0
_clipDivisorX dw 0
_clipDivisorY dw 0
_clipMidpointX dw 0
_clipMidpointY dw 0

seg001 segment word public 'CODE'
    assume cs:seg001

fillSpanRect proc far
    db 055h
    db 08Bh
    IN AL,DX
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
    MOV AH,[BX+4h]
    call far ptr _gfx_setDrawColor
    CALL loc_1EA0
    MOV CX,[BP+0Eh]
    MOV SI,[BP+0Ah]
    MOV [_dirtyRectMaxY],CX
    MOV [_dirtyRectMinY],SI
    SUB CX,SI
    INC CX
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

; Unnamed fillSpanRect-variant (seg001 1c35-1ca5; absent from the map). Near-ret
; sibling of fillSpanRect that draws into the second span buffer: identical body
; except it reads the page byte at [BX+6] (vs [BX+4]) and returns near (RETN).
; Decoded from raw bytes; the 6 overlay-trampoline far calls are now `call far
; ptr` so the loader relocates their segment (the original had 228Bh baked in).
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
    MOV AH,[BX+6h]
    call far ptr _gfx_setDrawColor
    CALL loc_1EA0
    MOV CX,[BP+0Eh]
    MOV SI,[BP+0Ah]
    MOV [_dirtyRectMaxY],CX
    MOV [_dirtyRectMinY],SI
    SUB CX,SI
    INC CX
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
clipLineFar proc far
    CALL loc_1CB6
    RETF
clipLineFar endp

drawClipLineGlobal proc far
    PUSH BP
    PUSH SI
    PUSH DI
    PUSH ES
    CALL loc_1CB6
    POP ES
    POP DI
    POP SI
    POP BP
    RETF
drawClipLineGlobal endp

clipToWindow proc near
loc_1CB6:
    SUB AX,AX
    MOV ES,AX
    PUSH WORD PTR [ES:0h]
    PUSH WORD PTR [ES:2h]
    LEA AX,[lineClipDivOverflowStub]    ; INT 0 IP = seg001 offset of the stub
    MOV [ES:0h],AX
    MOV WORD PTR [ES:2h],SEG lineClipDivOverflowStub
    PUSH DS
    POP ES
    JMP short loc_1D3E
    NOP
loc_1CD8:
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
loc_1CFE:
    SUB AX,AX
    MOV ES,AX
    POP WORD PTR [ES:2h]
    POP WORD PTR [ES:0h]
    PUSH DS
    POP ES
    STC
    RET
loc_1D10:
    CMC
    RCR DX,1
    MOV [_clipDeltaX],DX
    SAR DX,1
    MOV [_clipHalfDeltaX],DX
    MOV DX,DI
    SUB DX,BP
    JNO short loc_1D29
    CMC
    RCR DX,1
    JMP short loc_1D99
    NOP
loc_1D29:
    SAR DX,1
    JMP short loc_1D99
    NOP
loc_1D2E:
    CMC
    RCR DX,1
    SAR WORD PTR [_clipDeltaX],1
    SAR WORD PTR [_clipHalfDeltaX],1
    JMP short loc_1D99
    NOP
loc_1D3C:
    JMP short loc_1CFE
loc_1D3E:
    MOV CX,[_lineX1]
    MOV DX,[_lineY1]
    MOV SI,[_lineX2]
    MOV DI,[_lineY2]
    MOV BX,CX
    MOV BP,DX
    CALL loc_1E42
    MOV [_clipSwapFlag],AL
    MOV BX,SI
    MOV BP,DI
    CALL loc_1E42
    JNZ short loc_1D7B
    CMP BYTE PTR [_clipSwapFlag],0h
    JNZ short loc_1D6B
    JMP near ptr loc_1CD8
loc_1D6B:
    db 087h, 0CEh
    db 087h, 0D7h
    XCHG [_clipSwapFlag],AL
    MOV [_lineX1],CX
    MOV [_lineY1],DX
loc_1D7B:
    TEST [_clipSwapFlag],AL
    JNZ short loc_1D3C
    MOV BP,DX
    MOV DX,SI
    SUB DX,CX
    JO short loc_1D10
    MOV [_clipDeltaX],DX
    SAR DX,1
    MOV [_clipHalfDeltaX],DX
    MOV DX,DI
    SUB DX,BP
    JO short loc_1D2E
loc_1D99:
    MOV [_clipDeltaY],DX
    SAR DX,1
    MOV [_clipHalfDeltaY],DX
loc_1DA3:
    TEST AL,9h
    JZ short loc_1DDF
    SUB BX,BX
    OR SI,SI
    JS short loc_1DB1
    MOV BX,[_clipMaxX]
loc_1DB1:
    MOV AX,BX
    SUB AX,CX
    IMUL WORD PTR [_clipDeltaY]
    PUSH BX
    MOV BX,DX
    IDIV WORD PTR [_clipDeltaX]
    MOV BL,BH
XOR BL, byte ptr [_clipDeltaX + 1]
    JNS short loc_1DCB
    NEG DX
    DEC AX
loc_1DCB:
    SUB DX,[_clipHalfDeltaX]
    XOR DH,BH
    JS short loc_1DD4
    INC AX
loc_1DD4:
    POP BX
    ADD AX,BP
    JS short loc_1DE7
    CMP AX,[_clipMaxY]
    JNG short loc_1E18
loc_1DDF:
    MOV BX,[_clipMaxY]
    CMP DI,BX
    JG short loc_1DE9
loc_1DE7:
    SUB BX,BX
loc_1DE9:
    MOV AX,BX
    SUB AX,BP
    IMUL WORD PTR [_clipDeltaX]
    PUSH BX
    MOV BX,DX
    IDIV WORD PTR [_clipDeltaY]
    MOV BL,BH
XOR BL, byte ptr [_clipDeltaY + 1]
    JNS short loc_1E03
    NEG DX
    DEC AX
loc_1E03:
    SUB DX,[_clipHalfDeltaY]
    XOR DH,BH
    JS short loc_1E0C
    INC AX
loc_1E0C:
    POP BX
    ADD AX,CX
    JS short loc_1E29
    CMP AX,[_clipMaxX]
    JG short loc_1E29
    XCHG AX,BX
loc_1E18:
    CMP BYTE PTR [_clipSwapFlag],0h
    JNZ short loc_1E2C
    MOV [_lineY2],AX
    MOV [_lineX2],BX
    JMP near ptr loc_1CD8
loc_1E29:
    JMP near ptr loc_1CFE
loc_1E2C:
    MOV [_lineY1],AX
    MOV [_lineX1],BX
    db 087h, 0CEh
    db 087h, 0EFh
    MOV AL,[_clipSwapFlag]
    MOV BYTE PTR [_clipSwapFlag],0h
    JMP near ptr loc_1DA3
clipToWindow endp

windowOutcode proc near
loc_1E42:
    MOV AL,0Fh
    OR BX,BX
    JS short loc_1E4A
    AND AL,0F7h
loc_1E4A:
    CMP BX,[_clipMaxX]
    JG short loc_1E52
    AND AL,0FEh
loc_1E52:
    OR BP,BP
    JS short loc_1E58
    AND AL,0FBh
loc_1E58:
    CMP BP,[_clipMaxY]
    JG short loc_1E60
    AND AL,0FDh
loc_1E60:
    OR AL,AL
    RET
windowOutcode endp

; Divide-error (INT 0) handler for the near-plane line-clip IDIVs (seg001 0x1E63;
; installed via unk_34713 by clipToWindow). On an IDIV overflow it
; saturates the quotient to +/-0x7F00 (sign from the dividend high word of
; whichever IDIV faulted, selected by the saved IP), zeroes the remainder, skips
; the 4-byte faulting IDIV, and returns. The 0x7F00 clamp is what makes a
; near-plane edge project to an extreme coordinate ("long beam") rather than wrap.
lineClipDivOverflowStub:
    PUSH BP
    MOV BP,SP
    CMP WORD PTR [BP+2],1DF4h                ; which IDIV faulted, by saved IP
    MOV AX,[_clipDeltaY]                      ; dividend hi for the IDIV at 1DF4
    JZ short lcdz_signed
    MOV AX,[_clipDeltaX]                      ; dividend hi for the other IDIV
lcdz_signed:
    XOR DX,AX                                ; fold dividend sign into DX
    MOV AX,7F00h                             ; saturated quotient magnitude
    JNS short lcdz_store
    NEG AX                                   ; negative quotient
lcdz_store:
    ADD WORD PTR [BP+2],4                     ; skip the 4-byte faulting IDIV
    SUB DX,DX                                ; remainder = 0
    POP BP
    IRET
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

resetScanlineSpans proc far
    PUSH DI
    CALL loc_1EA0
    POP DI
    RETF
resetScanlineSpans endp

resetScanlineSpansImpl proc near
loc_1EA0:
    MOV DI,[_dirtyRectMinY]
    OR DI,DI
    JS short loc_1ED5
    MOV AX,@data    ; relocatable DGROUP segment (loader fixes it up)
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
loc_1ED5:
    RET
resetScanlineSpansImpl endp

clampScanlineSpan proc near
loc_1ED6:
    MOV AX,@data    ; relocatable DGROUP segment (loader fixes it up)
    MOV ES,AX
    MOV CX,DI
    OR SI,SI
    LEA DI,[spanMinX]
    JZ short loc_1EEF
    CMP SI,[_clipMaxX]
    JNZ short loc_1F24
    LEA DI,[spanMaxX]
loc_1EEF:
    CMP CX,DX
    JNL short loc_1EF5
    db 087h, 0CAh
loc_1EF5:
    OR DX,DX
    JNS short loc_1EFB
    SUB DX,DX
loc_1EFB:
    CMP CX,[_clipMaxY]
    JNG short loc_1F05
    MOV CX,[_clipMaxY]
loc_1F05:
    CMP CX,[_dirtyRectMaxY]
    JNA short loc_1F0F
    MOV [_dirtyRectMaxY],CX
loc_1F0F:
    CMP DX,[_dirtyRectMinY]
    JNC short loc_1F19
    MOV [_dirtyRectMinY],DX
loc_1F19:
    ADD DI,DX
    ADD DI,DX
    SUB CX,DX
    INC CX
    MOV AX,SI
    REP stosw
loc_1F24:
    RET
clampScanlineSpan endp

loc_1F25:
    SUB SI,SI
    OR BX,BX
    JS short loc_1ED6
    MOV SI,[_clipMaxX]
    CMP BX,SI
    JG short loc_1ED6
    RET
rasterizeEdge proc near
loc_1F34:
    MOV AX,[_lineX2]
    CMP AX,[_lineX1]
    JNC short loc_1F56
    MOV BX,[_lineX1]
    MOV [_lineX2],BX
    MOV [_lineX1],AX
    MOV AX,[_lineY2]
    MOV BX,[_lineY1]
    MOV [_lineY2],BX
    MOV [_lineY1],AX
loc_1F56:
    MOV BX,[_lineX2]
    SUB BX,[_lineX1]
    MOV [_rasterDeltaX],BX
    MOV AX,[_lineY2]
    MOV DX,AX
    MOV CX,[_lineY1]
    SUB AX,CX
    MOV BP,2h
    JNS short loc_1F78
    db 087h, 0CAh
    NEG BP
    NEG AX
loc_1F78:
    MOV [_rasterDeltaY],AX
    CMP DX,[_dirtyRectMaxY]
    JNA short loc_1F85
    MOV [_dirtyRectMaxY],DX
loc_1F85:
    CMP CX,[_dirtyRectMinY]
    JNC short loc_1F8F
    MOV [_dirtyRectMinY],CX
loc_1F8F:
    CMP AX,BX
    JNC short loc_1FDE
    MOV DI,[_lineY1]
    SHL DI,1
    MOV AX,[_lineX1]
    MOV DX,[_rasterDeltaX]
    MOV CX,DX
    MOV BX,CX
    INC BX
    SHR BX,1
    NEG BX
    MOV SI,[_rasterDeltaY]
    JMP short loc_1FBF
    NOP
loc_1FB0:
    CMP AX,[DI+offset DGROUP:spanMaxX]
    JNA short loc_1FBA
    MOV [DI+offset DGROUP:spanMaxX],AX
loc_1FBA:
    INC AX
    SUB BX,DX
    ADD DI,BP
loc_1FBF:
    CMP AX,[DI+offset DGROUP:spanMinX]
    JNC short loc_1FC9
    MOV [DI+offset DGROUP:spanMinX],AX
loc_1FC9:
    DEC CX
    JS short loc_1FD3
    ADD BX,SI
    JNS short loc_1FB0
    INC AX
    JMP short loc_1FC9
loc_1FD3:
    CMP AX,[DI+offset DGROUP:spanMaxX]
    JNA short loc_1FDD
    MOV [DI+offset DGROUP:spanMaxX],AX
loc_1FDD:
    RET
loc_1FDE:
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
loc_1FF8:
    CMP AX,[DI+offset DGROUP:spanMinX]
    JNC short loc_2002
    MOV [DI+offset DGROUP:spanMinX],AX
loc_2002:
    CMP AX,[DI+offset DGROUP:spanMaxX]
    JNA short loc_200C
    MOV [DI+offset DGROUP:spanMaxX],AX
loc_200C:
    DEC CX
    JS short loc_201A
    ADD DI,BP
    ADD BX,SI
    JS short loc_1FF8
    SUB BX,DX
    INC AX
    JMP short loc_1FF8
loc_201A:
    RET
rasterizeEdge endp

    db 000h
clipAndRasterizeEdge proc far
    PUSH ES                                  ; 06
    PUSH SI                                  ; 56
    PUSH DI                                  ; 57
    PUSH BP
    CALL loc_2028
    POP BP
    POP DI
    POP SI
    POP ES
    RETF
clipAndRasterizeEdge endp

clipAndRasterizeEdgeImpl proc near
loc_2028:
    SUB AX,AX
    MOV ES,AX
    PUSH WORD PTR [ES:0h]
    PUSH WORD PTR [ES:2h]
    LEA AX,[clipRasterDivOverflowStub]    ; INT 0 IP = seg001 offset of the stub
    MOV [ES:0h],AX
    MOV WORD PTR [ES:2h],SEG clipRasterDivOverflowStub
    PUSH DS
    POP ES
    JMP short loc_2097
    NOP
loc_204A:
    SUB AX,AX
    MOV ES,AX
    POP WORD PTR [ES:2h]
    POP WORD PTR [ES:0h]
    PUSH DS
    POP ES
    RET
loc_205B:
    AND AL,[_rasterClipFlags]
    TEST AL,6h
    JNZ short loc_204A
    MOV BX,CX
    JMP near ptr loc_219A
loc_2068:
    JMP near ptr loc_21C5
loc_206B:
    CMC
    RCR DX,1
    MOV [_clipDivisorX],DX
    SAR DX,1
    MOV [_clipMidpointX],DX
    MOV DX,DI
    SUB DX,BP
    JNO short loc_2084
    CMC
    RCR DX,1
    JMP short loc_20EF
    NOP
loc_2084:
    SAR DX,1
    JMP short loc_20EF
    NOP
loc_2089:
    CMC
    RCR DX,1
    SAR WORD PTR [_clipDivisorX],1
    SAR WORD PTR [_clipMidpointX],1
    JMP short loc_20EF
    NOP
loc_2097:
    MOV CX,[_lineX1]
    MOV DX,[_lineY1]
    MOV SI,[_lineX2]
    MOV DI,[_lineY2]
    MOV BX,CX
    MOV BP,DX
    CALL loc_1E42
    MOV [_rasterClipFlags],AL
    MOV BX,SI
    MOV BP,DI
    CALL loc_1E42
    JNZ short loc_20D1
    CMP BYTE PTR [_rasterClipFlags],0h
    JZ short loc_2068
    db 087h, 0CEh
    db 087h, 0D7h
    XCHG [_rasterClipFlags],AL
    MOV [_lineX1],CX
    MOV [_lineY1],DX
loc_20D1:
    MOV BP,DX
    TEST [_rasterClipFlags],AL
    JNZ short loc_205B
    MOV DX,SI
    SUB DX,CX
    JO short loc_206B
    MOV [_clipDivisorX],DX
    SAR DX,1
    MOV [_clipMidpointX],DX
    MOV DX,DI
    SUB DX,BP
    JO short loc_2089
loc_20EF:
    MOV [_clipDivisorY],DX
    SAR DX,1
    MOV [_clipMidpointY],DX
loc_20F9:
    TEST AL,9h
    JZ short loc_2139
    SUB BX,BX
    OR SI,SI
    JS short loc_2107
    MOV BX,[_clipMaxX]
loc_2107:
    MOV AX,BX
    SUB AX,CX
    IMUL WORD PTR [_clipDivisorY]
    PUSH BX
    MOV BX,DX
    IDIV WORD PTR [_clipDivisorX]
    OR AX,AX
    OR AX,AX
    MOV BL,BH
XOR BL, byte ptr [_clipDivisorX + 1]
    JNS short loc_2125
    NEG DX
    DEC AX
loc_2125:
    SUB DX,[_clipMidpointX]
    XOR DH,BH
    JS short loc_212E
    INC AX
loc_212E:
    POP BX
    ADD AX,BP
    JS short loc_2141
    CMP AX,[_clipMaxY]
    JNG short loc_2176
loc_2139:
    MOV BX,[_clipMaxY]
    CMP DI,BX
    JG short loc_2143
loc_2141:
    SUB BX,BX
loc_2143:
    MOV AX,BX
    SUB AX,BP
    IMUL WORD PTR [_clipDivisorX]
    PUSH BX
    MOV BX,DX
    IDIV WORD PTR [_clipDivisorY]
    OR AX,AX
    OR AX,AX
    MOV BL,BH
XOR BL, byte ptr [_clipDivisorY + 1]
    JNS short loc_2161
    NEG DX
    DEC AX
loc_2161:
    SUB DX,[_clipMidpointY]
    XOR DH,BH
    JS short loc_216A
    INC AX
loc_216A:
    POP BX
    ADD AX,CX
    XCHG AX,BX
    JS short loc_219A
    CMP BX,[_clipMaxX]
    JG short loc_219A
loc_2176:
    PUSH AX
    PUSH BX
    PUSH CX
    PUSH SI
    PUSH DI
    MOV DX,DI
    MOV DI,AX
    MOV SI,BX
    CALL loc_1ED6
    POP DI
    POP SI
    POP CX
    POP BX
    POP AX
    CMP BYTE PTR [_rasterClipFlags],0h
    JNZ short loc_21AF
    MOV [_lineY2],AX
    MOV [_lineX2],BX
    JMP short loc_21C5
    NOP
loc_219A:
    MOV DX,BP
    SUB AX,AX
    MOV ES,AX
    POP WORD PTR [ES:2h]
    POP WORD PTR [ES:0h]
    PUSH DS
    POP ES
    JMP near ptr loc_1F25
loc_21AF:
    MOV [_lineY1],AX
    MOV [_lineX1],BX
    db 087h, 0CEh
    db 087h, 0EFh
    MOV AL,[_rasterClipFlags]
    MOV BYTE PTR [_rasterClipFlags],0h
    JMP near ptr loc_20F9
loc_21C5:
    SUB AX,AX
    MOV ES,AX
    POP WORD PTR [ES:2h]
    POP WORD PTR [ES:0h]
    PUSH DS
    POP ES
    JMP near ptr loc_1F34
clipAndRasterizeEdgeImpl endp

; Divide-error (INT 0) handler for clipAndRasterizeEdge's near-plane IDIVs
; (seg001 0x21D8; installed via unk_34A88 by clipAndRasterizeEdgeImpl). This stub
; was MISSING from the reconstruction -- the segment ended at 0x21D8 and the
; installed vector pointed at zero-fill past the segment, so an IDIV overflow
; while rasterizing a near-plane edge (common when the ground is banked) jumped
; into garbage and froze/crashed the game. Restored byte-for-byte from the
; original. Same saturate-to-+/-0x7F00 recovery as lineClipDivOverflowStub.
clipRasterDivOverflowStub:
    PUSH BP
    MOV BP,SP
    CMP WORD PTR [BP+2],214Eh                ; which IDIV faulted, by saved IP
    MOV AX,[_clipDivisorY]                      ; dividend hi for the IDIV at 214E
    JZ short crdz_signed
    MOV AX,[_clipDivisorX]                      ; dividend hi for the other IDIV
crdz_signed:
    XOR DX,AX                                ; fold dividend sign into DX
    MOV AX,7F00h                             ; saturated quotient magnitude
    JNS short crdz_store
    NEG AX                                   ; negative quotient
crdz_store:
    ADD WORD PTR [BP+2],4                     ; skip the 4-byte faulting IDIV
    SUB DX,DX                                ; remainder = 0
    POP BP                                   ; 5D
    IRET                                     ; CF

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
