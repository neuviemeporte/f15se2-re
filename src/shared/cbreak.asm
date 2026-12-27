; cbreak.asm - Ctrl+Break handler
.8086
.MODEL SMALL

PUBLIC _installCBreakHandler
PUBLIC _restoreCBreakHandler
PUBLIC getInterruptHandler
PUBLIC cbreakHandler
PUBLIC _cbreakHit

.DATA

_cbreakHit db 0 ; 0FFh after Ctrl+Break
origCBreakSeg dw 0
origCBreakOfs dw 0

.CODE

_installCBreakHandler proc near
    push si
    push di
    push dx
    push ds
    mov si, 6Ch    ; INT_CTRL_BREAK (1Bh) * 4
    call getInterruptHandler
    mov word ptr origCBreakOfs, bx
    mov word ptr origCBreakSeg, ax
    mov ax, seg @code
    mov dx, offset cbreakHandler
    mov ds, ax
    mov ax, 251Bh
    int 21h        ; DOS - SET INTERRUPT VECTOR
    pop ds
    pop dx
    pop di
    pop si
    ret
_installCBreakHandler endp

_restoreCBreakHandler proc near
    push ds
    mov ax, word ptr origCBreakSeg
    mov dx, word ptr origCBreakOfs
    mov ds, ax
    mov ax, 251Bh
    int 21h        ; DOS - SET INTERRUPT VECTOR
    pop ds
    ret
_restoreCBreakHandler endp

getInterruptHandler proc near
    push ds
    xor ax, ax
    mov ds, ax
    mov bx, [si]
    mov ax, [si+2]
    pop ds
    ret
getInterruptHandler endp

cbreakHandler proc far
    push ds
    push ax
    mov ax, @data
    mov ds, ax
    mov byte ptr _cbreakHit, 0FFh
    pop ax
    pop ds
    iret
cbreakHandler endp

END
