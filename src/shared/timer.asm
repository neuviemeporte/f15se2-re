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

; Counter 0 of the timer chip runs at 1193182 Hz
TIMER_PORT equ 40h
TIMER_CONTROL_PORT equ 43h
TIMER_MODE_3 equ 36h ; counts down by 2, and interrupts each time it starts again
TIMER_LATCH equ 0

CRT_PORT equ 463h ; in the BIOS data: port of the video controller. Its status is 6 further
MONO_STATUS_PORT equ 3BAh

SYNC_INTERVAL equ 20 ; how many ticks until the timer is brought in step again
NOISE_DIVISOR equ 0F89h ; 300 Hz
DEFAULT_DIVISOR equ 4DAEh ; 60 Hz
DEFAULT_MODE equ 5

.DATA

_frameSyncPending label byte ; only egame.exe uses this, to wait for the next tick
timerFlag db 0
_timerHandlerInstalled db 0
; time since the old handler was called, which wants to be called each 10000h
timerCountLo dw 0
timerCountHi dw 0
timerTarget dw 0 ; what timerDivisor should be
timerDivisor dw 0 ; time between two interrupts
timerTickCnt dw 0 ; how often timerIrqCallback started the timer again, not used
timerReload dw 0 ; interrupts per tick
timerDivider db 0 ; ticks until the timer is brought in step again
timerMode dw 0 ; interrupts per screen refresh
timerCalSumLo dw 0 ; time between two screen refreshes
timerCalSumHi dw 0
timerSyncRetrace db 0 ; 0 if the timer runs on its own
timerTick dw 0 ; interrupts until the next tick
timerRetrace dw 0 ; how long timerIrqCallback waited, not used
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

; void setTimerIrqHandler(void)
; Measure the refresh rate of the screen and start to tick with it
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

; void restoreTimerIrqHandler(void)
; Give the timer back to the BIOS, at its 18.2 Hz
_restoreTimerIrqHandler proc near
    mov al, TIMER_MODE_3
    out TIMER_CONTROL_PORT, al
    jmp short $+2
    xor al, al
    out TIMER_PORT, al
    jmp short $+2
    out TIMER_PORT, al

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

; Interrupt 8, the timer
;
; Counts a tick after timerReload interrupts. The old handler is only called when it
; is due, so that the clock of DOS stays right.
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
    jnz short timerIsrTickDone
    mov ax, timerReload
    mov timerTick, ax
    call timerIrqCallback
    mov timerFlag, 0
    call increaseTimerCounters

timerIsrTickDone:
    cmp timerReload, 1
    jz short timerIsrNoiseDone
    call far ptr _audio_noiseTick

timerIsrNoiseDone:
    cmp timerCountHi, 0
    jnz short timerIsrChainOld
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

timerIsrChainOld:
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

; Bring the timer in step with the screen, once in SYNC_INTERVAL ticks, by waiting for
; the vertical retrace and then starting the timer again
; Uses: AX BX CX DX ES
;
; While waiting, BL is the last state of the horizontal retrace and CX counts how
; often it changed. If that is too often, there is something wrong with the retrace
; and the timer runs on its own from then on.
timerIrqCallback proc near
    dec timerDivider
    jnz short timerCbEnd
    mov timerDivider, SYNC_INTERVAL
    cmp timerSyncRetrace, 0
    jz short timerCbInStep
    xor bl, bl
    xor cx, cx
    mov es, cx
    mov dx, es:[CRT_PORT]
    add dx, 6
    cmp dx, MONO_STATUS_PORT
    jz short timerCbMono

timerCbColor:
    cli
    in al, dx
    test al, 8
    jnz short timerCbInStep
    sti
    and al, 1
    cmp al, bl
    jz short timerCbColor
    xor bl, 1
    loop timerCbColor
    jmp short timerCbTimeout

    ; BUGFIX: goes on in the loop for color, which looks at another bit
timerCbMono:
    cli
    in al, dx
    test al, 80h
    jz short timerCbInStep
    sti
    and al, 1
    cmp al, bl
    jz short timerCbColor
    xor bl, 1
    loop timerCbMono

timerCbTimeout:
    mov timerSyncRetrace, 0
    jmp short timerCbEnd

timerCbInStep:
    mov dx, timerDivisor
    cmp dx, timerTarget
    jz short timerCbRestart
    mov dx, timerTarget
    mov timerDivisor, dx

timerCbRestart:
    mov al, TIMER_MODE_3
    out TIMER_CONTROL_PORT, al
    jmp short $+2
    mov al, dl
    out TIMER_PORT, al
    jmp short $+2
    mov al, dh
    out TIMER_PORT, al
    inc timerTickCnt
    neg cx
    mov timerRetrace, cx
    jz short timerCbEnd
    inc timerTick

timerCbEnd:
    sti
    ret
timerIrqCallback endp

; Measure the time between two screen refreshes, and choose the speed of the timer
; Out:  timerCalSumLo   the time
;       timerMode       how many interrupts of about 300 Hz fit in it
;       timerDivisor, timerTarget
;                       the time between two interrupts
; Uses: AX BX CX DX ES
;
; If timerMode isn't 4 to 6, which is 46 to 79 Hz, it isn't a screen refresh that was
; measured. Then the timer runs on its own.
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

    ; The sum of the time between 16 refreshes
timerCalLoop:
    push bx
    call manipulateTimer
    pop bx
    sub bx, ax
    add timerCalSumLo, bx
    adc timerCalSumHi, 0
    mov bx, ax
    loop timerCalLoop

    ; Twice the time, because the timer counts down by 2
    mov ax, timerCalSumLo
    mov dx, timerCalSumHi
    add timerCountLo, ax
    adc timerCountHi, dx
    mov cx, 10h
    div cx
    shr ax, 1
    mov timerCalSumLo, ax

    ; A bit more, to round the number of interrupts
    mov bx, ax
    shr bx, 1
    shr bx, 1
    shr bx, 1
    shr bx, 1
    add ax, bx
    xor dx, dx
    mov bx, NOISE_DIVISOR
    div bx
    cmp ax, word ptr 4
    jb short timerCalNoSync
    cmp ax, word ptr 6
    ja short timerCalNoSync
    jmp short timerCalSetMode
    nop

timerCalNoSync:
    mov timerSyncRetrace, 0
    mov timerCalSumLo, DEFAULT_DIVISOR
    mov ax, DEFAULT_MODE

timerCalSetMode:
    mov timerMode, ax
    cmp timerReload, 1
    jz short timerCalReloadDone
    mov timerReload, ax

timerCalReloadDone:
    mov ax, timerCalSumLo
    xor dx, dx
    div timerReload
    mov timerDivisor, ax
    mov timerTarget, ax
    popf
    ret
calibrateTimerSpeed endp

; Wait for the start of a vertical retrace and read the timer
; Out:  AX      the timer, which counts down, or 0 if there was no retrace
; Uses: BX DX ES
manipulateTimer proc near
    pushf
    cli
    xor ax, ax
    mov es, ax
    mov dx, es:CRT_PORT
    add dx, 6
    cmp dx, MONO_STATUS_PORT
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
    mov al, TIMER_LATCH
    out TIMER_CONTROL_PORT, al
    jmp short $+2
    in al, TIMER_PORT
    jmp short $+2
    mov bl, al
    in al, TIMER_PORT
    jmp short $+2
    mov bh, al

@@timeout:
    mov ax, bx
    popf
    ret
manipulateTimer endp

; int getTimeOfDay(void)
; Returns the low word of the clock of the BIOS, which counts at 18.2 Hz
_getTimeOfDay proc near
    xor ah, ah
    int 1Ah
    mov ax, dx
    ret
_getTimeOfDay endp

; Count a tick, and let the overlays do what they do for each
; Uses: all registers
increaseTimerCounters proc near
IFDEF EGAME
    inc _frameTimingAccum
    inc _timerTickByte
    call far ptr _gfx_dacCycle

    ; Returns more than 0 to run faster, for noise, less to run slower, or 0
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
