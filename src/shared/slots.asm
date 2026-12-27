; slots.asm - overlay jump table
;
; setupOverlaySlots writes the address of each overlay routine into its slot.
; The slots are found by number, so keep them together and in this order.
.8086
DOSSEG

; without .MODEL, because that adds an empty code segment, aligned to a word
_DATA segment word public 'DATA'
_DATA ends
DGROUP group _DATA

SLOT MACRO slotName
PUBLIC _&slotName
_&slotName proc far
    db 0EAh ; jmp far
    dd 0
_&slotName endp
ENDM

_DATA segment

; graphics, slots 00-53
    SLOT gfx_allocPage              ; 00
    SLOT gfx_fillDirty              ; 01
    SLOT gfx_blitTransparent        ; 02
    SLOT gfx_blitVariant            ; 03
    SLOT gfx_copyBlock              ; 04
    SLOT gfx_drawString             ; 05
    SLOT gfx_drawStringUnclipped    ; 06
    SLOT gfx_clipRight              ; 07
    SLOT gfx_clipTop                ; 08
    SLOT gfx_clipLeft               ; 09
    SLOT gfx_clipBottom             ; 0a
    SLOT gfx_complexRender          ; 0b
    SLOT gfx_initOverlay            ; 0c
    SLOT gfx_setPage1               ; 0d
    SLOT gfx_setPageN               ; 0e
    SLOT gfx_setCurPageSeg          ; 0f
    SLOT gfx_getCurPageSeg          ; 10
    SLOT gfx_blitSprite             ; 11
    SLOT gfx_blitCore               ; 12
    SLOT gfx_spriteVariant1         ; 13
    SLOT gfx_spriteVariant2         ; 14
    SLOT gfx_nop15                  ; 15
    SLOT gfx_nop16                  ; 16
    SLOT gfx_getBufSize             ; 17
    SLOT gfx_setBlitOffset2         ; 18
    SLOT gfx_setBlitOffset3         ; 19
    SLOT gfx_setBlitOffset          ; 1a
    SLOT gfx_setBlitOffsetReg       ; 1b
    SLOT gfx_getPresetOffset1       ; 1c
    SLOT gfx_getPresetOffset2       ; 1d
    SLOT gfx_getBlitOffset          ; 1e
    SLOT gfx_drawLine               ; 1f
    SLOT gfx_setDrawColor           ; 20
    SLOT gfx_setColor               ; 21
    SLOT gfx_nop22                  ; 22
    SLOT gfx_nop23                  ; 23
    SLOT gfx_plotPixel              ; 24
    SLOT gfx_dirtyRect              ; 25
    SLOT gfx_storePageSeg           ; 26
    SLOT gfx_setPageSeg             ; 27
    SLOT gfx_dirtyRect2             ; 28
    SLOT gfx_switchColor            ; 29
    SLOT gfx_copyRect               ; 2a
    SLOT gfx_clearVga               ; 2b
    SLOT gfx_dacAnimate             ; 2c
    SLOT gfx_getDisplayPage         ; 2d
    SLOT gfx_dacCycle               ; 2e
    SLOT gfx_charWidth                ; 2f
    SLOT gfx_blitToCurrent          ; 30
    SLOT gfx_getAuxBufSize          ; 31
    SLOT gfx_getFreeMem             ; 32
    SLOT gfx_fillRow                ; 33
    SLOT gfx_fillRow2               ; 34
    SLOT gfx_copyRow                ; 35
    SLOT gfx_nop36                  ; 36
    SLOT gfx_nop37                  ; 37
    SLOT gfx_getPageSeg             ; 38
    SLOT gfx_setPageBuf             ; 39
    SLOT gfx_getRowOffset           ; 3a
    SLOT gfx_clearPage              ; 3b
    SLOT gfx_setMode13              ; 3c
    SLOT gfx_setFadeSteps           ; 3d
    SLOT gfx_calcRowAddr            ; 3e
    SLOT gfx_getModecode            ; 3f
    SLOT gfx_setOvlVal1             ; 40
    SLOT gfx_setOvlVal2             ; 41
    SLOT gfx_getModeFlag2           ; 42
    SLOT gfx_getConst1              ; 43
    SLOT gfx_setDac                 ; 44
    SLOT gfx_waitRetrace            ; 45
    SLOT gfx_flipPage               ; 46
    SLOT gfx_blitSpriteClipped      ; 47
    SLOT gfx_blitSpriteClipped2     ; 48
    SLOT gfx_blitSpriteOpaque       ; 49
    SLOT gfx_blitSpriteOpaque2      ; 4a
    SLOT gfx_storeBufPtr            ; 4b
    SLOT gfx_getModeFlag            ; 4c
    SLOT gfx_getVal2                ; 4d
    SLOT gfx_getVal                 ; 4e
    SLOT gfx_setDacAnimCount        ; 4f
    SLOT gfx_commitPage             ; 50
    SLOT gfx_nop51                  ; 51
    SLOT gfx_setMonoFlag            ; 52
    SLOT gfx_nop53             ; 53

; slots 54-59, not used
    db 30 dup(0)

; keyboard and joystick, slots 5a-5f
    SLOT misc_checkKeyBuf           ; 5a
    SLOT misc_getKey                ; 5b
    SLOT misc_slot5c                ; 5c
    SLOT misc_readJoyButton          ; 5d
    SLOT misc_clearKeyFlags         ; 5e
    SLOT misc_slot5f                ; 5f

; slots 60-63, not used
    db 20 dup(0)

; sound, slots 64-6d
    SLOT audio_setup                ; 64
    SLOT audio_shutdown             ; 65
    SLOT audio_playSound            ; 66
    SLOT audio_playIntro            ; 67
    SLOT audio_engineDroneOn        ; 68
    SLOT audio_engineDroneOff       ; 69
    SLOT audio_setEnginePitch       ; 6a
    SLOT audio_timerTick            ; 6b
    SLOT audio_noiseTick            ; 6c
    SLOT audio_playSample           ; 6d

_DATA ends

END
