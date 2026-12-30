; picdec.asm - picture decoder: LZW with a run length code
;
; A row can be 320 bytes, or 160 with two pixels in each (picIsPacked).
.8086
.MODEL SMALL

EXTRN fileReadBuf:BYTE
EXTRN fileReadPos:WORD
EXTRN picDecodedRowBuf:BYTE
EXTRN picReadFromFilePtr:WORD

PUBLIC decodePicRow
PUBLIC picReadDataAndMakeDict
PUBLIC picMakeDict
PUBLIC doPicDecode
PUBLIC dictionaryLookup

ROW_LENGTH equ 320
READ_BUF_SIZE equ 512
DICTIONARY_SIZE equ 2048
NO_CODE equ 0FFFFh ; previous code of the first byte of a string
RUN_CODE equ 90h ; followed by the length of the run, or by 0 for a normal 90h

IFDEF EGAME
EXTRN _vtxScratch:BYTE ; also holds the vertices of the 3D view
picDictionary equ _vtxScratch
ELSE
EXTRN picDictionary:BYTE ; previous code (word) and byte of each code, in unpack.asm
ENDIF

; Not .DATA?, because these are stored in the file, as zeros
DGROUP group _BSS
_BSS segment word public 'BSS'
picReadBufEndPtr dw 0
picStackPtr dw 0 ; sp of the stack that isn't in use, see doPicDecode
picRowLength dw 0 ; how much of the row is left, in bytes, or in words with picIsPacked
picProcessFlag db 0 ; how often to repeat picLookupResult
picLookupResult db 0
picBitCount db 0 ; bits per code
picMaxBitCount db 0
picMaxCode dw 0 ; with picBitCount bits
picNumberDictSlots dw 0 ; the code that is added next
picFileWord dw 0 ; the last word that was read
picRemainingBitCount db 0 ; how many of its bits are left
picIsPacked db 0 ; 1 if there are two pixels in a byte
picPrevCode dw 0
picLastByte db 0 ; the first byte of the last string, which was decoded last
    db 512 dup(0) ; the stack while decoding, it grows down from picStack
picStack db 0
_BSS ends

.CODE

; Decode a row of a picture. The first one also reads the header.
; In:   DI      twice the number of the row
;       fileReadPos, picReadFromFilePtr
;               where to go on in fileReadBuf, and the routine that fills it
; Out:  picDecodedRowBuf, with one pixel in each byte
; Uses: AX BX CX DX BP SI DI
decodePicRow proc near
    push es
    push ds
    pop es
    cld
    mov si, fileReadPos
    add si, offset fileReadBuf
    shr di, 1
    jnz short picRowNonZero
    call picReadDataAndMakeDict

picRowNonZero:
    mov cx, ROW_LENGTH
    mov picRowLength, cx
    mov di, offset picDecodedRowBuf
    call doPicDecode

    sub si, offset fileReadBuf
    mov fileReadPos, si
    pop es
    ret
decodePicRow endp

; Read the header and get ready to decode. Goes on into picMakeDict.
; In:   SI      where to read in fileReadBuf
; Out:  SI      behind the header
; Uses: AX BX CX DX
;
; The first byte has the largest number of bits per code. If it is negative, each
; byte is one pixel instead of two. The codes start in the byte after it, so a
; word is read and half of it is left.
picReadDataAndMakeDict proc near
    mov ax, offset fileReadBuf
    add ax, READ_BUF_SIZE
    mov picReadBufEndPtr, ax
    mov ax, offset picStack
    mov picStackPtr, ax
    mov picProcessFlag, 0
    mov picLookupResult, 0

    cmp si, picReadBufEndPtr
    jb short picSiBelowBufEnd
    push bx
    push cx
    push dx
    call picReadFromFilePtr
    pop dx
    pop cx
    pop bx
    mov si, offset fileReadBuf

picSiBelowBufEnd:
    lodsw
    mov picFileWord, ax
    mov picRemainingBitCount, 8
    mov picIsPacked, 1
    or al, al
    jns short picByteUnsigned
    dec picIsPacked
    neg al
picByteUnsigned:
    mov picMaxBitCount, al
picReadDataAndMakeDict endp

; Empty the dictionary, so that only the 256 codes of single bytes are left
; Out:  DX      the code that is added next
; Uses: AX BX CX
picMakeDict proc near
    mov picBitCount, 9
    mov picMaxCode, 1FFh
    mov dx, 256
    mov picNumberDictSlots, dx

    mov ax, NO_CODE
    xor bx, bx
    mov cx, DICTIONARY_SIZE
picFillFF:
    mov word ptr picDictionary[bx], ax
    add bx, 3
    loop picFillFF

    mov al, 0
    xor bx, bx
    mov cx, 256
picFillValues:
    mov picDictionary[bx+2], al
    inc al
    add bx, 3
    loop picFillValues
    ret
picMakeDict endp

; Decode picRowLength pixels
; In:   DI      where to put them
;       SI      where to read in fileReadBuf
; Out:  SI      behind what was read
; Uses: AX BX CX DX BP DI
;
; While this runs, sp is on a stack of its own, with the bytes of the last code that
; weren't used yet. They stay there until the next row. DX is picNumberDictSlots.
doPicDecode proc near
    cmp picIsPacked, 0
    jz short picUnsigned
    shr picRowLength, 1

picUnsigned:
    mov ax, picStackPtr
    mov picStackPtr, sp
    mov sp, ax
    mov dx, picNumberDictSlots

picLookupLoop:
    cmp picProcessFlag, 0
    jnz short picRepeat
    call dictionaryLookup
    cmp al, RUN_CODE
    jz short picLookupRes90
    mov picLookupResult, al
    jmp short picLookupFound
    nop

picLookupRes90:
    call dictionaryLookup
    or al, al
    jnz short picRleCount
    mov al, RUN_CODE
    mov picLookupResult, al
    jmp short picLookupFound
    nop

    ; The byte before was already written once, so repeat it one time less
picRleCount:
    dec al
    mov picProcessFlag, al
picRepeat:
    mov al, picLookupResult
    dec picProcessFlag

picLookupFound:
    cmp picIsPacked, 0
    jz short picByteWasSigned
    mov ah, al
    and al, 0Fh
    shr ah, 1
    shr ah, 1
    shr ah, 1
    shr ah, 1
    stosw
    dec picRowLength
    jnz short picLookupLoop
    jmp short picRowDone
    nop

picByteWasSigned:
    stosb
    dec picRowLength
    jnz short picLookupLoop

picRowDone:
    mov picNumberDictSlots, dx
    mov ax, picStackPtr
    mov picStackPtr, sp
    mov sp, ax
    ret
doPicDecode endp

; Get the next byte from the stack, after decoding another code if it is empty
; In:   DX      picNumberDictSlots
;       SI      where to read in fileReadBuf
; Out:  AL      the byte
;       DX, SI  after adding to the dictionary, and reading
; Uses: AH BX CX BP
;
; The bytes are on the stack, so BP keeps the return address.
dictionaryLookup proc near
    pop bp
    cmp sp, offset picStack
    jz short picWorkBufOk
picJumpOut:
    pop ax
    jmp bp

    ; Collect the bits of a code in BX, starting with the lowest that is left. CL
    ; counts them
picWorkBufOk:
    mov bx, picFileWord
    mov cl, 16
    mov ch, picRemainingBitCount
    sub cl, ch
    shr bx, cl
    mov cl, ch
picProcessLoop:
    cmp cl, picBitCount
    jge short picTooManyBits
    cmp si, picReadBufEndPtr
    jb short picSkipFileRead
    push bx
    push cx
    push dx
    call picReadFromFilePtr
    pop dx
    pop cx
    pop bx
    mov si, offset fileReadBuf
picSkipFileRead:
    lodsw
    mov picFileWord, ax
    shl ax, cl
    or bx, ax
    add cl, 16
    jmp short picProcessLoop

picTooManyBits:
    sub cl, picBitCount
    mov picRemainingBitCount, cl
    mov ax, bx
    and ax, picMaxCode
    mov cx, ax
    cmp ax, dx
    jl short picWithinDict

    ; The code isn't in the dictionary yet: it is the previous string, followed by
    ; the first byte of that string
    mov cx, dx
    mov ax, picPrevCode
    mov bl, picLastByte
    push bx

    ; From the last byte to the first. AX is the code
picWithinDict:
    mov bx, ax
    add bx, ax
    add bx, ax
    mov ax, word ptr picDictionary[bx]
    inc ax
    jz short picDictValNull
    dec ax
    mov bl, picDictionary[bx+2]
    push bx
    jmp short picWithinDict

picDictValNull:
    mov al, picDictionary[bx+2]
    mov picLastByte, al
    push ax

    ; Add the previous string, followed by the first byte of this one
    mov bx, dx
    add bx, dx
    add bx, dx
    mov picDictionary[bx+2], al
    mov ax, picPrevCode
    mov word ptr picDictionary[bx], ax
    inc dx
    cmp dx, picMaxCode
    jle short picSlotOk
    inc picBitCount
    stc
    rcl picMaxCode, 1

picSlotOk:
    mov al, picBitCount
    cmp al, picMaxBitCount
    jle short picDone
    call picMakeDict

picDone:
    mov picPrevCode, cx
    jmp picJumpOut
dictionaryLookup endp

END
