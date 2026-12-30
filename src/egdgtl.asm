; egdgtl.asm - load the digitised speech
.8086
.MODEL SMALL

EXTRN _gfx_getFreeMem:FAR

PUBLIC _loadF15DgtlBin
PUBLIC aF15dgtl_bin
PUBLIC f15dgtlAddr
PUBLIC _allocSize

MAX_PARAGRAPHS equ 0FFFh ; the size in bytes has to fit in a word
SPEECH_SEGMENT equ 4FEh ; OFF_IACA_SPEECH

.DATA

aF15dgtl_bin db 'F15DGTL.BIN', 0
f15dgtlAddr dw 0 ; segment of the samples
_allocSize dw 0 ; paragraphs

.CODE

; int loadF15DgtlBin(void)
; Load F15DGTL.BIN into a new block of memory, and leave its segment at 0:4FEh for
; the sound overlay. Returns the number of bytes that were read.
; BUGFIX: doesn't check if there was memory, or if the file could be opened
_loadF15DgtlBin proc near
    call far ptr _gfx_getFreeMem
    mov bx, ax
    sub bx, 2
    cmp bx, MAX_PARAGRAPHS
    jbe short allocate
    mov bx, MAX_PARAGRAPHS

allocate:
    mov _allocSize, bx
    mov ah, 48h
    int 21h ;DOS - 2+ - ALLOCATE MEMORY
    mov f15dgtlAddr, ax
    sub cx, cx
    mov es, cx
    mov es:SPEECH_SEGMENT, ax

    mov ah, 3Dh
    mov al, 0
    mov dx, offset DGROUP:aF15dgtl_bin ;"F15DGTL.BIN"
    int 21h ;DOS - 2+ - OPEN DISK FILE WITH HANDLE
    mov bx, ax
    mov cx, _allocSize
    shl cx, 1
    shl cx, 1
    shl cx, 1
    shl cx, 1
    push ds
    mov ax, f15dgtlAddr
    mov ds, ax
    mov dx, 0
    mov ah, 3Fh
    int 21h ;DOS - 2+ - READ FROM FILE WITH HANDLE

    pop ds
    push ax
    mov ah, 3Eh
    int 21h ;DOS - 2+ - CLOSE A FILE WITH HANDLE
    pop ax
    retn
_loadF15DgtlBin endp

END
