; egkbd.asm - keyboard interrupt, to steer with the keys
; Contains setInt9Handler, restoreInt9Handler, and the keyboard ISR

.8086

DGROUP GROUP NULL, _DATA, _BSS
NULL SEGMENT WORD PUBLIC 'BEGDATA'
NULL ENDS
_DATA SEGMENT WORD PUBLIC 'DATA'
_joyRawX db 0
_joyRawY db 0
kbdActiveScan db 0
kbdLastTick dw 0
kbdPrevScan db 0
kbdLastDirKey db 0
kbdDelayCounter db 0
; directions of the keys from scan code 29h: 1 left, 2 right, 4 up, 8 down
kbdDirKeyTable db 1, 0, 4, 27 dup(0), 5, 1, 9, 2, 4, 80h, 8, 8, 6, 2, 0Ah
_DATA ENDS
_BSS SEGMENT WORD PUBLIC 'BSS'
_BSS ENDS

; kbdInt9Handler writes the keyboard virtual-stick RAW axes to joyRawX/joyRawY
; (DGROUP 0x56e8/0x56e9), which setInt9Handler initializes to center (0x80).
; stepFlightModel's keyboard path reads them, scales by the gain (a15flt+0F2h),
; and writes the result to joyAxes (0x56e4/0x56e5), which the stick dot
; (renderHudFrame/egtacmap) displays. Writing 0x56e4/0x56e5 here directly let
; stepFlightModel overwrite the deflection with a centered value -> the stick
; only reacted intermittently. joyRawX=Up/Down (pitch), joyRawY=Left/Right.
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

; offset 0x0006
    PUBLIC _setInt9Handler
_setInt9Handler proc far
    push ds
    mov ax, 40h
    mov ds, ax
    and byte ptr ds:17h, 0DFh
    xor ax, ax
    mov ss:kbdActiveScan, al
    mov ss:kbdLastTick, ax
    mov ss:kbdPrevScan, al
    mov ss:kbdLastDirKey, al
    mov ss:kbdDelayCounter, al
    mov byte ptr ss:_joyRawX, 80h
    mov byte ptr ss:_joyRawY, 80h
    xor ax, ax
    mov ds, ax
    mov bx, 24h
    mov ax, [bx]
    mov dx, [bx+2]
    mov word ptr cs:savedInt9Ofs, ax
    mov word ptr cs:savedInt9Seg, dx
    ; Install kbdInt9Handler into IVT
    mov ax, offset kbdInt9Handler
    mov dx, cs
    cli
    mov [bx], ax
    mov [bx+2], dx
    sti
    pop ds
    retf
_setInt9Handler endp

; offset 0x0056
    PUBLIC _restoreInt9Handler
_restoreInt9Handler proc far
    push ds
    xor ax, ax
    mov ds, ax
    mov bx, 24h
    mov ax, word ptr cs:savedInt9Ofs
    mov dx, word ptr cs:savedInt9Seg
    cli
    mov [bx], ax
    mov [bx+2], dx
    sti
    pop ds
    retf
_restoreInt9Handler endp

; offset 0x0070
kbdInt9Handler proc near
    sti
    pushf
    push ds
    push es
    push ax
    push bx
    mov ax, DGROUP
    mov ds, ax
    mov ax, 40h
    mov es, ax
    mov ah, kbdDelayCounter
    or ah, ah
    jz short @@checkScan
@@delayKey:
    dec ah
    mov kbdDelayCounter, ah
    jmp @@flushKbd
@@checkScan:
    in al, 60h
    cmp kbdPrevScan, 0E0h
    mov kbdPrevScan, al
    jz short @@processKey
    cmp al, 0E0h
    mov ah, 1
    jz short @@delayKey
    cmp al, 0E1h
    mov ah, 3
    jz short @@delayKey
    xor ah, ah
    test byte ptr es:17h, 20h
    jz short @@noNumLock
    xor ah, 1
@@noNumLock:
    test byte ptr es:17h, 3
    jz short @@noShift
    xor ah, 1
@@noShift:
    or ah, ah
    jz short @@processKey
@@jumpFlush:
    jmp @@flushKbd
@@processKey:
    mov ah, al
    and al, 7Fh
    cmp al, 51h
    ja short @@flushKbd
    sub al, 29h
    jb short @@flushKbd
    mov bx, offset DGROUP:kbdDirKeyTable
    xlat
    or al, al
    jz short @@flushKbd
    test ah, 80h
    jnz short @@keyRelease
    cmp kbdActiveScan, 0
    jnz short @@flushKbd
    mov kbdActiveScan, al
    cmp kbdLastDirKey, al
    mov kbdLastDirKey, al
    jnz short @@newKey
    mov bx, es:6Ch
    sub bx, kbdLastTick
    cmp bx, 5
    mov bh, 7Fh
    jb short @@setSpeed
@@newKey:
    mov bh, 5Ah
@@setSpeed:
    mov bl, 80h
    sub bl, bh
    add bh, 80h
    test al, 1
    jz short @@noLeft
    mov byte ptr [_joyRawY], bl
@@noLeft:
    test al, 2
    jz short @@noRight
    mov byte ptr [_joyRawY], bh
@@noRight:
    test al, 4
    jz short @@noUp
    mov byte ptr [_joyRawX], bl
@@noUp:
    test al, 8
    jz short @@noDown
    mov byte ptr [_joyRawX], bh
@@noDown:
    mov bx, es:6Ch
    mov kbdLastTick, bx
    jmp short @@flushKbd
@@keyRelease:
    cmp kbdActiveScan, al
    jnz short @@flushKbd
    mov kbdActiveScan, 0
    mov byte ptr [_joyRawX], 80h
    mov byte ptr [_joyRawY], 80h
@@flushKbd:
    mov bx, es:1Ah
    cmp bx, es:1Ch
    jz short @@done
    mov ax, es:[bx]
@@flushLoop:
    add bx, 2
    cmp bx, es:82h
    jb short @@noWrap
    mov bx, es:80h
@@noWrap:
    cmp bx, es:1Ch
    jz short @@done
    cmp ax, es:[bx]
    jnz short @@done
    mov es:1Ah, bx
    jmp short @@flushLoop
@@done:
    pop bx
    pop ax
    pop es
    pop ds
    popf
    cli
    db 0EAh         ; far jump opcode
savedInt9Ofs dw 0   ; offset 0x0185
savedInt9Seg dw 0   ; offset 0x0187
kbdInt9Handler endp

seg003 ENDS

END
