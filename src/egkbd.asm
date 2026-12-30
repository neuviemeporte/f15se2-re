; egkbd.asm - keyboard interrupt, to steer with the keys
;
; Any key that points in a direction moves the stick for as long as it is held. The
; numeric keypad only does so when it isn't used for digits.

.8086

DIR_UP equ 1
DIR_DOWN equ 2
DIR_LEFT equ 4
DIR_RIGHT equ 8
FIRST_DIR_KEY equ 29h
LAST_DIR_KEY equ 51h

CENTER equ 80h
PART_WAY equ 5Ah
ALL_THE_WAY equ 7Fh
DOUBLE_PRESS_TICKS equ 5 ; about 0.3 seconds

KEYBOARD_PORT equ 60h
KEY_RELEASED equ 80h ; in a scan code
PREFIX_E0 equ 0E0h ; before the keys that the first keyboards didn't have
PREFIX_E1 equ 0E1h ; before Pause

INT9_VECTOR equ 24h
; In the BIOS data segment
BIOS_DATA equ 40h
KEY_FLAGS equ 17h
SHIFT_KEYS equ 3
NUM_LOCK equ 20h
BUFFER_HEAD equ 1Ah
BUFFER_TAIL equ 1Ch
CLOCK equ 6Ch
BUFFER_START equ 80h
BUFFER_END equ 82h

DGROUP GROUP NULL, _DATA, _BSS
NULL SEGMENT WORD PUBLIC 'BEGDATA'
NULL ENDS
_DATA SEGMENT WORD PUBLIC 'DATA'
_joyRawX db 0
_joyRawY db 0
kbdActiveScan db 0 ; entry in kbdDirKeyTable of the key that is held, or 0
kbdLastTick dw 0 ; when it was pressed
kbdPrevScan db 0
kbdLastDirKey db 0 ; like kbdActiveScan, but kept after it is released
kbdDelayCounter db 0 ; scan codes to ignore
; DIR_* for the keys from FIRST_DIR_KEY on. 80h is the 5, which points nowhere but
; keeps the other keys from working while it is held
kbdDirKeyTable db 1, 0, 4, 27 dup(0), 5, 1, 9, 2, 4, 80h, 8, 8, 6, 2, 0Ah
_DATA ENDS
_BSS SEGMENT WORD PUBLIC 'BSS'
_BSS ENDS

; kbdInt9Handler sets joyRawX (left and right) and joyRawY (up and down), with 80h
; as the center. stepFlightModel scales them by kbdSensitivity into joyAxes.
PUBLIC _joyRawX
PUBLIC _joyRawY
PUBLIC kbdActiveScan
PUBLIC kbdLastTick
PUBLIC kbdPrevScan
PUBLIC kbdLastDirKey
PUBLIC kbdDelayCounter
PUBLIC kbdDirKeyTable

seg003 SEGMENT WORD PUBLIC 'CODE'
ASSUME CS:seg003, DS:DGROUP, SS:DGROUP

; void far setInt9Handler(void)
; Install kbdInt9Handler, with the stick in the center and Num Lock off
    PUBLIC _setInt9Handler
_setInt9Handler proc far
    push ds
    mov ax, BIOS_DATA
    mov ds, ax
    and byte ptr ds:KEY_FLAGS, 0FFh - NUM_LOCK
    xor ax, ax
    mov ss:kbdActiveScan, al
    mov ss:kbdLastTick, ax
    mov ss:kbdPrevScan, al
    mov ss:kbdLastDirKey, al
    mov ss:kbdDelayCounter, al
    mov byte ptr ss:_joyRawX, CENTER
    mov byte ptr ss:_joyRawY, CENTER

    xor ax, ax
    mov ds, ax
    mov bx, INT9_VECTOR
    mov ax, [bx]
    mov dx, [bx+2]
    mov word ptr cs:savedInt9Ofs, ax
    mov word ptr cs:savedInt9Seg, dx

    mov ax, offset kbdInt9Handler
    mov dx, cs
    cli
    mov [bx], ax
    mov [bx+2], dx
    sti
    pop ds
    retf
_setInt9Handler endp

; void far restoreInt9Handler(void)
    PUBLIC _restoreInt9Handler
_restoreInt9Handler proc far
    push ds
    xor ax, ax
    mov ds, ax
    mov bx, INT9_VECTOR
    mov ax, word ptr cs:savedInt9Ofs
    mov dx, word ptr cs:savedInt9Seg
    cli
    mov [bx], ax
    mov [bx+2], dx
    sti
    pop ds
    retf
_restoreInt9Handler endp

; Interrupt 9, for each key that is pressed or released
;
; The old handler still puts the key in the buffer of the BIOS afterwards.
kbdInt9Handler proc near
    sti
    pushf
    push ds
    push es
    push ax
    push bx
    mov ax, DGROUP
    mov ds, ax
    mov ax, BIOS_DATA
    mov es, ax
    mov ah, kbdDelayCounter
    or ah, ah
    jz short @@checkScan

    ; Ignore AH - 1 scan codes after this one
@@delayKey:
    dec ah
    mov kbdDelayCounter, ah
    jmp @@flushKbd

@@checkScan:
    in al, KEYBOARD_PORT
    cmp kbdPrevScan, PREFIX_E0
    mov kbdPrevScan, al
    jz short @@processKey
    cmp al, PREFIX_E0
    mov ah, 1
    jz short @@delayKey
    cmp al, PREFIX_E1
    mov ah, 3
    jz short @@delayKey

    ; The keypad gives digits with either Num Lock or Shift, but not with both
    xor ah, ah
    test byte ptr es:KEY_FLAGS, NUM_LOCK
    jz short @@noNumLock
    xor ah, 1
@@noNumLock:
    test byte ptr es:KEY_FLAGS, SHIFT_KEYS
    jz short @@noShift
    xor ah, 1
@@noShift:
    or ah, ah
    jz short @@processKey
@@jumpFlush:
    jmp @@flushKbd

@@processKey:
    mov ah, al
    and al, 0FFh - KEY_RELEASED
    cmp al, LAST_DIR_KEY
    ja short @@flushKbd
    sub al, FIRST_DIR_KEY
    jb short @@flushKbd
    mov bx, offset DGROUP:kbdDirKeyTable
    xlat
    or al, al
    jz short @@flushKbd
    test ah, KEY_RELEASED
    jnz short @@keyRelease
    cmp kbdActiveScan, 0
    jnz short @@flushKbd

    ; Go all the way if the same key was pressed twice in a short time
    mov kbdActiveScan, al
    cmp kbdLastDirKey, al
    mov kbdLastDirKey, al
    jnz short @@newKey
    mov bx, es:CLOCK
    sub bx, kbdLastTick
    cmp bx, DOUBLE_PRESS_TICKS
    mov bh, ALL_THE_WAY
    jb short @@setSpeed

@@newKey:
    mov bh, PART_WAY

    ; BL is left or up, BH is right or down
@@setSpeed:
    mov bl, CENTER
    sub bl, bh
    add bh, CENTER
    test al, DIR_UP
    jz short @@noUp
    mov byte ptr [_joyRawY], bl
@@noUp:
    test al, DIR_DOWN
    jz short @@noDown
    mov byte ptr [_joyRawY], bh
@@noDown:
    test al, DIR_LEFT
    jz short @@noLeft
    mov byte ptr [_joyRawX], bl
@@noLeft:
    test al, DIR_RIGHT
    jz short @@noRight
    mov byte ptr [_joyRawX], bh
@@noRight:
    mov bx, es:CLOCK
    mov kbdLastTick, bx
    jmp short @@flushKbd

@@keyRelease:
    cmp kbdActiveScan, al
    jnz short @@flushKbd
    mov kbdActiveScan, 0
    mov byte ptr [_joyRawX], CENTER
    mov byte ptr [_joyRawY], CENTER

    ; Remove the keys from the buffer that are the same as the one after them, so that
    ; holding a key doesn't fill it
@@flushKbd:
    mov bx, es:BUFFER_HEAD
    cmp bx, es:BUFFER_TAIL
    jz short @@done
    mov ax, es:[bx]
@@flushLoop:
    add bx, 2
    cmp bx, es:BUFFER_END
    jb short @@noWrap
    mov bx, es:BUFFER_START
@@noWrap:
    cmp bx, es:BUFFER_TAIL
    jz short @@done
    cmp ax, es:[bx]
    jnz short @@done
    mov es:BUFFER_HEAD, bx
    jmp short @@flushLoop

@@done:
    pop bx
    pop ax
    pop es
    pop ds
    popf
    cli
    db 0EAh ; jmp far
savedInt9Ofs dw 0
savedInt9Seg dw 0
kbdInt9Handler endp

seg003 ENDS

END
