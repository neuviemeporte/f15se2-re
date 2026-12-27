; timer.asm - timer interrupt, running in step with the screen refresh if possible
;
; start.exe lets the sound overlay play music from it (MUSIC). In egame.exe the sound
; overlay also chooses how often it runs, and it counts the time for each frame (EGAME).
.8086
.MODEL SMALL

IFDEF MUSIC
EXTRN _audio_timerTick:FAR
ENDIF
IFDEF EGAME
EXTRN _audio_timerTick:FAR
EXTRN _gfx_dacCycle:FAR
ENDIF
EXTRN _audio_noiseTick:FAR

PUBLIC _setTimerIrqHandler
PUBLIC _restoreTimerIrqHandler
PUBLIC _setTimerModeSync
PUBLIC _setTimerModeSingle
PUBLIC timerIrqHandler
PUBLIC timerIrqCallback
PUBLIC calibrateTimerSpeed
PUBLIC manipulateTimer
PUBLIC _getTimeOfDay
PUBLIC increaseTimerCounters
PUBLIC _timerHandlerInstalled
IFDEF EGAME
PUBLIC _frameSyncPending
PUBLIC _frameTimingAccum
PUBLIC _timerTickByte
ELSE
PUBLIC _timerCounter
PUBLIC _timerCounter2
PUBLIC _timerCounter3
PUBLIC _timerCounter4
ENDIF

.DATA

_frameSyncPending label byte ; only egame.exe uses this, to wait for the next tick
timerFlag db 0
_timerHandlerInstalled db 0
timerCountLo dw 0
timerCountHi dw 0
timerTarget dw 0
timerDivisor dw 0
timerTickCnt dw 0
timerReload dw 0 ; interrupts per tick
timerDivider db 0
timerMode dw 0 ; interrupts per screen refresh
timerCalSumLo dw 0
timerCalSumHi dw 0
timerSyncRetrace db 0
timerTick dw 0
timerRetrace dw 0
    dw 0 ; not used
IFDEF EGAME
_frameTimingAccum dw 0 ; ticks since the frame rate was last measured
_timerTickByte db 0 ; ticks, never set back
ELSE
; count ticks, whoever uses them sets them back to 0
_timerCounter db 0
_timerCounter2 db 0
_timerCounter3 db 0
_timerCounter4 db 0
ENDIF

.CODE

_setTimerIrqHandler proc near
    mov timerReload, 1
    mov timerTick, 1
    mov timerCountLo, 0
    mov timerCountHi, 0
    call calibrateTimerSpeed
    mov ah, 35h
    mov al, 8
    int 21h
    mov word ptr cs:timerOldIsr, bx
    mov word ptr cs:timerOldIsr+2, es
    push ds
    mov ah, 25h
    mov al, 8
    lds dx, cs:timerIrqAddr
    int 21h
    pop ds
    mov _timerHandlerInstalled, 1
    ret
_setTimerIrqHandler endp

_restoreTimerIrqHandler proc near
    mov al, 36h
    out 43h, al
    jmp short $+2
    xor al, al
    out 40h, al
    jmp short $+2
    out 40h, al
    push ds
    mov ah, 25h
    mov al, 8
    lds dx, dword ptr cs:timerOldIsr
    int 21h
    pop ds
    mov _timerHandlerInstalled, 0
    ret
_restoreTimerIrqHandler endp

; void setTimerModeSync(void) - several interrupts for each screen refresh
_setTimerModeSync proc near
    mov bx, timerMode
    mov timerReload, bx
    mov ax, timerCalSumLo
    xor dx, dx
    div bx
    mov timerTarget, ax
    mov timerDivider, 1
    ret
_setTimerModeSync endp

; void setTimerModeSingle(void) - one interrupt for each screen refresh
_setTimerModeSingle proc near
    mov timerReload, 1
    mov ax, timerCalSumLo
    mov timerTarget, ax
    mov timerDivider, 1
    ret
_setTimerModeSingle endp

timerIrqAddr dd timerIrqHandler

timerIrqHandler proc far
    sti
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    push bp
    push ds
    push es
    mov ax, @data
    mov ds, ax
    mov ax, timerDivisor
    add timerCountLo, ax
    adc timerCountHi, 0
    dec timerTick
    jnz short timerIsr_skipReload
    mov ax, timerReload
    mov timerTick, ax
    call timerIrqCallback
    mov timerFlag, 0
    call increaseTimerCounters
timerIsr_skipReload:
    cmp timerReload, 1
    jz short timerIsr_skipFarCall
    call far ptr _audio_noiseTick
timerIsr_skipFarCall:
    cmp timerCountHi, 0
    jnz short timerIsr_chainOld
    mov al, 20h
    out 20h, al
    pop es
    pop ds
    pop bp
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    iret
timerIsr_chainOld:
    dec timerCountHi
    pop es
    pop ds
    pop bp
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    cli
    db 0EAh ; jmp far
timerOldIsr dd 0
timerIrqHandler endp

timerIrqCallback proc near
    dec timerDivider
    jnz short timerCb_end
    mov timerDivider, 14h
    cmp timerSyncRetrace, 0
    jz short timerCb_reprogram
    xor bl, bl
    xor cx, cx
    mov es, cx
    mov dx, es:[463h]
    add dx, 6
    cmp dx, 3BAh
    jz short timerCb_mono
timerCb_color:
    cli
    in al, dx
    test al, 8
    jnz short timerCb_reprogram
    sti
    and al, 1
    cmp al, bl
    jz short timerCb_color
    xor bl, 1
    loop timerCb_color
    jmp short timerCb_timeout
timerCb_mono:
    cli
    in al, dx
    test al, 80h
    jz short timerCb_reprogram
    sti
    and al, 1
    cmp al, bl
    jz short timerCb_color
    xor bl, 1
    loop timerCb_mono
timerCb_timeout:
    mov timerSyncRetrace, 0
    jmp short timerCb_end
timerCb_reprogram:
    mov dx, timerDivisor
    cmp dx, timerTarget
    jz short timerCb_doReprogram
    mov dx, timerTarget
    mov timerDivisor, dx
timerCb_doReprogram:
    mov al, 36h
    out 43h, al
    jmp short $+2
    mov al, dl
    out 40h, al
    jmp short $+2
    mov al, dh
    out 40h, al
    inc timerTickCnt
    neg cx
    mov timerRetrace, cx
    jz short timerCb_end
    inc timerTick
timerCb_end:
    sti
    ret
timerIrqCallback endp

calibrateTimerSpeed proc near
    pushf
    cli
    mov timerDivider, 1
    xor ax, ax
    mov timerSyncRetrace, 1
    mov timerCalSumLo, ax
    mov timerCalSumHi, ax
    call manipulateTimer
    mov bx, ax
    mov cx, 10h
timerCal_loop:
    push bx
    call manipulateTimer
    pop bx
    sub bx, ax
    add timerCalSumLo, bx
    adc timerCalSumHi, 0
    mov bx, ax
    loop timerCal_loop
    mov ax, timerCalSumLo
    mov dx, timerCalSumHi
    add timerCountLo, ax
    adc timerCountHi, dx
    mov cx, 10h
    div cx
    shr ax, 1
    mov timerCalSumLo, ax
    mov bx, ax
    shr bx, 1
    shr bx, 1
    shr bx, 1
    shr bx, 1
    add ax, bx
    xor dx, dx
    mov bx, 0F89h
    div bx
    cmp ax, word ptr 4
    jb short timerCal_noSync
    cmp ax, word ptr 6
    ja short timerCal_noSync
    jmp short timerCal_setMode
    nop
timerCal_noSync:
    mov timerSyncRetrace, 0
    mov timerCalSumLo, 4DAEh
    mov ax, 5
timerCal_setMode:
    mov timerMode, ax
    cmp timerReload, 1
    jz short timerCal_skip74
    mov timerReload, ax
timerCal_skip74:
    mov ax, timerCalSumLo
    xor dx, dx
    div timerReload
    mov timerDivisor, ax
    mov timerTarget, ax
    popf
    ret
calibrateTimerSpeed endp

manipulateTimer proc near
    pushf
    cli
    xor ax, ax
    mov es, ax
    mov dx, es:463h
    add dx, 6
    cmp dx, 3BAh
    jz short @@monochrome
    xor bx, bx
@@wait_retrace_off:
    dec bx
    jz short @@timeout
    in al, dx
    test al, 8
    jnz short @@wait_retrace_off
    xor bx, bx
@@wait_retrace_on:
    dec bx
    jz short @@timeout
    in al, dx
    test al, 8
    jz short @@wait_retrace_on
    jmp short @@read_timer
    nop
@@monochrome:
    xor bx, bx
@@wait_vblank_off:
    dec bx
    jz short @@timeout
    in al, dx
    test al, 80h
    jz short @@wait_vblank_off
    xor bx, bx
@@wait_vblank_on:
    dec bx
    jz short @@timeout
    in al, dx
    test al, 80h
    jnz short @@wait_vblank_on
@@read_timer:
    mov al, 0
    out 43h, al
    jmp short $+2
    in al, 40h
    jmp short $+2
    mov bl, al
    in al, 40h
    jmp short $+2
    mov bh, al
@@timeout:
    mov ax, bx
    popf
    ret
manipulateTimer endp

; int getTimeOfDay(void), the low word of the BIOS tick count
_getTimeOfDay proc near
    xor ah, ah
    int 1Ah
    mov ax, dx
    ret
_getTimeOfDay endp

increaseTimerCounters proc near
IFDEF EGAME
    inc _frameTimingAccum
    inc _timerTickByte
    call far ptr _gfx_dacCycle
    call far ptr _audio_timerTick
    or ax, ax
    jz short increaseDone
    js short increaseSingle
    jmp _setTimerModeSync
increaseSingle:
    jmp _setTimerModeSingle
increaseDone:
ELSE
    inc _timerCounter2
    inc _timerCounter3
    inc _timerCounter
    inc _timerCounter4
IFDEF MUSIC
    call far ptr _audio_timerTick
ENDIF
ENDIF
    ret
increaseTimerCounters endp

END
