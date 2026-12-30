; eghud.asm - the instruments of the head-up display
; These are two tapes that move up and down for the speed and the altitude, a compass
; above, the pitch ladder, the gun sight, and the G load.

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

; Fields of the page descriptors and sprites below, see struct.h
tapeTextPage equ tapeText
tapeTextX equ tapeText + 8
tapeTextY equ tapeText + 0Ah
tapeTextFont equ tapeText + 0Ch
tapeTextClipTop equ tapeText + 0Eh
tapeTextClipBottom equ tapeText + 10h
compassTextPage equ compassText
compassTextX equ compassText + 8
compassTextY equ compassText + 0Ah
compassTextFont equ compassText + 0Ch
compassTextClipX1 equ compassText + 12h
compassTextClipX2 equ compassText + 14h
ladderTextPage equ ladderText
ladderTextX equ ladderText + 8
ladderTextY equ ladderText + 0Ah
ladderTextFont equ ladderText + 0Ch
ladderTextClipTop equ ladderText + 0Eh
ladderTextClipX1 equ ladderText + 12h
ladderTextClipX2 equ ladderText + 14h
geeTextPage equ geeText
geeTextX equ geeText + 8
geeTextY equ geeText + 0Ah
geeTextFont equ geeText + 0Ch
compassScaleBufPtr equ compassScale
compassScaleSrcY equ compassScale + 4
compassScalePage equ compassScale + 6
compassScaleDstX equ compassScale + 8
compassScaleDstY equ compassScale + 0Ah
compassScaleWidth equ compassScale + 0Ch
compassScaleHeight equ compassScale + 0Eh
gunSightBufPtr equ gunSight
gunSightSrcX equ gunSight + 2
gunSightSrcY equ gunSight + 4
gunSightPage equ gunSight + 6
gunSightDstX equ gunSight + 8
gunSightDstY equ gunSight + 0Ah
gunSightWidth equ gunSight + 0Ch
gunSightHeight equ gunSight + 0Eh
unusedSprite1BufPtr equ unusedSprite1
unusedSprite1Page equ unusedSprite1 + 6
unusedSprite2BufPtr equ unusedSprite2
unusedSprite2Page equ unusedSprite2 + 6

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

EXTRN clipLineFar:PROC
EXTRN lookupSineFar:PROC

EXTRN _gfxBufSeg:WORD

PUBLIC videoPageDesc
PUBLIC rungLabelOffsets
PUBLIC tapeText
PUBLIC compassText
PUBLIC ladderText
PUBLIC geeText
PUBLIC compassScale
PUBLIC gunSight
PUBLIC unusedSprite1
PUBLIC unusedSprite2
PUBLIC compassX
PUBLIC tapeBottomY
PUBLIC tapeTicksOffset
PUBLIC tapeLabelRows
PUBLIC tapeScaleShift
PUBLIC speedLabelX
PUBLIC altLabelX
PUBLIC compassLabelColumns
PUBLIC compassMaxX
PUBLIC scaleTickColumns
PUBLIC scaleHalfTick
PUBLIC rungLeft
PUBLIC gapLeft
PUBLIC gapRight
PUBLIC rungRight
PUBLIC rungRows
PUBLIC ladderY
PUBLIC ladderCenterX
PUBLIC ladderCenterY
PUBLIC pitchLabelY
PUBLIC pitchLabelX
PUBLIC pitchBlitOfs
PUBLIC pitchClipMaxX
PUBLIC pitchClipMaxY
PUBLIC geeX
PUBLIC _halfScaleRender
PUBLIC altitudeFeet
PUBLIC compassLabel
PUBLIC compassDrawX
PUBLIC tapeTicksRow
PUBLIC compassOffset
PUBLIC tapeLabelsLeft
PUBLIC _hudDrawnFlag
PUBLIC speedLabelBuf
PUBLIC speedLabelHi
PUBLIC firstTapeLabel
PUBLIC altLabelBuf
PUBLIC tapeDigitStrip
PUBLIC compassTapeBuf
PUBLIC ladderLinesDrawn
PUBLIC ladderLineCount
PUBLIC ladderRung
PUBLIC rungsLeft
PUBLIC pitchLabelTable
PUBLIC ladderLabelStart
PUBLIC ladderLabelEnd
PUBLIC leftLabelX
PUBLIC leftLabelY
PUBLIC leftLowLabelX
PUBLIC leftLowLabelY
PUBLIC rightLabelX
PUBLIC rightLabelY
PUBLIC rightLowLabelX
PUBLIC rightLowLabelY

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

; struct PageDesc for the text on the instruments. setupHudLayout changes the
; positions.
tapeText dw 0, 2, 0Fh, 0, 0, 0, 0, 40h, 5Eh, 0, 140h
compassText dw 0, 2, 0Fh, 0, 0, 0Ah, 0, 0, 0C8h, 5Ah, 0E6h
ladderText dw 0, 2, 7, 0, 0, 0, 0, 14h, 5Fh, 4Eh, 0F1h
geeText dw 0, 2, 0Fh, 0, 0, 10h, 0, 14h, 6Bh, 4Eh, 186h

; Parameters for sprites: buffer, position in it, page, x, y, width, height and flags
compassScale dw 0, 0, 0, 0, 5Ah, 10h, 8Dh, 3, 0, 0C7h, 0, 136h, 0F01h, 7, 7
gunSight dw 0, 0, 29h, 0, 93h, 2Eh, 19h, 11h, 0, 0C7h, 0, 136h, 0F01h, 7, 7
unusedSprite1 dw 0, 0B8h, 10h, 0, 9Fh, 1Eh, 18h, 10h, 0, 0C7h, 0, 13Fh, 0D09h, 0Fh, 0Fh
unusedSprite2 dw 0, 0B8h, 10h, 0, 0A7h, 1Eh, 18h, 10h, 0, 0C7h, 0, 13Fh, 0D09h, 7, 7

; Layout, set by setupHudLayout
compassX db 109 ; column of the first label, before it moves to the left
tapeBottomY dw 97
tapeTicksOffset db 8 ; how many rows the ticks start above that
tapeLabelRows dw 10 ; from one label to the next
tapeScaleShift db 0
speedLabelX dw 98
altLabelX dw 255
compassLabelColumns dw 45 ; from one label to the next
compassMaxX dw 248 ; when the third label is at this column, there is no fourth
scaleTickColumns dw 0 ; from one tick of the compass to the next
scaleHalfTick dw 0

; The columns of a rung of the pitch ladder, from the middle
rungLeft dw -60
gapLeft dw -15
gapRight dw 16
rungRight dw 60
rungRows dw 52 ; from one rung to the next
ladderY db 0 ; two rungs down from the middle, for the first one
ladderCenterX dw 79
ladderCenterY dw 36
pitchLabelY dw 56
pitchLabelX dw 159

; The window for the lines of the ladder: where it starts in the page, and its size
pitchBlitOfs dw 0
pitchClipMaxX dw 0
pitchClipMaxY dw 0
geeX dw 0
_halfScaleRender db 0

; Used while drawing
altitudeFeet dw 0
compassLabel dw 0
compassDrawX dw 0
tapeTicksRow dw 0
compassOffset db 0
tapeLabelsLeft db 0
_hudDrawnFlag db 0

; text of labels, built while drawing
speedLabelBuf dw 0
speedLabelHi dw '00'
    db 0
firstTapeLabel db 0
altLabelBuf dw 0, 'K'

; Labels of the altitude, the first with room for the digit
tapeDigitStrip label byte
hundredsLabel db 0, '00', 0
nineHundredLabel db '900', 0

; The two halves of the labels of the speed: the hundreds, and 00 or 50
speedHighDigits db ' 0 0 1 1 2 2 3 3 4 4'
    db ' 5 5 6 6 7 7 8 8 9 9'
    db '10101111121213131414'
    db '15151616171718181919'
speedLowDigits db '00500050005000500050'
    db '00500050005000500050'
    db '00500050005000500050'
    db '00500050005000500050'

; Labels of the altitude in thousands. The second digits are also for the hundreds.
thousandsLabels db ' 0 1 2 3'
compassTapeBuf db ' 4 5 6 7 8 910111213'
    db '14151617181920212223'
    db '24252627282930313233'
    db '34353637383940414243'
    db '44454647484950515253'
    db '54555657585960616263'
    db '646566676869'
compassLabels db '000', 0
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

; The row of each picture of the compass scale
scalePictures dw 27, 24, 21, 18, 15, 12, 9, 6, 3, 0
smallScalePictures dw 32, 30, 36, 34, 15, 12, 9, 6, 3, 0

; The points of the pitch ladder
ladderPointX dw 56 dup(0)
ladderPointY dw 56 dup(0)
rungLineCounts db 28 dup(0) ; two for each rung, before and after the gap
rungEnds db 28 dup(0) ; two for each rung, the offsets of the points for the labels
ladderLinesDrawn db 0
ladderLineCount db 0
ladderRung dw 0
rungsLeft dw 0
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

; The label being drawn, 4 characters
ladderLabelStart dw 0
ladderLabelEnd dw 0

; From the end of a rung to its label. The Low ones are for the wider labels below the
; horizon.
leftLabelX dw 0
leftLabelY dw 0
leftLowLabelX dw 0
leftLowLabelY dw 0
rightLabelX dw 0
rightLabelY dw 0
rightLowLabelX dw 0
rightLowLabelY dw 0

; joystick.asm is in this segment too
JOYSTICK_TEXT SEGMENT WORD PUBLIC 'CODE'
ASSUME CS:JOYSTICK_TEXT, DS:DGROUP, SS:DGROUP

    PUBLIC _drawHudTapesFar
_drawHudTapesFar proc far
    call drawHudTapes
    retf
_drawHudTapesFar endp

    PUBLIC _setupHudLayoutFar
_setupHudLayoutFar proc far
    call setupHudLayout
    retf
_setupHudLayoutFar endp

; Set the positions for the current halfScaleRender, without turning it off. Not used.
    PUBLIC _updateHudLayoutFar
_updateHudLayoutFar proc far
    call updateHudLayout
    retf
_updateHudLayoutFar endp

; Draw all instruments, on the page that is being drawn on. Uses all registers.
;
; The text slots of the overlay take a page descriptor in BP and a string in BX. The
; difference is what they clip: fillDirty the rows, blitTransparent and blitVariant one
; of the sides, copyBlock nothing, and drawStringUnclipped everything.
    PUBLIC drawHudTapes
drawHudTapes proc near
    call far ptr _gfx_getDisplayPage
    sub AH,AH
    mov [tapeTextPage],AX
    mov [compassTextPage],AX
    mov [ladderTextPage],AX
    mov [geeTextPage],AX
    mov [gunSightPage],AX
    mov [compassScalePage],AX
    mov [unusedSprite2Page],AX
    mov [unusedSprite1Page],AX

; The speed, with a label for every 50 knots. DI is the number of a label * 2, from
; the first one that shows, which is the one below the speed.
;   tapeTextY = tapeBottomY + rest * 2 / 5, as there are 20 rows for 50 knots
    mov BP,offset DGROUP:tapeTextPage
    mov AX,[_currentSpeedKnots]
    mov DH,50
    div DH
    mov DL,AL
    dec DL
    mov CL,[tapeScaleShift]
    xchg AL,AH
    sub AH,AH
    shl AX,CL
    mov DH,5
    div DH
    add AL,byte ptr [tapeBottomY]
    mov byte ptr [tapeTextY],AL
    mov [firstTapeLabel],DL
    sub AL,[tapeTicksOffset]
    mov byte ptr [tapeTicksRow],AL
    shl DL,1
    sub DH,DH
    mov DI,DX
    mov [tapeLabelsLeft],4

; Below 0 and above 950 there is no label. The place stays empty, and the next one
; gets the label 0.
; BUGFIX: from 900 to 949 knots that is the last place. This doesn't check for the
; end there, so tapeLabelsLeft wraps around and another 255 labels are drawn.
nextSpeedLabel:
    mov AL,byte ptr [tapeLabelRows]
    sub byte ptr [tapeTextY],AL
    mov AX,[speedLabelX]
    mov [tapeTextX],AX
    cmp DI,40
    jc drawSpeedLabel
    sub DI,DI
    dec [tapeLabelsLeft]
    mov AX,[tapeLabelRows]
    sub [tapeTicksRow],AX
    jmp nextSpeedLabel
drawSpeedLabel:
    mov AX,[DI+offset DGROUP:speedHighDigits]
    mov [speedLabelBuf],AX
    mov AX,[DI+offset DGROUP:speedLowDigits]
    mov [speedLabelHi],AX
    mov BX,offset DGROUP:speedLabelBuf
    push DI
    call far ptr _gfx_fillDirty
    pop DI
    inc DI
    inc DI
    dec [tapeLabelsLeft]
    jnz nextSpeedLabel

; The ticks: SI is the side, BX the lowest row, and DL the first label
    mov SI,0
    mov BX,[tapeTicksRow]
    mov CL,[_halfScaleRender]
    mov DL,[firstTapeLabel]
    call far ptr _gfx_complexRender

; Marks for the current speed, altitude and heading
    mov AH,15
    call far ptr _gfx_setDrawColor
    cmp [_halfScaleRender],0
    jz drawMarkers
    mov AX,122
    mov CX,124
    mov BX,82
    mov DX,82
    call far ptr _gfx_drawLine
    mov AX,196
    mov CX,198
    mov BX,82
    mov DX,82
    call far ptr _gfx_drawLine
    mov AX,159
    mov CX,159
    mov BX,67
    mov DX,68
    call far ptr _gfx_drawLine
    jmp drawAltitudeTape
    nop
drawMarkers:
    mov AX,73
    mov CX,76
    mov BX,56
    mov DX,56
    call far ptr _gfx_drawLine
    mov AX,243
    mov CX,246
    mov BX,56
    mov DX,56
    call far ptr _gfx_drawLine
    mov AX,159
    mov CX,159
    mov BX,20
    mov DX,22
    call far ptr _gfx_drawLine
drawAltitudeTape:
    call far ptr _gfx_nop22

; The altitude, with labels for every hundred feet up to 900, and then for every
; thousand. DI is the number of the label * 2.
    mov AX,[_altitude]
    sub DX,DX
    mov CX,1000
    div CX
    mov BX,AX
    dec BX
    mov AX,DX
    mov [altitudeFeet],DX
    sub DX,DX
    mov CL,[tapeScaleShift]
    shl AX,CL
    mov CX,100
    div CX
    shl BX,1
    mov DI,BX
    mov BP,offset DGROUP:tapeTextPage
    mov [tapeLabelsLeft],4
    cmp DI,0
    jge onlyThousands
    mov AX,[altitudeFeet]
    mov DH,100
    div DH
    mov DL,AL
    dec DL
    mov CL,[tapeScaleShift]
    xchg AL,AH
    sub AH,AH
    shl AX,CL
    mov DH,10
    div DH
    add AL,byte ptr [tapeBottomY]
    mov byte ptr [tapeTextY],AL
    mov [firstTapeLabel],DL
    sub AL,[tapeTicksOffset]
    mov byte ptr [tapeTicksRow],AL
    shl DL,1
    sub DH,DH
    mov DI,DX

; Below 1000 feet. After the label for 900 it goes on with 1000, which has number 1.
nextHundred:
    mov AL,byte ptr [tapeLabelRows]
    sub byte ptr [tapeTextY],AL
    mov AX,[altLabelX]
    mov [tapeTextX],AX
    cmp DI,40
    jc drawHundred
    sub DI,DI
    dec [tapeLabelsLeft]
    mov AX,[tapeLabelRows]
    sub [tapeTicksRow],AX
    jmp nextHundred
drawHundred:
    mov AL,[DI+offset DGROUP:thousandsLabels+1]
    mov [hundredsLabel],AL
    mov BX,offset DGROUP:hundredsLabel
    push DI
    call far ptr _gfx_fillDirty
    pop DI
    inc DI
    inc DI
    dec [tapeLabelsLeft]
    jz drawAltitudeTicks
    cmp DI,20
    jc nextHundred
    mov DI,2
    jmp nextThousand
    nop

; From 1000 feet on
onlyThousands:
    add AX,[tapeBottomY]
    mov [tapeTextY],AX
    mov [firstTapeLabel],2
    sub AL,[tapeTicksOffset]
    mov byte ptr [tapeTicksRow],AL
nextThousand:
    mov AL,byte ptr [tapeLabelRows]
    sub byte ptr [tapeTextY],AL
    mov AX,[altLabelX]
    mov [tapeTextX],AX
    cmp DI,0
    jnz getThousands
    mov BX,offset DGROUP:nineHundredLabel
    jmp drawThousand
    nop
getThousands:
    mov AX,[DI+offset DGROUP:thousandsLabels]
    mov [altLabelBuf],AX
    mov BX,offset DGROUP:altLabelBuf
drawThousand:
    push DI
    call far ptr _gfx_fillDirty
    pop DI
    inc DI
    inc DI
    dec [tapeLabelsLeft]
    jnz nextThousand

drawAltitudeTicks:
    mov SI,2
    mov BX,[tapeTicksRow]
    mov CL,[_halfScaleRender]
    mov DL,[firstTapeLabel]
    call far ptr _gfx_complexRender

; The compass, with a label for every 45 degrees, which is 2000h, and 45 columns.
; Four of them show. The heading at the left end is 45 degrees less.
;   compassLabel  = its number * 8, the size of a label in compassLabels
;   compassOffset = the columns from that label to the heading
    mov AX,[_ourHeading]
    sub AX,2000h
    mov DL,AH
    and AX,1F80h
    shl AX,1
    xchg AL,AH
    mov DH,byte ptr [compassLabelColumns]
    mul DH
    shr AX,1
    shr AX,1
    shr AX,1
    shr AX,1
    shr AX,1
    shr AX,1
    mov [compassOffset],AL
    xchg AL,AH
    mov AL,[compassX]
    sub AL,AH
    sub AH,AH
    mov [compassDrawX],AX
    mov [compassTextX],AX
    sub DH,DH
    shr DX,1
    shr DX,1
    and DX,38h
    mov [compassLabel],DX
    mov BX,offset DGROUP:compassLabels
    add BX,DX
    mov BP,offset DGROUP:compassTextPage
    call far ptr _gfx_blitTransparent

; The second label
    mov BX,offset DGROUP:compassLabels
    add [compassLabel],8
    and [compassLabel],3Fh
    add BX,[compassLabel]
    mov AX,[compassDrawX]
    add AX,[compassLabelColumns]
    mov [compassDrawX],AX
    mov [compassTextX],AX
    call far ptr _gfx_copyBlock

; The third
    mov BX,offset DGROUP:compassLabels
    add [compassLabel],8
    and [compassLabel],3Fh
    add BX,[compassLabel]
    mov AX,[compassDrawX]
    add AX,[compassLabelColumns]
    mov [compassDrawX],AX
    mov [compassTextX],AX
    call far ptr _gfx_copyBlock

; The fourth is drawn from a copy, in the 4 bytes after it
    mov AX,[compassMaxX]
    cmp [compassDrawX],AX
    jnc drawFrame
    mov BX,offset DGROUP:compassLabels
    add [compassLabel],8
    and [compassLabel],3Fh
    add BX,[compassLabel]
    mov AX,[BX]
    mov [BX+4h],AX
    mov AX,[BX+2h]
    mov [BX+6h],AX
    add BX,4
    mov AX,[compassDrawX]
    add AX,[compassLabelColumns]
    mov [compassDrawX],AX
    mov [compassTextX],AX
    call far ptr _gfx_blitVariant

; The scale is one of 10 pictures, for the columns to the next tick. Labels are 45
; columns apart and ticks 10, so every other label is halfway between two ticks.
    mov AL,[compassOffset]
    sub AH,AH
    mov DL,byte ptr [scaleTickColumns]
    div DL
    xchg AL,AH
    sub AH,AH
    test [_ourHeading],2000h
    jz limitScaleOffset
    add AX,[scaleHalfTick]
limitScaleOffset:
    cmp AX,[scaleTickColumns]
    jl chooseScalePicture
    sub AX,[scaleTickColumns]
chooseScalePicture:
    mov DI,AX
    shl DI,1
    cmp [_halfScaleRender],1
    jnz useScalePicture
    mov AX,[DI+offset DGROUP:smallScalePictures]
    jmp drawCompassScale
    nop
useScalePicture:
    mov AX,[DI+offset DGROUP:scalePictures]
drawCompassScale:
    mov [compassScaleSrcY],AX
    mov BP,offset DGROUP:compassScaleBufPtr
    call far ptr _gfx_blitCore

; The frame of the glass
drawFrame:
    cmp [_halfScaleRender],0
    jz drawLargeFrame
    jmp drawSmallFrame
drawLargeFrame:
    mov AX,46
    mov CX,46
    mov BX,96
    mov DX,15
    call far ptr _gfx_drawLine
    mov AX,274
    mov CX,274
    mov BX,96
    mov DX,15
    call far ptr _gfx_drawLine
    mov AH,8
    call far ptr _gfx_setDrawColor
    mov AX,45
    mov CX,45
    mov BX,96
    mov DX,15
    call far ptr _gfx_drawLine
    mov AX,275
    mov CX,275
    mov BX,96
    mov DX,15
    call far ptr _gfx_drawLine
    mov AX,275
    mov CX,232
    mov BX,15
    mov DX,3
    call far ptr _gfx_drawLine
    mov AX,232
    mov CX,90
    mov BX,3
    mov DX,3
    call far ptr _gfx_drawLine
    mov AX,45
    mov CX,89
    mov BX,15
    mov DX,3
    call far ptr _gfx_drawLine
    jmp drawGunSight
    nop

drawSmallFrame:
    mov AX,103
    mov CX,103
    mov BX,96
    mov DX,63
    call far ptr _gfx_drawLine
    mov AX,217
    mov CX,217
    mov BX,96
    mov DX,63
    call far ptr _gfx_drawLine
    mov AH,8
    call far ptr _gfx_setDrawColor
    mov AX,102
    mov CX,102
    mov BX,96
    mov DX,63
    call far ptr _gfx_drawLine
    mov AX,218
    mov CX,218
    mov BX,96
    mov DX,63
    call far ptr _gfx_drawLine
    mov AX,217
    mov CX,196
    mov BX,63
    mov DX,57
    call far ptr _gfx_drawLine
    mov AX,196
    mov CX,124
    mov BX,57
    mov DX,57
    call far ptr _gfx_drawLine
    mov AX,124
    mov CX,103
    mov BX,57
    mov DX,63
    call far ptr _gfx_drawLine

drawGunSight:
    call far ptr _gfx_nop22
    cmp [_hudDrawnFlag],0
    jz drawGeeLoad
    mov BP,offset DGROUP:gunSightBufPtr
    call far ptr _gfx_blitCore

drawGeeLoad:
    mov BX,offset _geeLoadMsg
    mov BP,offset DGROUP:geeTextPage
    mov AX,[geeX]
    mov [geeTextX],AX
    call far ptr _gfx_copyBlock

; The pitch ladder has a rung for every 10 degrees. Five of them are drawn, from two
; below the pitch to two above it.
;
; From the pitch in quarters of a degree, CH is the number of the rung, and BX the
; rows from there to the pitch. Below the horizon it counts from the rung below.
    mov AX,[_ourPitch]
    cmp AX,word ptr 0
    jge pitchToRung
    neg AX
pitchToRung:
    shr AX,1
    shr AX,1
    shr AX,1
    shr AX,1
    shr AX,1
    shr AX,1
    mov BX,360
    mul BX
    mov AL,AH
    mov AH,DL
    mov BL,40
    div BL
    mov CH,AL
    mov AL,AH
    sub AH,AH
    mov BH,byte ptr [rungRows]
    mul BH
    mov BX,40
    mov DX,0
    div BX
    cmp [_ourPitch],0
    jge addLadderY
    mov AH,byte ptr [rungRows]
    sub AH,AL
    xchg AH,AL
addLadderY:
    add AL,[ladderY]
    sub AH,AH
    mov BX,AX
    cmp [_ourPitch],0
    jge firstRung
    neg CH
    dec CH

; Make a list of points, with lines between them. A rung can have two groups of lines
; with a gap in between, so rungLineCounts has two bytes for each. rungEnds has the
; offsets of its two end points, for the labels.
;
; DL is the rung, CL how many are left, CH the number of lines, BX its row, DI the
; offset of the next point, and SI that in rungLineCounts and rungEnds.
firstRung:
    mov AL,CH
    cbw
    sub AX,word ptr 2
    mov [ladderRung],AX
    mov DX,AX
    mov CL,5
    mov DI,0
    mov SI,DI
    mov CH,0
nextRung:
    cmp DL,9
    jz jumpZenith
    jg jumpPastZenith
    cmp DL,-9
    jz levelRung
    jl jumpPastNadir
    cmp DL,0
    jz levelRung
    jg rungAbove
    jmp rungBelow
jumpZenith:
    jmp zenithRung
jumpPastZenith:
    jmp rungPastZenith
jumpPastNadir:
    jmp rungPastNadir

; The horizon, and straight down: level, with a gap
levelRung:
    mov AX,[rungLeft]
    mov [DI+offset DGROUP:ladderPointX],AX
    mov AX,[gapLeft]
    mov [DI+offset DGROUP:ladderPointX+2],AX
    mov AX,[gapRight]
    mov [DI+offset DGROUP:ladderPointX+4],AX
    mov AX,[rungRight]
    mov [DI+offset DGROUP:ladderPointX+6],AX
    mov [DI+offset DGROUP:ladderPointY],BX
    mov [DI+offset DGROUP:ladderPointY+2],BX
    mov [DI+offset DGROUP:ladderPointY+4],BX
    mov [DI+offset DGROUP:ladderPointY+6],BX
    mov byte ptr [SI+offset DGROUP:rungLineCounts],1
    mov byte ptr [SI+offset DGROUP:rungLineCounts+1],1
    mov [SI+offset DGROUP:rungEnds],DI
    add DI,6
    mov [SI+offset DGROUP:rungEnds+1],DI
    add DI,2
    add SI,2
    sub BX,[rungRows]
    add CH,2
    inc DL
    dec CL
    jnz nextRung
    jmp rotateLadder

; Up to 80 degrees: a line, with ends that point down to the horizon
rungAbove:
    mov AX,[rungLeft]
    mov [DI+offset DGROUP:ladderPointX],AX
    mov [DI+offset DGROUP:ladderPointX+2],AX
    mov AX,[rungRight]
    mov [DI+offset DGROUP:ladderPointX+4],AX
    mov [DI+offset DGROUP:ladderPointX+6],AX
    mov [DI+offset DGROUP:ladderPointY+2],BX
    mov [DI+offset DGROUP:ladderPointY+4],BX
    mov AX,BX
    add AX,word ptr 5
    mov [DI+offset DGROUP:ladderPointY],AX
    mov [DI+offset DGROUP:ladderPointY+6],AX
    mov byte ptr [SI+offset DGROUP:rungLineCounts],3
    mov byte ptr [SI+offset DGROUP:rungLineCounts+1],0
    add DI,2
    mov [SI+offset DGROUP:rungEnds],DI
    add DI,2
    mov [SI+offset DGROUP:rungEnds+1],DI
    add DI,4
    add SI,2
    sub BX,[rungRows]
    add CH,3
    inc DL
    dec CL
    jnz jumpNextRung1
    jmp rotateLadder
jumpNextRung1:
    jmp nextRung

; Past straight up, so upside down: the ends point the other way
rungPastZenith:
    mov AX,[rungLeft]
    mov [DI+offset DGROUP:ladderPointX],AX
    mov [DI+offset DGROUP:ladderPointX+2],AX
    mov AX,[rungRight]
    mov [DI+offset DGROUP:ladderPointX+4],AX
    mov [DI+offset DGROUP:ladderPointX+6],AX
    mov [DI+offset DGROUP:ladderPointY+2],BX
    mov [DI+offset DGROUP:ladderPointY+4],BX
    mov AX,BX
    sub AX,word ptr 5
    mov [DI+offset DGROUP:ladderPointY],AX
    mov [DI+offset DGROUP:ladderPointY+6],AX
    mov byte ptr [SI+offset DGROUP:rungLineCounts],3
    mov byte ptr [SI+offset DGROUP:rungLineCounts+1],0
    add DI,2
    mov [SI+offset DGROUP:rungEnds],DI
    add DI,2
    mov [SI+offset DGROUP:rungEnds+1],DI
    add DI,4
    add SI,2
    sub BX,[rungRows]
    add CH,3
    inc DL
    dec CL
    jnz jumpNextRung2
    jmp rotateLadder
jumpNextRung2:
    jmp nextRung

; Straight up: only a line
zenithRung:
    mov AX,[rungLeft]
    mov [DI+offset DGROUP:ladderPointX],AX
    mov AX,[rungRight]
    mov [DI+offset DGROUP:ladderPointX+2],AX
    mov [DI+offset DGROUP:ladderPointY],BX
    mov [DI+offset DGROUP:ladderPointY+2],BX
    mov byte ptr [SI+offset DGROUP:rungLineCounts],1
    mov byte ptr [SI+offset DGROUP:rungLineCounts+1],0
    mov [SI+offset DGROUP:rungEnds],DI
    add DI,2
    mov [SI+offset DGROUP:rungEnds+1],DI
    add DI,2
    add SI,2
    sub BX,[rungRows]
    add CH,1
    inc DL
    dec CL
    jnz jumpNextRung3
    jmp rotateLadder
jumpNextRung3:
    jmp nextRung

; Past straight down: a gap, and ends that point down
rungPastNadir:
    mov AX,[rungLeft]
    mov [DI+offset DGROUP:ladderPointX],AX
    mov [DI+offset DGROUP:ladderPointX+2],AX
    mov AX,[gapLeft]
    mov [DI+offset DGROUP:ladderPointX+4],AX
    mov AX,[gapRight]
    mov [DI+offset DGROUP:ladderPointX+6],AX
    mov AX,[rungRight]
    mov [DI+offset DGROUP:ladderPointX+8],AX
    mov [DI+offset DGROUP:ladderPointX+10],AX
    mov [DI+offset DGROUP:ladderPointY+2],BX
    mov [DI+offset DGROUP:ladderPointY+4],BX
    mov [DI+offset DGROUP:ladderPointY+6],BX
    mov [DI+offset DGROUP:ladderPointY+8],BX
    mov AX,BX
    add AX,word ptr 5
    mov [DI+offset DGROUP:ladderPointY],AX
    mov [DI+offset DGROUP:ladderPointY+10],AX
    mov byte ptr [SI+offset DGROUP:rungLineCounts],2
    mov byte ptr [SI+offset DGROUP:rungLineCounts+1],2
    add DI,2
    mov [SI+offset DGROUP:rungEnds],DI
    add DI,6
    mov [SI+offset DGROUP:rungEnds+1],DI
    add DI,4
    add SI,2
    sub BX,[rungRows]
    add CH,4
    inc DL
    dec CL
    jnz jumpNextRung4
    jmp rotateLadder
    nop
jumpNextRung4:
    jmp nextRung

; Down to 80 degrees: a gap, and ends that point up to the horizon
rungBelow:
    mov AX,[rungLeft]
    mov [DI+offset DGROUP:ladderPointX],AX
    mov [DI+offset DGROUP:ladderPointX+2],AX
    mov AX,[gapLeft]
    mov [DI+offset DGROUP:ladderPointX+4],AX
    mov AX,[gapRight]
    mov [DI+offset DGROUP:ladderPointX+6],AX
    mov AX,[rungRight]
    mov [DI+offset DGROUP:ladderPointX+8],AX
    mov [DI+offset DGROUP:ladderPointX+10],AX
    mov [DI+offset DGROUP:ladderPointY+2],BX
    mov [DI+offset DGROUP:ladderPointY+4],BX
    mov [DI+offset DGROUP:ladderPointY+6],BX
    mov [DI+offset DGROUP:ladderPointY+8],BX
    mov AX,BX
    sub AX,word ptr 5
    mov [DI+offset DGROUP:ladderPointY],AX
    mov [DI+offset DGROUP:ladderPointY+10],AX
    mov byte ptr [SI+offset DGROUP:rungLineCounts],2
    mov byte ptr [SI+offset DGROUP:rungLineCounts+1],2
    add DI,2
    mov [SI+offset DGROUP:rungEnds],DI
    add DI,6
    mov [SI+offset DGROUP:rungEnds+1],DI
    add DI,4
    add SI,2
    sub BX,[rungRows]
    add CH,4
    inc DL
    dec CL
    jz rotateLadder
    jmp nextRung

; Turn the points by the roll. With BP = cos(-roll) and BX = sin(-roll):
;   x = x * BP - y * BX
;   y = (y * BP + x * BX) * 3/4, for the shape of the pixels
rotateLadder:
    mov [ladderLineCount],CH
    sub DI,2
    mov BX,[_ourRoll]
    neg BX
    add BX,4000h
    call far ptr lookupSineFar
    mov BP,BX
    mov BX,[_ourRoll]
    neg BX
    call far ptr lookupSineFar
rotatePoint:
    mov AX,BP
    imul word ptr [DI+offset DGROUP:ladderPointX]
    shl AX,1
    rcl DX,1
    mov SI,DX
    mov AX,BP
    imul word ptr [DI+offset DGROUP:ladderPointY]
    push BX
    push CX
    mov BX,AX
    mov CX,DX
    shl AX,1
    rcl DX,1
    add AX,BX
    adc DX,CX
    sar DX,1
    pop CX
    pop BX
    mov CX,DX
    mov AX,BX
    imul word ptr [DI+offset DGROUP:ladderPointY]
    shl AX,1
    rcl DX,1
    sub SI,DX
    mov AX,BX
    imul word ptr [DI+offset DGROUP:ladderPointX]
    push BX
    push CX
    mov BX,AX
    mov CX,DX
    shl AX,1
    rcl DX,1
    add AX,BX
    adc DX,CX
    sar DX,1
    pop CX
    pop BX
    add CX,DX
    mov [DI+offset DGROUP:ladderPointX],SI
    mov [DI+offset DGROUP:ladderPointY],CX
    sub DI,2
    jns rotatePoint
    push [_clipMaxX]
    push [_clipMaxY]
    cmp [_pitchLadderVisible],0
    jnz drawLadder
    jmp ladderDone

drawLadder:
    mov AH,7
    cmp byte ptr [_gfxModeUnset],0
    jz setLadderColor
    mov AH,0
setLadderColor:
    call far ptr _gfx_setDrawColor
    mov AX,[pitchBlitOfs]
    call far ptr _gfx_setBlitOffsetReg
    mov AX,[pitchClipMaxX]
    mov [_clipMaxX],AX
    mov AX,[pitchClipMaxY]
    mov [_clipMaxY],AX

; Draw a line from each point to the next, but not over a gap
    mov DI,0
    mov SI,DI
    mov [ladderLinesDrawn],0
nextLadderLine:
    mov AX,[DI+offset DGROUP:ladderPointX]
    add AX,[ladderCenterX]
    mov [_lineX1],AX
    mov AX,[DI+offset DGROUP:ladderPointY]
    add AX,[ladderCenterY]
    mov [_lineY1],AX
    mov AX,[DI+offset DGROUP:ladderPointX+2]
    add AX,[ladderCenterX]
    mov [_lineX2],AX
    mov AX,[DI+offset DGROUP:ladderPointY+2]
    add AX,[ladderCenterY]
    mov [_lineY2],AX
    push DI
    push SI
    call far ptr clipLineFar
    pop SI
    pop DI
    add DI,2
    inc [ladderLinesDrawn]
    dec byte ptr [SI+offset DGROUP:rungLineCounts]
    jnz nextLadderLine
    add DI,2
    inc SI
    cmp byte ptr [SI+offset DGROUP:rungLineCounts],0
    jnz checkLinesLeft
    inc SI
checkLinesLeft:
    mov BL,[ladderLineCount]
    cmp [ladderLinesDrawn],BL
    jl nextLadderLine
    call far ptr _gfx_nop22

; The labels at both ends. How far they are from the end depends on the roll, in 64
; steps. That of the left end is half a turn further.
    add [ladderRung],11
    mov SI,0
    mov [rungsLeft],5
    mov BP,offset DGROUP:ladderTextPage
    mov AX,[_ourRoll]
    shr AH,1
    shr AH,1
    xchg AH,AL
    sub AH,AH
    mov DI,AX
    shl DI,1
    mov AX,[DI+offset DGROUP:rungLabelOffsets]
    mov [rightLabelX],AX
    mov AX,[DI+offset DGROUP:rungLabelOffsets+80h]
    mov [rightLabelY],AX
    mov AX,[DI+offset DGROUP:rungLabelOffsets+100h]
    mov [rightLowLabelX],AX
    mov AX,[DI+offset DGROUP:rungLabelOffsets+180h]
    mov [rightLowLabelY],AX
    mov AX,[_ourRoll]
    add AH,80h
    shr AH,1
    shr AH,1
    xchg AH,AL
    sub AH,AH
    mov DI,AX
    shl DI,1
    mov AX,[DI+offset DGROUP:rungLabelOffsets]
    mov [leftLabelX],AX
    mov AX,[DI+offset DGROUP:rungLabelOffsets+80h]
    mov [leftLabelY],AX
    mov AX,[DI+offset DGROUP:rungLabelOffsets+100h]
    mov [leftLowLabelX],AX
    mov AX,[DI+offset DGROUP:rungLabelOffsets+180h]
    mov [leftLowLabelY],AX

; A label takes 4 bytes. The one of the horizon is at 44, and those before it are
; wider, as they have a minus.
; BUGFIX: for the row this looks at the offset of the point, DI, and not at that of
; the label. It makes no difference, as both tables of rows are the same.
nextRungLabels:
    mov DI,[ladderRung]
    shl DI,1
    shl DI,1
    mov AX,[DI+offset DGROUP:pitchLabelTable]
    mov [ladderLabelStart],AX
    mov AX,[DI+offset DGROUP:pitchLabelTable+2h]
    mov [ladderLabelEnd],AX
    mov BX,DI
    mov DI,[SI+offset DGROUP:rungEnds]
    and DI,0FFh
    mov AX,[DI+offset DGROUP:ladderPointX]
    cmp BX,44
    jge leftAbove
    add AX,[leftLowLabelX]
    jmp setLeftX
    nop
leftAbove:
    add AX,[leftLabelX]
setLeftX:
    add AX,[pitchLabelX]
    mov [ladderTextX],AX
    mov AX,[DI+offset DGROUP:ladderPointY]
    cmp DI,44
    jge leftAboveY
    add AX,[leftLowLabelY]
    jmp setLeftY
    nop
leftAboveY:
    add AX,[leftLabelY]
setLeftY:
    add AX,[pitchLabelY]
    mov [ladderTextY],AX
    mov BX,offset DGROUP:ladderLabelStart
    push SI
    call far ptr _gfx_drawStringUnclipped
    pop SI
    inc SI

    mov DI,[ladderRung]
    shl DI,1
    shl DI,1
    mov AX,[DI+offset DGROUP:pitchLabelTable]
    mov [ladderLabelStart],AX
    mov AX,[DI+offset DGROUP:pitchLabelTable+2h]
    mov [ladderLabelEnd],AX
    mov BX,DI
    mov DI,[SI+offset DGROUP:rungEnds]
    and DI,0FFh
    mov AX,[DI+offset DGROUP:ladderPointX]
    cmp BX,44
    jge rightAbove
    add AX,[rightLowLabelX]
    jmp setRightX
    nop
rightAbove:
    add AX,[rightLabelX]
setRightX:
    add AX,[pitchLabelX]
    mov [ladderTextX],AX
    mov AX,[DI+offset DGROUP:ladderPointY]
    cmp DI,44
    jge rightAboveY
    add AX,[rightLowLabelY]
    jmp setRightY
    nop
rightAboveY:
    add AX,[rightLabelY]
setRightY:
    add AX,[pitchLabelY]
    mov [ladderTextY],AX
    mov BX,offset DGROUP:ladderLabelStart
    push SI
    call far ptr _gfx_drawStringUnclipped
    pop SI
    inc SI
    inc [ladderRung]
    dec [rungsLeft]
    jz ladderDone
    jmp nextRungLabels

ladderDone:
    pop [_clipMaxY]
    pop [_clipMaxX]
    call far ptr _gfx_setBlitOffset3
    ret

drawHudTapes endp

; Set the positions of the instruments. There is also a layout for a smaller display,
; with halfScaleRender, but this turns that off. Uses AX.
    PUBLIC setupHudLayout
setupHudLayout proc near
    mov ax, _gfxBufSeg
    mov compassScaleBufPtr, ax
    mov gunSightBufPtr, ax
    mov unusedSprite1BufPtr, ax
    mov unusedSprite2BufPtr, ax
    mov _halfScaleRender, 0
updateHudLayout:
    cmp _halfScaleRender, 1
    jz short smallLayout
    jmp largeLayout
smallLayout:
    mov ax, 100
    mov tapeBottomY, ax
    mov al, 8
    mov tapeTicksOffset, al
    mov ax, 10
    mov tapeLabelRows, ax
    mov al, 0
    mov tapeScaleShift, al
    mov ax, 102
    mov speedLabelX, ax
    mov ax, 204
    mov altLabelX, ax
    mov al, 136
    mov compassX, al
    mov ax, 18
    mov compassLabelColumns, ax
    mov ax, 175
    mov compassMaxX, ax
    mov ax, 4
    mov scaleTickColumns, ax
    mov ax, 2
    mov scaleHalfTick, ax
    mov ax, -23
    mov rungLeft, ax
    mov ax, -8
    mov gapLeft, ax
    mov ax, 9
    mov gapRight, ax
    mov ax, 23
    mov rungRight, ax
    mov ax, 26
    mov rungRows, ax
    mov al, 52
    mov ladderY, al
    mov ax, 31
    mov ladderCenterX, ax
    mov ax, 13
    mov ladderCenterY, ax
    mov ax, 80
    mov pitchLabelY, ax
    mov ax, 159
    mov pitchLabelX, ax
    call far ptr _gfx_getPresetOffset1
    mov pitchBlitOfs, ax
    mov ax, 66
    mov pitchClipMaxX, ax
    mov ax, 37
    mov pitchClipMaxY, ax
    mov ax, 108
    mov geeX, ax
    mov ax, 68
    mov tapeTextClipTop, ax
    mov ax, 96
    mov tapeTextClipBottom, ax
    mov ax, 2
    mov tapeTextFont, ax
    mov compassTextFont, ax
    mov ladderTextFont, ax
    mov geeTextFont, ax
    mov ax, 59
    mov compassTextY, ax
    mov ax, 130
    mov compassTextClipX1, ax
    mov ax, 188
    mov compassTextClipX2, ax
    mov ax, 147
    mov gunSightSrcX, ax
    mov ax, 20
    mov gunSightSrcY, ax
    mov ax, 153
    mov gunSightDstX, ax
    mov ax, 76
    mov gunSightDstY, ax
    mov ax, 13
    mov gunSightWidth, ax
    mov ax, 9
    mov gunSightHeight, ax
    mov ax, 130
    mov compassScaleDstX, ax
    mov ax, 64
    mov compassScaleDstY, ax
    mov ax, 59
    mov compassScaleWidth, ax
    mov ax, 2
    mov compassScaleHeight, ax
    mov ax, 68
    mov ladderTextClipTop, ax
    mov ax, 127
    mov ladderTextClipX1, ax
    mov ax, 195
    mov ladderTextClipX2, ax
    mov ax, 63
    mov geeTextY, ax
    retn
largeLayout:
    mov ax, 94
    mov tapeBottomY, ax
    mov al, 17
    mov tapeTicksOffset, al
    mov ax, 20
    mov tapeLabelRows, ax
    mov al, 1
    mov tapeScaleShift, al
    mov ax, 49
    mov speedLabelX, ax
    mov ax, 255
    mov altLabelX, ax
    mov al, 109
    mov compassX, al
    mov ax, 45
    mov compassLabelColumns, ax
    mov ax, 248
    mov compassMaxX, ax
    mov ax, 10
    mov scaleTickColumns, ax
    mov ax, 5
    mov scaleHalfTick, ax
    mov ax, -60
    mov rungLeft, ax
    mov ax, -15
    mov gapLeft, ax
    mov ax, 16
    mov gapRight, ax
    mov ax, 60
    mov rungRight, ax
    mov ax, 52
    mov rungRows, ax
    mov al, 104
    mov ladderY, al
    mov ax, 79
    mov ladderCenterX, ax
    mov ax, 36
    mov ladderCenterY, ax
    mov ax, 56
    mov pitchLabelY, ax
    mov ax, 159
    mov pitchLabelX, ax
    call far ptr _gfx_getPresetOffset2
    mov pitchBlitOfs, ax
    mov ax, 160
    mov pitchClipMaxX, ax
    mov ax, 76
    mov pitchClipMaxY, ax
    mov ax, 60
    mov geeX, ax
    mov ax, 26
    mov tapeTextClipTop, ax
    mov ax, 86
    mov tapeTextClipBottom, ax
    mov ax, 0
    mov tapeTextFont, ax
    mov compassTextFont, ax
    mov ladderTextFont, ax
    mov geeTextFont, ax
    mov ax, 10
    mov compassTextY, ax
    mov ax, 90
    mov compassTextClipX1, ax
    mov ax, 230
    mov compassTextClipX2, ax
    mov ax, 130
    mov gunSightSrcX, ax
    mov ax, 38
    mov gunSightSrcY, ax
    mov ax, 147
    mov gunSightDstX, ax
    mov ax, 48
    mov gunSightDstY, ax
    mov ax, 25
    mov gunSightWidth, ax
    mov ax, 15
    mov gunSightHeight, ax
    mov ax, 90
    mov compassScaleDstX, ax
    mov ax, 16
    mov compassScaleDstY, ax
    mov ax, 141
    mov compassScaleWidth, ax
    mov ax, 3
    mov compassScaleHeight, ax
    mov ax, 20
    mov ladderTextClipTop, ax
    mov ax, 78
    mov ladderTextClipX1, ax
    mov ax, 241
    mov ladderTextClipX2, ax
    mov ax, 16
    mov geeTextY, ax
    retn
setupHudLayout endp

JOYSTICK_TEXT ENDS
END
