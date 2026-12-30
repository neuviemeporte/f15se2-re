; joystick.asm - joystick input, in a code segment of its own
.8086

; without .MODEL, because that adds an empty code segment, aligned to a word
_DATA segment word public 'DATA'
_DATA ends
DGROUP group _DATA

PUBLIC _centerJoystick
PUBLIC resetJoyAxis
PUBLIC _pollJoystick
PUBLIC readJoyPort
PUBLIC normalizeJoyAxis
PUBLIC _saveJoystickData
PUBLIC _loadJoystickData
PUBLIC _joyAxes

JOYSTICK_PORT equ 201h

_DATA segment

; These 20 words are the calibration that is passed on between the programs.
; There is room for four axes, two are used.
joyMinValues dw 4 dup(0)
joyMaxValues dw 4 dup(0)
joyCenterValues dw 4 dup(0)
joyRangeBelow dw 4 dup(0)
joyRangeAbove dw 4 dup(0)

joyRawAxes dw 4 dup(0)
_joyAxes db 4 dup(0) ; 0-255, 80h is centered

_DATA ends

JOYSTICK_TEXT segment byte public 'CODE'
    assume cs:JOYSTICK_TEXT, ds:DGROUP

; void far centerJoystick(void)
; Take the current position as the center and forget the range
_centerJoystick proc far
    call readJoyPort
    mov bx, 0
    call resetJoyAxis
    mov bx, 1
    call resetJoyAxis
    ret
_centerJoystick endp

; Take the current value of an axis as its center and forget its range
; In:   BX      axis
; Uses: AX BX
resetJoyAxis proc near
    shl bx, 1
    mov ax, joyRawAxes[bx]
    mov joyCenterValues[bx], ax
    mov joyMinValues[bx], ax
    mov joyMaxValues[bx], ax
    ret
resetJoyAxis endp

; int far pollJoystick(void)
; Read the joystick into joyAxes, and return its first two bytes
_pollJoystick proc far
    call readJoyPort
    mov bx,0
    call normalizeJoyAxis
    mov bx,1
    call normalizeJoyAxis
    mov ax,word ptr _joyAxes
    ret
_pollJoystick endp

; Read both axes of the joystick
; Out:  joyRawAxes
; Uses: AX BX CX DX
;
; Writing to the port sets a bit for each axis, which stays set longer the further
; right or down the stick is. BX and BP count for how long.
readJoyPort proc near
    push bp
    xor bx,bx
    xor bp,bp
    mov cx,0FFFFh
    mov dx,JOYSTICK_PORT
    cli
    out dx,al
    jmp short $+2
    jmp short $+2

joyReadLoop:
    in al,dx
    and al,3
    jz short joyReadDone
    shr al,1
    adc bx,0
    shr al,1
    adc bp,0
    loop joyReadLoop

joyReadDone:
    sti
    mov word ptr joyRawAxes,bx
    mov word ptr joyRawAxes+2,bp
    pop bp
    ret
readJoyPort endp

; Turn joyRawAxes into joyAxes for one axis
; In:   BX      axis
; Out:  joyAxes 80h in the center. Below it 7Fh - 80h * distance / joyRangeBelow, and
;               above it 80h + 80h * distance / joyRangeAbove
; Uses: AX DX
;
; A value outside of the range so far gives 0 or 0FFh, and makes the range larger.
normalizeJoyAxis proc near
    shl bx,1
    mov ax,joyRawAxes[bx]
    mov dx,ax
    sub dx,joyCenterValues[bx]
    jc short joyBelowCenter
    ja short joyAboveCenter
    mov ah,80h
    jmp short joyNormDone
    nop

joyBelowCenter:
    neg dx
    cmp ax,joyMinValues[bx]
    ja short joyNormBelow
    mov joyMinValues[bx],ax
    mov joyRangeBelow[bx],dx
    mov ah,0
    jmp short joyNormDone
    nop

joyNormBelow:
    xor ax,ax
    div joyRangeBelow[bx]
    not ax
    shr ax,1
    jmp short joyNormDone
    nop

joyAboveCenter:
    cmp ax,joyMaxValues[bx]
    jc short joyNormAbove
    mov joyMaxValues[bx],ax
    mov joyRangeAbove[bx],dx
    mov ah,0FFh
    jmp short joyNormDone
    nop

joyNormAbove:
    xor ax,ax
    div joyRangeAbove[bx]
    shr ax,1
    add ah,80h

joyNormDone:
    shr bx,1
    mov _joyAxes[bx],ah
    ret
normalizeJoyAxis endp

; void far saveJoystickData(int far *data)
_saveJoystickData proc far
    mov bx, sp
    push si
    push di
    push es
    mov si, offset DGROUP:joyMinValues
    les di, [bx+4]
    mov cx, 20
    rep movsw
    pop es
    pop di
    pop si
    ret
_saveJoystickData endp

; void far loadJoystickData(const int far *data)
_loadJoystickData proc far
    mov bx,sp
    push si
    push di
    push ds
    push es
    lds si,dword ptr [bx+4]
    mov di,offset DGROUP:joyMinValues
    push ss
    pop es
    mov cx, 20
    rep movsw
    pop es
    pop ds
    pop di
    pop si
    ret
_loadJoystickData endp

JOYSTICK_TEXT ends

END
