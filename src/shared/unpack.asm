; unpack.asm - unpack a string from a compressed list
;
; Nothing calls it, but the picture decoder uses its dictionary.
.8086
.MODEL SMALL

PUBLIC picDictionary
PUBLIC _unpackString
PUBLIC lzwDecoderInit
PUBLIC lzwInitDictionary
PUBLIC lzwGetByte
PUBLIC lzwDecodeNext
PUBLIC lzwReadCode

DICTIONARY_SIZE equ 2048
STACK_SIZE equ 64
MAX_STRING equ 512
NO_CODE equ 0FFFFh ; previous code of the first byte of a string

; Not .DATA?, because these are stored in the file, as zeros
DGROUP group _BSS
_BSS segment word public 'BSS'
picDictionary db DICTIONARY_SIZE * 3 dup(0) ; previous code (word) and last byte of each code
lzwBitCount db 0 ; bits per code
lzwMaxBitCount db 0
lzwMaxCode dw 0 ; with lzwBitCount bits
lzwNextSlot dw 0 ; the code that is added next
lzwReadByte db 0 ; the last byte that was read
lzwBitPos db 0 ; how many of its bits are left
lzwStack db STACK_SIZE dup(0) ; the bytes of a code, the first one on top
lzwStackPtr dw 0
lzwPrevCode dw 0
lzwCurCode dw 0
lzwFirstChar db 0
_BSS ends

.CODE

; char *unpackString(int index, char *buf, int segment)
; Unpack the list at the start of the segment, and put string number index in buf.
; Each string ends with a 0. Returns buf.
_unpackString proc near
    push bp
    mov bp, sp
    push di
    mov ax, [bp+8]
    mov es, ax
    xor di, di
    call lzwDecoderInit

    mov cx, [bp+4]
    or cx, cx
    jz unpackStore
unpackSkip:
    call lzwGetByte
    or al, al
    jnz unpackSkip
    loop unpackSkip

unpackStore:
    mov bx, [bp+6]
    mov cx, MAX_STRING
unpackNext:
    push bx
    call lzwGetByte
    pop bx
    mov [bx], al
    inc bx
    or al, al
    loopnz unpackNext

    mov ax, [bp+6]
    pop di
    pop bp
    ret
_unpackString endp

; Start decoding
; In:   ES:DI   the packed data: a byte with the largest number of bits per code,
;               then the codes
; Out:  DI      behind that byte
; Uses: AX BX CX
lzwDecoderInit proc near
    call lzwInitDictionary
    mov lzwStackPtr, 0h
    mov lzwBitPos, 0h
    mov al, es:[di]
    inc di
    mov lzwMaxBitCount, al
    ret
lzwDecoderInit endp

; Empty the dictionary, so that only the 256 codes of single bytes are left
; Uses: AX BX CX
lzwInitDictionary proc near
    mov lzwBitCount, 9h
    mov lzwMaxCode, 1ffh
    mov lzwNextSlot, 100h

    mov bx, offset picDictionary
    mov ax, NO_CODE
    mov cx, DICTIONARY_SIZE
initFill:
    mov [bx], ax
    add bx, 3h
    loop initFill

    mov bx, offset picDictionary
    mov al, 0h
    mov cx, 100h
initValues:
    mov [bx+2], al
    inc al
    add bx, 3h
    loop initValues
    ret
lzwInitDictionary endp

; Get the next unpacked byte
; In:   ES:DI   the packed data
; Out:  AL      the byte
;       DI      behind what was read
; Uses: AH BX DX
lzwGetByte proc near
    mov bx, lzwStackPtr
    or bx, bx
    jnz getByteReady
    call lzwDecodeNext
getByteReady:
    dec lzwStackPtr
    mov bx, lzwStackPtr
    mov al, lzwStack[bx]
    ret
lzwGetByte endp

; Read a code and put its bytes on lzwStack
; In:   ES:DI   the packed data
; Out:  DI      behind what was read
; Uses: AX BX DX
;
; A string that is longer than the stack loses the bytes that don't fit.
lzwDecodeNext proc near
    push cx
    call lzwReadCode
    mov lzwCurCode, cx
    cmp cx, lzwNextSlot
    jl decodeChain

    ; The code isn't in the dictionary yet: it is the previous string, followed by
    ; the first byte of that string
    mov al, lzwFirstChar
    mov bx, lzwStackPtr
    mov lzwStack[bx], al
    inc lzwStackPtr
    mov cx, lzwPrevCode
    mov ax, lzwNextSlot
    mov lzwCurCode, ax

    ; From the last byte to the first. CX is the code
decodeChain:
    mov bx, offset picDictionary
    add bx, cx
    add bx, cx
    add bx, cx
    mov ax, [bx]
    inc ax
    jz decodeChainEnd
    dec ax
    mov cx, ax
    mov al, [bx+2]
    mov bx, lzwStackPtr
    cmp bx, STACK_SIZE
    jnc decodeCount
    mov lzwStack[bx], al
decodeCount:
    inc lzwStackPtr
    jmp decodeChain

decodeChainEnd:
    mov al, [bx+2]
    mov lzwFirstChar, al
    mov bx, lzwStackPtr
    mov lzwStack[bx], al
    inc lzwStackPtr

    ; Add the previous string, followed by the first byte of this one
    mov cx, lzwNextSlot
    mov bx, offset picDictionary
    add bx, cx
    add bx, cx
    add bx, cx
    mov [bx+2], al
    mov ax, lzwPrevCode
    mov [bx], ax
    inc lzwNextSlot
    mov ax, lzwNextSlot
    cmp ax, lzwMaxCode
    jle decodeWidthOk
    inc lzwBitCount
    stc
    rcl lzwMaxCode, 1h

decodeWidthOk:
    mov al, lzwBitCount
    cmp al, lzwMaxBitCount
    jle decodeDone
    call lzwInitDictionary

decodeDone:
    mov ax, lzwCurCode
    mov lzwPrevCode, ax
    pop cx
    ret
lzwDecodeNext endp

; Read a code, which starts with the lowest bit that is left
; In:   ES:DI   the packed data
; Out:  CX      the code
;       DI      behind what was read
; Uses: AX BX DX
;
; DX collects the bits, and BL counts them.
lzwReadCode proc near
    xor dh, dh
    mov dl, lzwReadByte
    mov bl, lzwBitPos
    mov cl, 8h
    sub cl, bl
    shr dx, cl

readCodeMore:
    cmp bl, lzwBitCount
    jge readCodeDone
    mov al, es:[di]
    inc di
    mov lzwReadByte, al
    mov cl, bl
    xor ah, ah
    shl ax, cl
    or dx, ax
    add bl, 8h
    jmp readCodeMore

readCodeDone:
    sub bl, lzwBitCount
    mov lzwBitPos, bl
    mov cx, dx
    and cx, lzwMaxCode
    ret
lzwReadCode endp

END
