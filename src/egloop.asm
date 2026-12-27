; egloop.asm - main loop
.8086
EXTRN _drawHudTapesFar:FAR
EXTRN _gfx_dacAnimate:FAR

_DATA segment word public 'DATA'
EXTRN _curViewNo:WORD
EXTRN _hudBottomY:WORD
EXTRN _frameSyncPending:BYTE
EXTRN _missionDoneSignal:BYTE
_DATA ends
DGROUP group _DATA

_TEXT segment byte public 'CODE'
    assume cs:_TEXT, ds:DGROUP

EXTRN _renderView:NEAR
EXTRN _renderHudFrame:NEAR
EXTRN _stepFlightModel:NEAR
EXTRN _updateMission:NEAR

PUBLIC _runGameLoop
PUBLIC gameMainLoop

; ==== seg000:0x3c3b ====
_runGameLoop proc near
    push bp
    push si
    push di
    push es
    call gameMainLoop
    pop es
    pop di
    pop si
    pop bp
    retn
_runGameLoop endp
; ==== seg000:0x3c47 ====
gameMainLoop proc near
    call _renderView
    call _renderHudFrame
    cmp _curViewNo, 0
    jnz short loc_13C59
    call far ptr _drawHudTapesFar
loc_13C59:
    mov bx, 0
    mov ax, _hudBottomY
    call far ptr _gfx_dacAnimate
    mov _frameSyncPending, 1
    call _stepFlightModel
    call _updateMission
    cmp _missionDoneSignal, 0
    jz short gameMainLoop
    retn
gameMainLoop endp

_TEXT ends

END
