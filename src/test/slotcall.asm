; slotcall.asm - for the test of the graphics driver: load it, call its slots, and look
; at the pages it draws on
.8086
.MODEL SMALL

PUBLIC _loadDriver
PUBLIC _callSlot
PUBLIC _fillPattern
PUBLIC _sumWords
PUBLIC _firstSetWord

; struct SlotCall in driver.c
callAx equ 0
callBx equ 2
callCx equ 4
callDx equ 6
callSi equ 8
callDi equ 10
callBp equ 12
callEs equ 14
callSp equ 16
callSs equ 18 ; also DS
callTarget equ 20

DOS_LOAD_OVERLAY equ 4B03h

.CODE

savedSp dw 0
savedSs dw 0
params dw 0  ; the struct SlotCall
target dw 0, 0
slotBx dw 0
loadBlock dw 0, 0 ; for DOS: segment to load at, relocation factor

; int16 loadDriver(const char *filename, uint16 segment), returns 0 if it worked
_loadDriver proc near
    push bp
    mov bp, sp
    push si
    push di
    push ds
    mov dx, [bp+4]
    mov ax, [bp+6]
    mov cs:loadBlock, ax
    mov cs:loadBlock+2, ax
    push cs
    pop es
    mov bx, offset loadBlock

    ; DOS may change all registers, and also SS and SP
    mov cs:savedSp, sp
    mov cs:savedSs, ss
    mov ax, DOS_LOAD_OVERLAY
    int 21h
    mov ss, cs:savedSs
    mov sp, cs:savedSp
    jc loadFailed
    sub ax, ax
loadFailed:
    cld
    pop ds
    pop di
    pop si
    pop bp
    ret
_loadDriver endp

; void callSlot(struct SlotCall *call)
; Calls a slot with the registers and the stack in the struct, and stores the registers
; that it returns there. While it runs, DS and SS are those of the struct.
_callSlot proc near
    push bp
    mov bp, sp
    push si
    push di
    push ds
    push es
    mov bx, [bp+4]
    mov cs:params, bx
    mov cs:savedSp, sp
    mov cs:savedSs, ss
    mov ax, [bx+callTarget]
    mov cs:target, ax
    mov ax, [bx+callTarget+2]
    mov cs:target+2, ax
    mov ax, [bx+callBx]
    mov cs:slotBx, ax

    mov ax, [bx+callAx]
    mov cx, [bx+callCx]
    mov dx, [bx+callDx]
    mov si, [bx+callSi]
    mov di, [bx+callDi]
    mov bp, [bx+callBp]
    mov es, [bx+callEs]
    cli
    mov ss, [bx+callSs]
    mov sp, [bx+callSp]
    sti
    push ss
    pop ds
    mov bx, cs:slotBx
    call dword ptr cs:target

    ; back to our own stack and data, which has the struct
    mov cs:slotBx, bx
    mov bx, cs:params
    cli
    mov ss, cs:savedSs
    mov sp, cs:savedSp
    sti
    pushf                           ; the direction flag
    push ds
    push ss
    pop ds
    mov [bx+callAx], ax
    mov ax, cs:slotBx
    mov [bx+callBx], ax
    mov [bx+callCx], cx
    mov [bx+callDx], dx
    mov [bx+callSi], si
    mov [bx+callDi], di
    mov [bx+callBp], bp
    mov [bx+callEs], es
    pop [bx+callSs]                 ; the DS that the slot leaves
    pop [bx+callSp]                 ; the flags
    cld
    pop es
    pop ds
    pop di
    pop si
    pop bp
    ret
_callSlot endp

; void fillPattern(uint16 segment, uint16 offset, uint16 words, uint16 seed)
; Bytes from 0 to 7 in no visible order. With seed 0 they are all 0.
_fillPattern proc near
    push bp
    mov bp, sp
    push di
    mov es, [bp+4]
    mov di, [bp+6]
    mov cx, [bp+8]
    mov bx, [bp+10]
patternWord:
    mov ax, bx
    shl ax, 1
    shl ax, 1
    add bx, ax                      ; * 5
    or bx, bx
    jz patternStore
    add bx, 3619h
patternStore:
    mov al, bh
    mov ah, bh
    shr ah, 1
    shr ah, 1
    shr ah, 1
    and ax, 0707h
    stosw
    loop patternWord
    pop di
    pop bp
    ret
_fillPattern endp

; uint32 sumWords(uint16 segment, uint16 offset, uint16 words)
; A sum that depends on the order.
_sumWords proc near
    push bp
    mov bp, sp
    push si
    push ds
    mov cx, [bp+8]
    mov si, [bp+6]
    mov ds, [bp+4]
    sub bx, bx
    sub dx, dx
sumWord:
    lodsw
    add bx, ax
    adc dx, 0
    rol bx, 1
    xor dx, bx
    loop sumWord
    mov ax, bx
    pop ds
    pop si
    pop bp
    ret
_sumWords endp

; uint16 firstSetWord(uint16 segment, uint16 words)
; The offset of the first word that isn't 0, or the size if they all are.
_firstSetWord proc near
    push bp
    mov bp, sp
    push di
    mov es, [bp+4]
    mov cx, [bp+6]
    sub di, di
    sub ax, ax
    repe scasw
    je allClear
    sub di, 2
allClear:
    mov ax, di
    pop di
    pop bp
    ret
_firstSetWord endp

END
