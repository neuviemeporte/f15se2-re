; eghud.asm - the instruments of the head-up display
; Contains _drawHudTapesFar, _setupHudLayoutFar, drawHudTapes, setupHudLayout

.MODEL large

EXTRN _gfxModeUnset:word
EXTRN _ourHeading:word
EXTRN _ourPitch:word
EXTRN _ourRoll:word
EXTRN _altitude:word
EXTRN _currentSpeedKnots:word
EXTRN _pitchLadderVisible:byte
EXTRN _geeLoadMsg:byte
EXTRN _clipMaxX:word
EXTRN _clipMaxY:word
EXTRN _lineX1:word
EXTRN _lineX2:word
EXTRN _lineY1:word
EXTRN _lineY2:word
; HUD tape/sprite descriptor blocks: each field aliases to its byte offset
; within the tapeTextN[11] / tapeSpriteN[15] array.
tapeText0Page equ tapeText0
tapeText0X equ tapeText0 + 8
tapeText0Y equ tapeText0 + 0Ah
tapeText0Font equ tapeText0 + 0Ch
tapeText0ClipTop equ tapeText0 + 0Eh
tapeText0ClipBottom equ tapeText0 + 10h
tapeText1Page equ tapeText1
tapeText1X equ tapeText1 + 8
tapeText1Y equ tapeText1 + 0Ah
tapeText1Font equ tapeText1 + 0Ch
tapeText1ClipX1 equ tapeText1 + 12h
tapeText1ClipX2 equ tapeText1 + 14h
tapeText2Page equ tapeText2
tapeText2X equ tapeText2 + 8
tapeText2Y equ tapeText2 + 0Ah
tapeText2Font equ tapeText2 + 0Ch
tapeText2ClipTop equ tapeText2 + 0Eh
tapeText2ClipX1 equ tapeText2 + 12h
tapeText2ClipX2 equ tapeText2 + 14h
tapeText3Page equ tapeText3
tapeText3X equ tapeText3 + 8
tapeText3Y equ tapeText3 + 0Ah
tapeText3Font equ tapeText3 + 0Ch
tapeSprite0BufPtr equ tapeSprite0
tapeSprite0SrcY equ tapeSprite0 + 4
tapeSprite0Page equ tapeSprite0 + 6
tapeSprite0DstX equ tapeSprite0 + 8
tapeSprite0DstY equ tapeSprite0 + 0Ah
tapeSprite0Width equ tapeSprite0 + 0Ch
tapeSprite0Height equ tapeSprite0 + 0Eh
tapeSprite1BufPtr equ tapeSprite1
tapeSprite1SrcX equ tapeSprite1 + 2
tapeSprite1SrcY equ tapeSprite1 + 4
tapeSprite1Page equ tapeSprite1 + 6
tapeSprite1DstX equ tapeSprite1 + 8
tapeSprite1DstY equ tapeSprite1 + 0Ah
tapeSprite1Width equ tapeSprite1 + 0Ch
tapeSprite1Height equ tapeSprite1 + 0Eh
tapeSprite2BufPtr equ tapeSprite2
tapeSprite2Page equ tapeSprite2 + 6
tapeSprite3BufPtr equ tapeSprite3
tapeSprite3Page equ tapeSprite3 + 6

; External overlay slot calls (far)
EXTRN _gfx_getDisplayPage:PROC
EXTRN _gfx_fillDirty:PROC
EXTRN _gfx_complexRender:PROC
EXTRN _gfx_setDrawColor:PROC
EXTRN _gfx_drawLine:PROC
EXTRN _gfx_nop22:PROC
EXTRN _gfx_blitTransparent:PROC
EXTRN _gfx_copyBlock:PROC
EXTRN _gfx_blitVariant:PROC
EXTRN _gfx_blitCore:PROC
EXTRN _gfx_setBlitOffsetReg:PROC
EXTRN _gfx_drawStringUnclipped:PROC
EXTRN _gfx_setBlitOffset3:PROC
EXTRN _gfx_getPresetOffset1:PROC
EXTRN _gfx_getPresetOffset2:PROC

; External routines in other segments
EXTRN clipLineFar:PROC
EXTRN lookupSineFar:PROC

; External data variables
EXTRN _gfxBufSeg:WORD

PUBLIC videoPageDesc
PUBLIC rungLabelOffsets
PUBLIC tapeText0
PUBLIC tapeText1
PUBLIC tapeText2
PUBLIC tapeText3
PUBLIC tapeSprite0
PUBLIC tapeSprite1
PUBLIC tapeSprite2
PUBLIC tapeSprite3
PUBLIC headingBase
PUBLIC tapeOriginX
PUBLIC tapeCursorBackShift
PUBLIC tapeTickPitch
PUBLIC tapeScaleShift
PUBLIC speedTapeTickStep
PUBLIC altTapeTickStep
PUBLIC headingPixPerDeg
PUBLIC compassWrapLimit
PUBLIC headingModulus
PUBLIC headingWrapOffset
PUBLIC pitchVtxX0
PUBLIC pitchVtxX1
PUBLIC pitchVtxX2
PUBLIC pitchVtxX3
PUBLIC pitchRungVStep
PUBLIC pitchCenterY
PUBLIC pitchDrawX
PUBLIC pitchDrawY
PUBLIC pitchLabelY
PUBLIC pitchLabelX
PUBLIC pitchBlitOfs
PUBLIC pitchClipMaxX
PUBLIC pitchClipMaxY
PUBLIC geeReadoutX
PUBLIC _halfScaleRender
PUBLIC altRemainder
PUBLIC compassScrollIdx
PUBLIC compassDrawX
PUBLIC tapeRenderX
PUBLIC compassMarkerPhase
PUBLIC tapePageCounter
PUBLIC _hudDrawnFlag
PUBLIC speedLabelBuf
PUBLIC speedLabelHi
PUBLIC tapeRenderMode
PUBLIC altLabelBuf
PUBLIC tapeDigitStrip
PUBLIC compassTapeBuf
PUBLIC tapeColumn
PUBLIC tapeChar
PUBLIC tapeCursorX
PUBLIC tapeSegmentCount
PUBLIC pitchLabelTable
PUBLIC tapeDrawStr
PUBLIC tapeDrawStrY
PUBLIC tapeRollOfsB0
PUBLIC tapeRollOfsB1
PUBLIC tapeRollOfsB2
PUBLIC tapeRollOfsB3
PUBLIC tapeRollOfsA0
PUBLIC tapeRollOfsA1
PUBLIC tapeRollOfsA2
PUBLIC tapeRollOfsA3

.DATA

; drawing parameters for the page in video memory, and a pointer to them, not used
videoPageDesc dw 0A000h, 1, 0, 0Fh, 0, 0, 0, 0, 0, 0, 0
    dw DGROUP:videoPageDesc
; Where to place a label next to the end of a rung of the pitch ladder, for 64 steps of
; roll: x and y, then the same for the wider labels below the horizon
rungLabelOffsets dw 2, 2, 2, 2, 2, 1, 1, 1, 0, 0, 0, 0, -1, -1, -2, -2
    dw -3, -4, -4, -5, -5, -6, -6, -7, -7, -8, -8, -8, -9, -9, -9, -9
    dw -9, -9, -9, -9, -9, -8, -8, -8, -7, -7, -6, -6, -5, -5, -4, -4
    dw -3, -2, -2, -1, -1, 0, 0, 0, 0, 1, 1, 1, 2, 2, 2, 2
    dw -1, -2, -2, -3, -3, -4, -4, -5, -5, -6, -6, -6, -7, -7, -7, -7
    dw -7, -7, -7, -7, -7, -6, -6, -6, -5, -5, -4, -4, -3, -3, -2, -2
    dw -1, 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 3, 4, 4, 4, 4
    dw 4, 4, 4, 4, 4, 3, 3, 3, 2, 2, 1, 1, 0, 0, 0, 0
    dw 0, 0, 0, 0, 0, 0, 0, 0, -1, -1, -2, -2, -3, -3, -4, -4
    dw -5, -6, -6, -7, -7, -8, -8, -9, -9, -10, -10, -10, -11, -11, -11, -11
    dw -11, -11, -11, -11, -11, -10, -10, -10, -9, -9, -8, -8, -7, -7, -6, -6
    dw -5, -4, -4, -3, -3, -2, -2, -1, -1, 0, 0, 0, 0, 0, 0, 0
    dw -1, -2, -2, -3, -3, -4, -4, -5, -5, -6, -6, -6, -7, -7, -7, -7
    dw -7, -7, -7, -7, -7, -6, -6, -6, -5, -5, -4, -4, -3, -3, -2, -2
    dw -1, 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 3, 4, 4, 4, 4
    dw 4, 4, 4, 4, 4, 3, 3, 3, 2, 2, 1, 1, 0, 0, 0, 0
; Parameters for the text on the instruments: page, 2, color, 0, x, y, font, and the
; area to draw in. setupHudLayout changes the positions.
tapeText0 dw 0, 2, 0Fh, 0, 0, 0, 0, 40h, 5Eh, 0, 140h
tapeText1 dw 0, 2, 0Fh, 0, 0, 0Ah, 0, 0, 0C8h, 5Ah, 0E6h
tapeText2 dw 0, 2, 7, 0, 0, 0, 0, 14h, 5Fh, 4Eh, 0F1h
tapeText3 dw 0, 2, 0Fh, 0, 0, 10h, 0, 14h, 6Bh, 4Eh, 186h
; Parameters for sprites: buffer, position in it, page, x, y, width, height and flags
tapeSprite0 dw 0, 0, 0, 0, 5Ah, 10h, 8Dh, 3, 0, 0C7h, 0, 136h, 0F01h, 7, 7
tapeSprite1 dw 0, 0, 29h, 0, 93h, 2Eh, 19h, 11h, 0, 0C7h, 0, 136h, 0F01h, 7, 7
tapeSprite2 dw 0, 0B8h, 10h, 0, 9Fh, 1Eh, 18h, 10h, 0, 0C7h, 0, 13Fh, 0D09h, 0Fh, 0Fh
tapeSprite3 dw 0, 0B8h, 10h, 0, 0A7h, 1Eh, 18h, 10h, 0, 0C7h, 0, 13Fh, 0D09h, 7, 7
; Layout, set by setupHudLayout
headingBase db 6Dh
tapeOriginX dw 97
tapeCursorBackShift db 8
tapeTickPitch dw 10
tapeScaleShift db 0
speedTapeTickStep dw 98
altTapeTickStep dw 255
headingPixPerDeg dw 45
compassWrapLimit dw 248
headingModulus dw 0
headingWrapOffset dw 0
pitchVtxX0 dw -60
pitchVtxX1 dw -15
pitchVtxX2 dw 16
pitchVtxX3 dw 60
pitchRungVStep dw 52
pitchCenterY db 0
pitchDrawX dw 79
pitchDrawY dw 36
pitchLabelY dw 56
pitchLabelX dw 159
pitchBlitOfs dw 0
pitchClipMaxX dw 0
pitchClipMaxY dw 0
geeReadoutX dw 0
_halfScaleRender db 0
altRemainder dw 0
compassScrollIdx dw 0
compassDrawX dw 0
tapeRenderX dw 0
compassMarkerPhase db 0
tapePageCounter db 0
_hudDrawnFlag db 0
; text of labels, built while drawing
speedLabelBuf dw 0
speedLabelHi dw '00'
    db 0
tapeRenderMode db 0
altLabelBuf dw 0, 'K'
; Digits of the speed and altitude tapes. The numbers at the end of this are also the
; start of the ones for the compass.
tapeDigitStrip db 0, '00', 0, '900', 0
    db ' 0 0 1 1 2 2 3 3 4 4'
    db ' 5 5 6 6 7 7 8 8 9 9'
    db '10101111121213131414'
    db '15151616171718181919'
    db '00500050005000500050'
    db '00500050005000500050'
    db '00500050005000500050'
    db '00500050005000500050'
    db ' 0 1 2 3'
compassTapeBuf db ' 4 5 6 7 8 910111213'
    db '14151617181920212223'
    db '24252627282930313233'
    db '34353637383940414243'
    db '44454647484950515253'
    db '54555657585960616263'
    db '646566676869'
    db '000', 0
    db '   ', 0
    db '045', 0
    db '   ', 0
    db '090', 0
    db '   ', 0
    db '135', 0
    db '   ', 0
    db '180', 0
    db '   ', 0
    db '225', 0
    db '   ', 0
    db '270', 0
    db '   ', 0
    db '315', 0
    db '   ', 0
; pixels to the next tick
    dw 27, 24, 21, 18, 15, 12, 9, 6, 3, 0
    dw 32, 30, 36, 34, 15, 12, 9, 6, 3, 0
; ends of the rungs of the pitch ladder: 56 x and 56 y
    dw 112 dup(0)
    db 28 dup(0) ; how many of them are visible
    db 28 dup(0) ; where they start
tapeColumn db 0
tapeChar db 0
tapeCursorX dw 0
tapeSegmentCount dw 0
pitchLabelTable db '-70', 0
    db '-80', 0
    db '-90', 0
    db '-80', 0
    db '-70', 0
    db '-60', 0
    db '-50', 0
    db '-40', 0
    db '-30', 0
    db '-20', 0
    db '-10', 0
    db '00', 0, 0
    db '10', 0, 0
    db '20', 0, 0
    db '30', 0, 0
    db '40', 0, 0
    db '50', 0, 0
    db '60', 0, 0
    db '70', 0, 0
    db '80', 0, 0
    db '90', 0, 0
    db '80', 0, 0
    db '70', 0, 0
tapeDrawStr dw 0
tapeDrawStrY dw 0
tapeRollOfsB0 dw 0
tapeRollOfsB1 dw 0
tapeRollOfsB2 dw 0
tapeRollOfsB3 dw 0
tapeRollOfsA0 dw 0
tapeRollOfsA1 dw 0
tapeRollOfsA2 dw 0
tapeRollOfsA3 dw 0

; joystick.asm is in this segment too
JOYSTICK_TEXT SEGMENT WORD PUBLIC 'CODE'
ASSUME CS:JOYSTICK_TEXT, DS:DGROUP, SS:DGROUP

; offset 0x000A
    PUBLIC _drawHudTapesFar
_drawHudTapesFar proc far
    call drawHudTapes
    retf
_drawHudTapesFar endp

; offset 0x000E
    PUBLIC _setupHudLayoutFar
_setupHudLayoutFar proc far
    call setupHudLayout
    retf
_setupHudLayoutFar endp

; offset 0x0012, not used
; Lays out the instruments for the current halfScaleRender, without setting it back
    PUBLIC _updateHudLayoutFar
_updateHudLayoutFar proc far
    call updateHudLayout
    retf
_updateHudLayoutFar endp

; offset 0x0016
    PUBLIC drawHudTapes
drawHudTapes proc near
    call far ptr _gfx_getDisplayPage
    sub AH,AH
    mov [tapeText0Page],AX
    mov [tapeText1Page],AX
    mov [tapeText2Page],AX
    mov [tapeText3Page],AX
    mov [tapeSprite1Page],AX
    mov [tapeSprite0Page],AX
    mov [tapeSprite3Page],AX
    mov [tapeSprite2Page],AX
    mov BP,offset DGROUP:tapeText0Page
    mov AX,[_currentSpeedKnots]
    mov DH,32h
    div DH
    mov DL,AL
    dec DL
    mov CL,byte ptr [tapeScaleShift]
    db 086h, 0C4h ; xchg al,ah
    sub AH,AH
    shl AX,CL
    mov DH,5h
    div DH
    add AL,byte ptr [tapeOriginX]
    mov byte ptr [tapeText0Y],AL
    mov byte ptr [tapeRenderMode],DL
    sub AL,byte ptr [tapeCursorBackShift]
    mov byte ptr [tapeRenderX],AL
    shl DL,1h
    sub DH,DH
    mov DI,DX
    mov byte ptr [tapePageCounter],4h
loc_21a7_006e:
    mov AL,byte ptr [tapeTickPitch]
    sub byte ptr [tapeText0Y],AL
    mov AX,[speedTapeTickStep]
    mov [tapeText0X],AX
    cmp DI,28h
    jc loc_21a7_008f
    sub DI,DI
    dec byte ptr [tapePageCounter]
    mov AX,[tapeTickPitch]
    sub word ptr [tapeRenderX],AX
    jmp loc_21a7_006e
loc_21a7_008f:
    mov AX,word ptr [DI+offset DGROUP:tapeDigitStrip+8h]
    mov [speedLabelBuf],AX
    mov AX,word ptr [DI+offset DGROUP:tapeDigitStrip+58h]
    mov [speedLabelHi],AX
    mov BX,offset DGROUP:speedLabelBuf
    push DI
    call far ptr _gfx_fillDirty
    pop DI
    inc DI
    inc DI
    dec byte ptr [tapePageCounter]
    jnz loc_21a7_006e
    mov SI,0h
    mov BX,word ptr [tapeRenderX]
    mov CL,byte ptr [_halfScaleRender]
    mov DL,byte ptr [tapeRenderMode]
    call far ptr _gfx_complexRender
    mov AH,0Fh
    call far ptr _gfx_setDrawColor
    cmp byte ptr [_halfScaleRender],0h
    jz loc_21a7_0107
    mov AX,7Ah
    mov CX,7Ch
    mov BX,52h
    mov DX,52h
    call far ptr _gfx_drawLine
    mov AX,0C4h
    mov CX,0C6h
    mov BX,52h
    mov DX,52h
    call far ptr _gfx_drawLine
    mov AX,9Fh
    mov CX,9Fh
    mov BX,43h
    mov DX,44h
    call far ptr _gfx_drawLine
    jmp loc_21a7_013a
    db 90h
loc_21a7_0107:
    mov AX,49h
    mov CX,4Ch
    mov BX,38h
    mov DX,38h
    call far ptr _gfx_drawLine
    mov AX,0F3h
    mov CX,0F6h
    mov BX,38h
    mov DX,38h
    call far ptr _gfx_drawLine
    mov AX,9Fh
    mov CX,9Fh
    mov BX,14h
    mov DX,16h
    call far ptr _gfx_drawLine
loc_21a7_013a:
    call far ptr _gfx_nop22
    mov AX,[_altitude]
    sub DX,DX
    mov CX,3E8h
    div CX
    mov BX,AX
    dec BX
    mov AX,DX
    mov word ptr [altRemainder],DX
    sub DX,DX
    mov CL,byte ptr [tapeScaleShift]
    shl AX,CL
    mov CX,64h
    div CX
    shl BX,1h
    mov DI,BX
    mov BP,offset DGROUP:tapeText0Page
    mov byte ptr [tapePageCounter],4h
    cmp DI,0h
    jge loc_21a7_01e6
    mov AX,[altRemainder]
    mov DH,64h
    div DH
    mov DL,AL
    dec DL
    mov CL,byte ptr [tapeScaleShift]
    db 086h, 0C4h ; xchg al,ah
    sub AH,AH
    shl AX,CL
    mov DH,0Ah
    div DH
    add AL,byte ptr [tapeOriginX]
    mov byte ptr [tapeText0Y],AL
    mov byte ptr [tapeRenderMode],DL
    sub AL,byte ptr [tapeCursorBackShift]
    mov byte ptr [tapeRenderX],AL
    shl DL,1h
    sub DH,DH
    mov DI,DX
loc_21a7_01a1:
    mov AL,byte ptr [tapeTickPitch]
    sub byte ptr [tapeText0Y],AL
    mov AX,[altTapeTickStep]
    mov [tapeText0X],AX
    cmp DI,28h
    jc loc_21a7_01c2
    sub DI,DI
    dec byte ptr [tapePageCounter]
    mov AX,[tapeTickPitch]
    sub word ptr [tapeRenderX],AX
    jmp loc_21a7_01a1
loc_21a7_01c2:
    mov AL,byte ptr [DI+offset DGROUP:tapeDigitStrip+0A9h]
    mov [tapeDigitStrip],AL
    mov BX,offset DGROUP:tapeDigitStrip
    push DI
    call far ptr _gfx_fillDirty
    pop DI
    inc DI
    inc DI
    dec byte ptr [tapePageCounter]
    jz loc_21a7_022a
    cmp DI,14h
    jc loc_21a7_01a1
    mov DI,2h
    jmp loc_21a7_01f9
    db 90h
loc_21a7_01e6:
    add AX,word ptr [tapeOriginX]
    mov [tapeText0Y],AX
    mov byte ptr [tapeRenderMode],2h
    sub AL,byte ptr [tapeCursorBackShift]
    mov byte ptr [tapeRenderX],AL
loc_21a7_01f9:
    mov AL,byte ptr [tapeTickPitch]
    sub byte ptr [tapeText0Y],AL
    mov AX,[altTapeTickStep]
    mov [tapeText0X],AX
    cmp DI,0h
    jnz loc_21a7_0211
    mov BX,offset DGROUP:tapeDigitStrip+4
    jmp loc_21a7_021b
    db 90h
loc_21a7_0211:
    mov AX,word ptr [DI+offset DGROUP:tapeDigitStrip+0A8h]
    mov [altLabelBuf],AX
    mov BX,offset DGROUP:altLabelBuf
loc_21a7_021b:
    push DI
    call far ptr _gfx_fillDirty
    pop DI
    inc DI
    inc DI
    dec byte ptr [tapePageCounter]
    jnz loc_21a7_01f9
loc_21a7_022a:
    mov SI,2h
    mov BX,word ptr [tapeRenderX]
    mov CL,byte ptr [_halfScaleRender]
    mov DL,byte ptr [tapeRenderMode]
    call far ptr _gfx_complexRender
    mov AX,[_ourHeading]
    sub AX,2000h
    mov DL,AH
    and AX,1F80h
    shl AX,1h
    db 086h, 0C4h ; xchg al,ah
    mov DH,byte ptr [headingPixPerDeg]
    mul DH
    shr AX,1h
    shr AX,1h
    shr AX,1h
    shr AX,1h
    shr AX,1h
    shr AX,1h
    mov [compassMarkerPhase],AL
    db 086h, 0C4h ; xchg al,ah
    mov AL,[headingBase]
    sub AL,AH
    sub AH,AH
    mov [compassDrawX],AX
    mov [tapeText1X],AX
    sub DH,DH
    shr DX,1h
    shr DX,1h
    and DX,38h
    mov word ptr [compassScrollIdx],DX
    mov BX,offset DGROUP:compassTapeBuf+132
    add BX,DX
    mov BP,offset DGROUP:tapeText1Page
    call far ptr _gfx_blitTransparent
    mov BX,offset DGROUP:compassTapeBuf+132
    add word ptr [compassScrollIdx],8h
    and word ptr [compassScrollIdx],3Fh
    add BX,word ptr [compassScrollIdx]
    mov AX,[compassDrawX]
    add AX,word ptr [headingPixPerDeg]
    mov [compassDrawX],AX
    mov [tapeText1X],AX
    call far ptr _gfx_copyBlock
    mov BX,offset DGROUP:compassTapeBuf+132
    add word ptr [compassScrollIdx],8h
    and word ptr [compassScrollIdx],3Fh
    add BX,word ptr [compassScrollIdx]
    mov AX,[compassDrawX]
    add AX,word ptr [headingPixPerDeg]
    mov [compassDrawX],AX
    mov [tapeText1X],AX
    call far ptr _gfx_copyBlock
    mov AX,[compassWrapLimit]
    cmp word ptr [compassDrawX],AX
    jnc loc_21a7_0351
    mov BX,offset DGROUP:compassTapeBuf+132
    add word ptr [compassScrollIdx],8h
    and word ptr [compassScrollIdx],3Fh
    add BX,word ptr [compassScrollIdx]
    mov AX,word ptr [BX]
    mov word ptr [BX+4h],AX
    mov AX,word ptr [BX+2h]
    mov word ptr [BX+6h],AX
    add BX,4h
    mov AX,[compassDrawX]
    add AX,word ptr [headingPixPerDeg]
    mov [compassDrawX],AX
    mov [tapeText1X],AX
    call far ptr _gfx_blitVariant
    mov AL,[compassMarkerPhase]
    sub AH,AH
    mov DL,byte ptr [headingModulus]
    div DL
    db 086h, 0C4h ; xchg al,ah
    sub AH,AH
    test word ptr [_ourHeading],2000h
    jz loc_21a7_0326
    add AX,word ptr [headingWrapOffset]
loc_21a7_0326:
    cmp AX,word ptr [headingModulus]
    jl loc_21a7_0330
    sub AX,word ptr [headingModulus]
loc_21a7_0330:
    mov DI,AX
    shl DI,1h
    cmp byte ptr [_halfScaleRender],1h
    jnz loc_21a7_0342
    mov AX,word ptr [DI+offset DGROUP:compassTapeBuf+0D8h]
    jmp loc_21a7_0346
    db 90h
loc_21a7_0342:
    mov AX,word ptr [DI+offset DGROUP:compassTapeBuf+0C4h]
loc_21a7_0346:
    mov [tapeSprite0SrcY],AX
    mov BP,offset DGROUP:tapeSprite0BufPtr
    call far ptr _gfx_blitCore
loc_21a7_0351:
    cmp byte ptr [_halfScaleRender],0h
    jz loc_21a7_035b
    jmp loc_21a7_03dc
loc_21a7_035b:
    mov AX,2Eh
    mov CX,2Eh
    mov BX,60h
    mov DX,0Fh
    call far ptr _gfx_drawLine
    mov AX,112h
    mov CX,112h
    mov BX,60h
    mov DX,0Fh
    call far ptr _gfx_drawLine
    mov AH,8h
    call far ptr _gfx_setDrawColor
    mov AX,2Dh
    mov CX,2Dh
    mov BX,60h
    mov DX,0Fh
    call far ptr _gfx_drawLine
    mov AX,113h
    mov CX,113h
    mov BX,60h
    mov DX,0Fh
    call far ptr _gfx_drawLine
    mov AX,113h
    mov CX,0E8h
    mov BX,0Fh
    mov DX,3h
    call far ptr _gfx_drawLine
    mov AX,0E8h
    mov CX,5Ah
    mov BX,3h
    mov DX,3h
    call far ptr _gfx_drawLine
    mov AX,2Dh
    mov CX,59h
    mov BX,0Fh
    mov DX,3h
    call far ptr _gfx_drawLine
    jmp loc_21a7_045a
    db 90h
loc_21a7_03dc:
    mov AX,67h
    mov CX,67h
    mov BX,60h
    mov DX,3Fh
    call far ptr _gfx_drawLine
    mov AX,0D9h
    mov CX,0D9h
    mov BX,60h
    mov DX,3Fh
    call far ptr _gfx_drawLine
    mov AH,8h
    call far ptr _gfx_setDrawColor
    mov AX,66h
    mov CX,66h
    mov BX,60h
    mov DX,3Fh
    call far ptr _gfx_drawLine
    mov AX,0DAh
    mov CX,0DAh
    mov BX,60h
    mov DX,3Fh
    call far ptr _gfx_drawLine
    mov AX,0D9h
    mov CX,0C4h
    mov BX,3Fh
    mov DX,39h
    call far ptr _gfx_drawLine
    mov AX,0C4h
    mov CX,7Ch
    mov BX,39h
    mov DX,39h
    call far ptr _gfx_drawLine
    mov AX,7Ch
    mov CX,67h
    mov BX,39h
    mov DX,3Fh
    call far ptr _gfx_drawLine
loc_21a7_045a:
    call far ptr _gfx_nop22
    cmp byte ptr [_hudDrawnFlag],0h
    jz loc_21a7_046e
    mov BP,offset DGROUP:tapeSprite1BufPtr
    call far ptr _gfx_blitCore
loc_21a7_046e:
    mov BX,offset _geeLoadMsg
    mov BP,offset DGROUP:tapeText3Page
    mov AX,[geeReadoutX]
    mov [tapeText3X],AX
    call far ptr _gfx_copyBlock
    mov AX,[_ourPitch]
    db 03Dh, 000h, 000h ; cmp AX,0 (force imm16 encoding)
    jge loc_21a7_0489
    neg AX
loc_21a7_0489:
    shr AX,1h
    shr AX,1h
    shr AX,1h
    shr AX,1h
    shr AX,1h
    shr AX,1h
    mov BX,168h
    mul BX
    mov AL,AH
    mov AH,DL
    mov BL,28h
    div BL
    mov CH,AL
    mov AL,AH
    sub AH,AH
    mov BH,byte ptr [pitchRungVStep]
    mul BH
    mov BX,28h
    mov DX,0h
    div BX
    cmp word ptr [_ourPitch],0h
    jge loc_21a7_04c5
    mov AH,byte ptr [pitchRungVStep]
    sub AH,AL
    db 086h, 0E0h ; xchg ah,al
loc_21a7_04c5:
    add AL,byte ptr [pitchCenterY]
    sub AH,AH
    mov BX,AX
    cmp word ptr [_ourPitch],0h
    jge loc_21a7_04d8
    neg CH
    dec CH
loc_21a7_04d8:
    mov AL,CH
    cbw
    db 02Dh, 002h, 000h ; sub AX,2 (force imm16 encoding)
    mov [tapeCursorX],AX
    mov DX,AX
    mov CL,5h
    mov DI,0h
    mov SI,DI
    mov CH,0h
loc_21a7_04ec:
    cmp DL,9h
    jz loc_21a7_0504
    jg loc_21a7_0507
    cmp DL,0F7h
    jz loc_21a7_050d
    jl loc_21a7_050a
    cmp DL,0h
    jz loc_21a7_050d
    jg loc_21a7_0564
    jmp loc_21a7_06d2
loc_21a7_0504:
    jmp loc_21a7_061c
loc_21a7_0507:
    jmp loc_21a7_05c0
loc_21a7_050a:
    jmp loc_21a7_0660
loc_21a7_050d:
    mov AX,[pitchVtxX0]
    mov word ptr [DI+offset DGROUP:compassTapeBuf+0ECh],AX
    mov AX,[pitchVtxX1]
    mov word ptr [DI+offset DGROUP:compassTapeBuf+0EEh],AX
    mov AX,[pitchVtxX2]
    mov word ptr [DI+offset DGROUP:compassTapeBuf+0F0h],AX
    mov AX,[pitchVtxX3]
    mov word ptr [DI+offset DGROUP:compassTapeBuf+0F2h],AX
    mov word ptr [DI+offset DGROUP:compassTapeBuf+15Ch],BX
    mov word ptr [DI+offset DGROUP:compassTapeBuf+15Eh],BX
    mov word ptr [DI+offset DGROUP:compassTapeBuf+160h],BX
    mov word ptr [DI+offset DGROUP:compassTapeBuf+162h],BX
    mov byte ptr [SI+offset DGROUP:compassTapeBuf+1CCh],1h
    mov byte ptr [SI+offset DGROUP:compassTapeBuf+1CDh],1h
    mov word ptr [SI+offset DGROUP:compassTapeBuf+1E8h],DI
    add DI,6h
    mov word ptr [SI+offset DGROUP:compassTapeBuf+1E9h],DI
    add DI,2h
    add SI,2h
    sub BX,word ptr [pitchRungVStep]
    add CH,2h
    inc DL
    dec CL
    jnz loc_21a7_04ec
    jmp loc_21a7_0741
loc_21a7_0564:
    mov AX,[pitchVtxX0]
    mov word ptr [DI+offset DGROUP:compassTapeBuf+0ECh],AX
    mov word ptr [DI+offset DGROUP:compassTapeBuf+0EEh],AX
    mov AX,[pitchVtxX3]
    mov word ptr [DI+offset DGROUP:compassTapeBuf+0F0h],AX
    mov word ptr [DI+offset DGROUP:compassTapeBuf+0F2h],AX
    mov word ptr [DI+offset DGROUP:compassTapeBuf+15Eh],BX
    mov word ptr [DI+offset DGROUP:compassTapeBuf+160h],BX
    mov AX,BX
    db 005h, 005h, 000h ; add AX,5 (force imm16 encoding)
    mov word ptr [DI+offset DGROUP:compassTapeBuf+15Ch],AX
    mov word ptr [DI+offset DGROUP:compassTapeBuf+162h],AX
    mov byte ptr [SI+offset DGROUP:compassTapeBuf+1CCh],3h
    mov byte ptr [SI+offset DGROUP:compassTapeBuf+1CDh],0h
    add DI,2h
    mov word ptr [SI+offset DGROUP:compassTapeBuf+1E8h],DI
    add DI,2h
    mov word ptr [SI+offset DGROUP:compassTapeBuf+1E9h],DI
    add DI,4h
    add SI,2h
    sub BX,word ptr [pitchRungVStep]
    add CH,3h
    inc DL
    dec CL
    jnz loc_21a7_05bd
    jmp loc_21a7_0741
loc_21a7_05bd:
    jmp loc_21a7_04ec
loc_21a7_05c0:
    mov AX,[pitchVtxX0]
    mov word ptr [DI+offset DGROUP:compassTapeBuf+0ECh],AX
    mov word ptr [DI+offset DGROUP:compassTapeBuf+0EEh],AX
    mov AX,[pitchVtxX3]
    mov word ptr [DI+offset DGROUP:compassTapeBuf+0F0h],AX
    mov word ptr [DI+offset DGROUP:compassTapeBuf+0F2h],AX
    mov word ptr [DI+offset DGROUP:compassTapeBuf+15Eh],BX
    mov word ptr [DI+offset DGROUP:compassTapeBuf+160h],BX
    mov AX,BX
    db 02Dh, 005h, 000h ; sub AX,5 (force imm16 encoding)
    mov word ptr [DI+offset DGROUP:compassTapeBuf+15Ch],AX
    mov word ptr [DI+offset DGROUP:compassTapeBuf+162h],AX
    mov byte ptr [SI+offset DGROUP:compassTapeBuf+1CCh],3h
    mov byte ptr [SI+offset DGROUP:compassTapeBuf+1CDh],0h
    add DI,2h
    mov word ptr [SI+offset DGROUP:compassTapeBuf+1E8h],DI
    add DI,2h
    mov word ptr [SI+offset DGROUP:compassTapeBuf+1E9h],DI
    add DI,4h
    add SI,2h
    sub BX,word ptr [pitchRungVStep]
    add CH,3h
    inc DL
    dec CL
    jnz loc_21a7_0619
    jmp loc_21a7_0741
loc_21a7_0619:
    jmp loc_21a7_04ec
loc_21a7_061c:
    mov AX,[pitchVtxX0]
    mov word ptr [DI+offset DGROUP:compassTapeBuf+0ECh],AX
    mov AX,[pitchVtxX3]
    mov word ptr [DI+offset DGROUP:compassTapeBuf+0EEh],AX
    mov word ptr [DI+offset DGROUP:compassTapeBuf+15Ch],BX
    mov word ptr [DI+offset DGROUP:compassTapeBuf+15Eh],BX
    mov byte ptr [SI+offset DGROUP:compassTapeBuf+1CCh],1h
    mov byte ptr [SI+offset DGROUP:compassTapeBuf+1CDh],0h
    mov word ptr [SI+offset DGROUP:compassTapeBuf+1E8h],DI
    add DI,2h
    mov word ptr [SI+offset DGROUP:compassTapeBuf+1E9h],DI
    add DI,2h
    add SI,2h
    sub BX,word ptr [pitchRungVStep]
    add CH,1h
    inc DL
    dec CL
    jnz loc_21a7_065d
    jmp loc_21a7_0741
loc_21a7_065d:
    jmp loc_21a7_04ec
loc_21a7_0660:
    mov AX,[pitchVtxX0]
    mov word ptr [DI+offset DGROUP:compassTapeBuf+0ECh],AX
    mov word ptr [DI+offset DGROUP:compassTapeBuf+0EEh],AX
    mov AX,[pitchVtxX1]
    mov word ptr [DI+offset DGROUP:compassTapeBuf+0F0h],AX
    mov AX,[pitchVtxX2]
    mov word ptr [DI+offset DGROUP:compassTapeBuf+0F2h],AX
    mov AX,[pitchVtxX3]
    mov word ptr [DI+offset DGROUP:compassTapeBuf+0F4h],AX
    mov word ptr [DI+offset DGROUP:compassTapeBuf+0F6h],AX
    mov word ptr [DI+offset DGROUP:compassTapeBuf+15Eh],BX
    mov word ptr [DI+offset DGROUP:compassTapeBuf+160h],BX
    mov word ptr [DI+offset DGROUP:compassTapeBuf+162h],BX
    mov word ptr [DI+offset DGROUP:compassTapeBuf+164h],BX
    mov AX,BX
    db 005h, 005h, 000h ; add AX,5 (force imm16 encoding)
    mov word ptr [DI+offset DGROUP:compassTapeBuf+15Ch],AX
    mov word ptr [DI+offset DGROUP:compassTapeBuf+166h],AX
    mov byte ptr [SI+offset DGROUP:compassTapeBuf+1CCh],2h
    mov byte ptr [SI+offset DGROUP:compassTapeBuf+1CDh],2h
    add DI,2h
    mov word ptr [SI+offset DGROUP:compassTapeBuf+1E8h],DI
    add DI,6h
    mov word ptr [SI+offset DGROUP:compassTapeBuf+1E9h],DI
    add DI,4h
    add SI,2h
    sub BX,word ptr [pitchRungVStep]
    add CH,4h
    inc DL
    dec CL
    jnz loc_21a7_06cf
    jmp loc_21a7_0741
    db 90h
loc_21a7_06cf:
    jmp loc_21a7_04ec
loc_21a7_06d2:
    mov AX,[pitchVtxX0]
    mov word ptr [DI+offset DGROUP:compassTapeBuf+0ECh],AX
    mov word ptr [DI+offset DGROUP:compassTapeBuf+0EEh],AX
    mov AX,[pitchVtxX1]
    mov word ptr [DI+offset DGROUP:compassTapeBuf+0F0h],AX
    mov AX,[pitchVtxX2]
    mov word ptr [DI+offset DGROUP:compassTapeBuf+0F2h],AX
    mov AX,[pitchVtxX3]
    mov word ptr [DI+offset DGROUP:compassTapeBuf+0F4h],AX
    mov word ptr [DI+offset DGROUP:compassTapeBuf+0F6h],AX
    mov word ptr [DI+offset DGROUP:compassTapeBuf+15Eh],BX
    mov word ptr [DI+offset DGROUP:compassTapeBuf+160h],BX
    mov word ptr [DI+offset DGROUP:compassTapeBuf+162h],BX
    mov word ptr [DI+offset DGROUP:compassTapeBuf+164h],BX
    mov AX,BX
    db 02Dh, 005h, 000h ; sub AX,5 (force imm16 encoding)
    mov word ptr [DI+offset DGROUP:compassTapeBuf+15Ch],AX
    mov word ptr [DI+offset DGROUP:compassTapeBuf+166h],AX
    mov byte ptr [SI+offset DGROUP:compassTapeBuf+1CCh],2h
    mov byte ptr [SI+offset DGROUP:compassTapeBuf+1CDh],2h
    add DI,2h
    mov word ptr [SI+offset DGROUP:compassTapeBuf+1E8h],DI
    add DI,6h
    mov word ptr [SI+offset DGROUP:compassTapeBuf+1E9h],DI
    add DI,4h
    add SI,2h
    sub BX,word ptr [pitchRungVStep]
    add CH,4h
    inc DL
    dec CL
    jz loc_21a7_0741
    jmp loc_21a7_04ec
loc_21a7_0741:
    mov byte ptr [tapeChar],CH
    sub DI,2h
    mov BX,word ptr [_ourRoll]
    neg BX
    add BX,4000h
    call far ptr lookupSineFar
    mov BP,BX
    mov BX,word ptr [_ourRoll]
    neg BX
    call far ptr lookupSineFar
loc_21a7_0764:
    mov AX,BP
    imul word ptr [DI+offset DGROUP:compassTapeBuf+0ECh]
    shl AX,1h
    rcl DX,1h
    mov SI,DX
    mov AX,BP
    imul word ptr [DI+offset DGROUP:compassTapeBuf+15Ch]
    push BX
    push CX
    mov BX,AX
    mov CX,DX
    shl AX,1h
    rcl DX,1h
    add AX,BX
    adc DX,CX
    sar DX,1h
    pop CX
    pop BX
    mov CX,DX
    mov AX,BX
    imul word ptr [DI+offset DGROUP:compassTapeBuf+15Ch]
    shl AX,1h
    rcl DX,1h
    sub SI,DX
    mov AX,BX
    imul word ptr [DI+offset DGROUP:compassTapeBuf+0ECh]
    push BX
    push CX
    mov BX,AX
    mov CX,DX
    shl AX,1h
    rcl DX,1h
    add AX,BX
    adc DX,CX
    sar DX,1h
    pop CX
    pop BX
    add CX,DX
    mov word ptr [DI+offset DGROUP:compassTapeBuf+0ECh],SI
    mov word ptr [DI+offset DGROUP:compassTapeBuf+15Ch],CX
    sub DI,2h
    jns loc_21a7_0764
    push word ptr [_clipMaxX]
    push word ptr [_clipMaxY]
    cmp byte ptr [_pitchLadderVisible],0h
    jnz loc_21a7_07cf
    jmp loc_21a7_0993
loc_21a7_07cf:
    mov AH,7h
    cmp byte ptr [_gfxModeUnset],0h
    jz loc_21a7_07da
    mov AH,0h
loc_21a7_07da:
    call far ptr _gfx_setDrawColor
    mov AX,[pitchBlitOfs]
    call far ptr _gfx_setBlitOffsetReg
    mov AX,[pitchClipMaxX]
    mov [_clipMaxX],AX
    mov AX,[pitchClipMaxY]
    mov [_clipMaxY],AX
    mov DI,0h
    mov SI,DI
    mov byte ptr [tapeColumn],0h
loc_21a7_07fd:
    mov AX,word ptr [DI+offset DGROUP:compassTapeBuf+0ECh]
    add AX,word ptr [pitchDrawX]
    mov [_lineX1],AX
    mov AX,word ptr [DI+offset DGROUP:compassTapeBuf+15Ch]
    add AX,word ptr [pitchDrawY]
    mov word ptr [_lineY1],AX
    mov AX,word ptr [DI+offset DGROUP:compassTapeBuf+0EEh]
    add AX,word ptr [pitchDrawX]
    mov [_lineX2],AX
    mov AX,word ptr [DI+offset DGROUP:compassTapeBuf+15Eh]
    add AX,word ptr [pitchDrawY]
    mov word ptr [_lineY2],AX
    push DI
    push SI
    call far ptr clipLineFar
    pop SI
    pop DI
    add DI,2h
    inc byte ptr [tapeColumn]
    dec byte ptr [SI+offset DGROUP:compassTapeBuf+1CCh]
    jnz loc_21a7_07fd
    add DI,2h
    inc SI
    cmp byte ptr [SI+offset DGROUP:compassTapeBuf+1CCh],0h
    jnz loc_21a7_084b
    inc SI
loc_21a7_084b:
    mov BL,byte ptr [tapeChar]
    cmp byte ptr [tapeColumn],BL
    jl loc_21a7_07fd
    call far ptr _gfx_nop22
    add word ptr [tapeCursorX],0Bh
    mov SI,0h
    mov word ptr [tapeSegmentCount],5h
    mov BP,offset DGROUP:tapeText2Page
    mov AX,[_ourRoll]
    shr AH,1h
    shr AH,1h
    db 086h, 0E0h ; xchg ah,al
    sub AH,AH
    mov DI,AX
    shl DI,1h
    mov AX,word ptr [DI+offset DGROUP:rungLabelOffsets]
    mov [tapeRollOfsA0],AX
    mov AX,word ptr [DI+offset DGROUP:rungLabelOffsets+80h]
    mov [tapeRollOfsA1],AX
    mov AX,word ptr [DI+offset DGROUP:rungLabelOffsets+100h]
    mov [tapeRollOfsA2],AX
    mov AX,word ptr [DI+offset DGROUP:rungLabelOffsets+180h]
    mov [tapeRollOfsA3],AX
    mov AX,[_ourRoll]
    add AH,80h
    shr AH,1h
    shr AH,1h
    db 086h, 0E0h ; xchg ah,al
    sub AH,AH
    mov DI,AX
    shl DI,1h
    mov AX,word ptr [DI+offset DGROUP:rungLabelOffsets]
    mov [tapeRollOfsB0],AX
    mov AX,word ptr [DI+offset DGROUP:rungLabelOffsets+80h]
    mov [tapeRollOfsB1],AX
    mov AX,word ptr [DI+offset DGROUP:rungLabelOffsets+100h]
    mov [tapeRollOfsB2],AX
    mov AX,word ptr [DI+offset DGROUP:rungLabelOffsets+180h]
    mov [tapeRollOfsB3],AX
loc_21a7_08c4:
    mov DI,word ptr [tapeCursorX]
    shl DI,1h
    shl DI,1h
    mov AX,word ptr [DI+offset DGROUP:pitchLabelTable]
    mov [tapeDrawStr],AX
    mov AX,word ptr [DI+offset DGROUP:pitchLabelTable+2h]
    mov [tapeDrawStrY],AX
    mov BX,DI
    mov DI,word ptr [SI+offset DGROUP:compassTapeBuf+1E8h]
    and DI,0FFh
    mov AX,word ptr [DI+offset DGROUP:compassTapeBuf+0ECh]
    cmp BX,2Ch
    jge loc_21a7_08f4
    add AX,word ptr [tapeRollOfsB2]
    jmp loc_21a7_08f8
    db 90h
loc_21a7_08f4:
    add AX,word ptr [tapeRollOfsB0]
loc_21a7_08f8:
    add AX,word ptr [pitchLabelX]
    mov [tapeText2X],AX
    mov AX,word ptr [DI+offset DGROUP:compassTapeBuf+15Ch]
    cmp DI,2Ch
    jge loc_21a7_090f
    add AX,word ptr [tapeRollOfsB3]
    jmp loc_21a7_0913
    db 90h
loc_21a7_090f:
    add AX,word ptr [tapeRollOfsB1]
loc_21a7_0913:
    add AX,word ptr [pitchLabelY]
    mov [tapeText2Y],AX
    mov BX,offset DGROUP:tapeDrawStr
    push SI
    call far ptr _gfx_drawStringUnclipped
    pop SI
    inc SI
    mov DI,word ptr [tapeCursorX]
    shl DI,1h
    shl DI,1h
    mov AX,word ptr [DI+offset DGROUP:pitchLabelTable]
    mov [tapeDrawStr],AX
    mov AX,word ptr [DI+offset DGROUP:pitchLabelTable+2h]
    mov [tapeDrawStrY],AX
    mov BX,DI
    mov DI,word ptr [SI+offset DGROUP:compassTapeBuf+1E8h]
    and DI,0FFh
    mov AX,word ptr [DI+offset DGROUP:compassTapeBuf+0ECh]
    cmp BX,2Ch
    jge loc_21a7_0955
    add AX,word ptr [tapeRollOfsA2]
    jmp loc_21a7_0959
    db 90h
loc_21a7_0955:
    add AX,word ptr [tapeRollOfsA0]
loc_21a7_0959:
    add AX,word ptr [pitchLabelX]
    mov [tapeText2X],AX
    mov AX,word ptr [DI+offset DGROUP:compassTapeBuf+15Ch]
    cmp DI,2Ch
    jge loc_21a7_0970
    add AX,word ptr [tapeRollOfsA3]
    jmp loc_21a7_0974
    db 90h
loc_21a7_0970:
    add AX,word ptr [tapeRollOfsA1]
loc_21a7_0974:
    add AX,word ptr [pitchLabelY]
    mov [tapeText2Y],AX
    mov BX,offset DGROUP:tapeDrawStr
    push SI
    call far ptr _gfx_drawStringUnclipped
    pop SI
    inc SI
    inc word ptr [tapeCursorX]
    dec word ptr [tapeSegmentCount]
    jz loc_21a7_0993
    jmp loc_21a7_08c4
loc_21a7_0993:
    pop word ptr [_clipMaxY]
    pop word ptr [_clipMaxX]
    call far ptr _gfx_setBlitOffset3
    ret

drawHudTapes endp

; setupHudLayout - display configuration setup
    PUBLIC setupHudLayout
setupHudLayout proc near
    mov ax, _gfxBufSeg
    mov tapeSprite0BufPtr, ax
    mov tapeSprite1BufPtr, ax
    mov tapeSprite2BufPtr, ax
    mov tapeSprite3BufPtr, ax
    mov _halfScaleRender, 0
updateHudLayout:
    cmp _halfScaleRender, 1
    jz short loc_2242F
    jmp loc_22545
loc_2242F:
    mov ax, 64h
    mov tapeOriginX, ax
    mov al, 8
    mov tapeCursorBackShift, al
    mov ax, 0Ah
    mov tapeTickPitch, ax
    mov al, 0
    mov tapeScaleShift, al
    mov ax, 66h
    mov speedTapeTickStep, ax
    mov ax, 0CCh
    mov altTapeTickStep, ax
    mov al, 88h
    mov headingBase, al
    mov ax, 12h
    mov headingPixPerDeg, ax
    mov ax, 0AFh
    mov compassWrapLimit, ax
    mov ax, 4
    mov headingModulus, ax
    mov ax, 2
    mov headingWrapOffset, ax
    mov ax, 0FFE9h
    mov pitchVtxX0, ax
    mov ax, 0FFF8h
    mov pitchVtxX1, ax
    mov ax, 9
    mov pitchVtxX2, ax
    mov ax, 17h
    mov pitchVtxX3, ax
    mov ax, 1Ah
    mov pitchRungVStep, ax
    mov al, 34h
    mov pitchCenterY, al
    mov ax, 1Fh
    mov pitchDrawX, ax
    mov ax, 0Dh
    mov pitchDrawY, ax
    mov ax, 50h
    mov pitchLabelY, ax
    mov ax, 9Fh
    mov pitchLabelX, ax
    call far ptr _gfx_getPresetOffset1
    mov pitchBlitOfs, ax
    mov ax, 42h
    mov pitchClipMaxX, ax
    mov ax, 25h
    mov pitchClipMaxY, ax
    mov ax, 6Ch
    mov geeReadoutX, ax
    mov ax, 44h
    mov tapeText0ClipTop, ax
    mov ax, 60h
    mov tapeText0ClipBottom, ax
    mov ax, 2
    mov tapeText0Font, ax
    mov tapeText1Font, ax
    mov tapeText2Font, ax
    mov tapeText3Font, ax
    mov ax, 3Bh
    mov tapeText1Y, ax
    mov ax, 82h
    mov tapeText1ClipX1, ax
    mov ax, 0BCh
    mov tapeText1ClipX2, ax
    mov ax, 93h
    mov tapeSprite1SrcX, ax
    mov ax, 14h
    mov tapeSprite1SrcY, ax
    mov ax, 99h
    mov tapeSprite1DstX, ax
    mov ax, 4Ch
    mov tapeSprite1DstY, ax
    mov ax, 0Dh
    mov tapeSprite1Width, ax
    mov ax, 9
    mov tapeSprite1Height, ax
    mov ax, 82h
    mov tapeSprite0DstX, ax
    mov ax, 40h
    mov tapeSprite0DstY, ax
    mov ax, 3Bh
    mov tapeSprite0Width, ax
    mov ax, 2
    mov tapeSprite0Height, ax
    mov ax, 44h
    mov tapeText2ClipTop, ax
    mov ax, 7Fh
    mov tapeText2ClipX1, ax
    mov ax, 0C3h
    mov tapeText2ClipX2, ax
    mov ax, 3Fh
    mov tapeText3Y, ax
    retn
loc_22545:
    mov ax, 5Eh
    mov tapeOriginX, ax
    mov al, 11h
    mov tapeCursorBackShift, al
    mov ax, 14h
    mov tapeTickPitch, ax
    mov al, 1
    mov tapeScaleShift, al
    mov ax, 31h
    mov speedTapeTickStep, ax
    mov ax, 0FFh
    mov altTapeTickStep, ax
    mov al, 6Dh
    mov headingBase, al
    mov ax, 2Dh
    mov headingPixPerDeg, ax
    mov ax, 0F8h
    mov compassWrapLimit, ax
    mov ax, 0Ah
    mov headingModulus, ax
    mov ax, 5
    mov headingWrapOffset, ax
    mov ax, 0FFC4h
    mov pitchVtxX0, ax
    mov ax, 0FFF1h
    mov pitchVtxX1, ax
loc_22590:
    mov ax, 10h
loc_22593:
    mov pitchVtxX2, ax
loc_22596:
    mov ax, 3Ch
loc_22599:
    mov pitchVtxX3, ax
    mov ax, 34h
    mov pitchRungVStep, ax
    mov al, 68h
    mov pitchCenterY, al
    mov ax, 4Fh
    mov pitchDrawX, ax
    mov ax, 24h
    mov pitchDrawY, ax
    mov ax, 38h
    mov pitchLabelY, ax
    mov ax, 9Fh
    mov pitchLabelX, ax
loc_225BF:
    call far ptr _gfx_getPresetOffset2
loc_225C4:
    mov pitchBlitOfs, ax
loc_225C7:
    mov ax, 0A0h
    mov pitchClipMaxX, ax
    mov ax, 4Ch
    mov pitchClipMaxY, ax
    mov ax, 3Ch
    mov geeReadoutX, ax
    mov ax, 1Ah
    mov tapeText0ClipTop, ax
    mov ax, 56h
    mov tapeText0ClipBottom, ax
    mov ax, 0
    mov tapeText0Font, ax
    mov tapeText1Font, ax
    mov tapeText2Font, ax
    mov tapeText3Font, ax
    mov ax, 0Ah
    mov tapeText1Y, ax
    mov ax, 5Ah
    mov tapeText1ClipX1, ax
    mov ax, 0E6h
    mov tapeText1ClipX2, ax
    mov ax, 82h
    mov tapeSprite1SrcX, ax
    mov ax, 26h
    mov tapeSprite1SrcY, ax
    mov ax, 93h
    mov tapeSprite1DstX, ax
    mov ax, 30h
    mov tapeSprite1DstY, ax
    mov ax, 19h
    mov tapeSprite1Width, ax
    mov ax, 0Fh
    mov tapeSprite1Height, ax
    mov ax, 5Ah
    mov tapeSprite0DstX, ax
    mov ax, 10h
    mov tapeSprite0DstY, ax
    mov ax, 8Dh
    mov tapeSprite0Width, ax
    mov ax, 3
    mov tapeSprite0Height, ax
    mov ax, 14h
    mov tapeText2ClipTop, ax
    mov ax, 4Eh
    mov tapeText2ClipX1, ax
    mov ax, 0F1h
    mov tapeText2ClipX2, ax
    mov ax, 10h
    mov tapeText3Y, ax
    retn
setupHudLayout endp

JOYSTICK_TEXT ENDS
END
