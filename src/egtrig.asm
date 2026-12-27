; egtrig.asm - palette, and fixed-point trigonometry
.8086
; without .MODEL, because that aligns the code to a word
_DATA segment word public 'DATA'
_DATA ends
DGROUP group _DATA

EXTRN _horizonGroundColor:BYTE
EXTRN _nightMode:WORD

PUBLIC _setupDac
PUBLIC _fixedMulQ15Round
PUBLIC _fixedMulQ15
PUBLIC _divideQ8
PUBLIC _cosine
PUBLIC _sine
PUBLIC sineLookup
PUBLIC lookupSineFar
PUBLIC lookupCosineFar
PUBLIC lookupCosine
PUBLIC lookupSine
PUBLIC defaultDac
PUBLIC dacValues1
PUBLIC dacValues
PUBLIC dacGroundPalette
PUBLIC otherDacValues
PUBLIC dacGroundPaletteSrc
PUBLIC sineTableBase
PUBLIC sineTableDelta
PUBLIC _sineTable

_DATA segment

; first 16 colors, not used
defaultDac db 0, 0, 0, 0, 0, 2Ah, 0, 2Ah, 0, 0, 2Ah, 2Ah
    db 2Ah, 0, 0, 2Ah, 0, 2Ah, 2Ah, 15h, 0, 2Ah, 2Ah, 2Ah
    db 15h, 15h, 15h, 15h, 15h, 3Fh, 15h, 3Fh, 15h, 15h, 3Fh, 3Fh
    db 3Fh, 15h, 15h, 3Fh, 15h, 3Fh, 3Fh, 3Fh, 15h, 3Fh, 3Fh, 3Fh
dacValues1 db 0, 0, 0, 4, 4, 4, 8, 8, 8, 0Ch, 0Ch, 0Ch ; colors 10h to 5Fh
    db 10h, 10h, 10h, 14h, 14h, 14h, 18h, 18h, 18h, 1Ch, 1Ch, 1Ch
    db 20h, 20h, 20h, 24h, 24h, 24h, 28h, 28h, 28h, 2Ch, 2Ch, 2Ch
    db 30h, 30h, 30h, 34h, 34h, 34h, 38h, 38h, 38h, 3Ch, 3Ch, 3Ch
    db 0, 3Fh, 0, 0, 38h, 0, 0, 31h, 0, 0, 2Ah, 0
    db 0, 23h, 0, 0, 1Ch, 0, 0, 15h, 0, 0, 0Eh, 0
    db 3Fh, 31h, 0, 39h, 2Ah, 0, 33h, 26h, 0, 2Dh, 20h, 0
    db 26h, 1Ch, 0, 20h, 17h, 0, 1Ah, 12h, 0, 14h, 0Eh, 0
    db 37h, 3Ah, 3Fh, 35h, 38h, 3Eh, 34h, 37h, 3Ch, 33h, 35h, 3Bh
    db 31h, 33h, 3Ah, 30h, 32h, 38h, 2Fh, 30h, 37h, 2Eh, 2Fh, 36h
    db 39h, 1Bh, 0, 32h, 17h, 0, 2Ch, 14h, 0, 25h, 11h, 0
    db 1Fh, 0Fh, 0, 19h, 0Ch, 0, 12h, 9, 0, 0Ch, 6, 0
    db 3Fh, 0, 0, 38h, 0, 0, 31h, 0, 0, 2Bh, 0, 0
    db 24h, 0, 0, 1Dh, 0, 0, 17h, 0, 0, 10h, 0, 0
    db 0, 0, 3Fh, 0, 1, 38h, 0, 1, 31h, 0, 0, 2Ah
    db 0, 0, 23h, 0, 0, 1Ch, 0, 0, 15h, 0, 0, 0Eh
    db 18h, 1Fh, 26h, 16h, 1Dh, 24h, 15h, 1Ch, 22h, 14h, 1Ah, 20h
    db 13h, 19h, 1Eh, 12h, 17h, 1Ch, 10h, 15h, 1Ah, 0Fh, 14h, 18h
    db 3Fh, 2Ch, 24h, 3Ah, 28h, 21h, 35h, 25h, 1Eh, 31h, 21h, 1Ch
    db 2Ch, 1Fh, 19h, 28h, 1Bh, 16h, 23h, 18h, 14h, 1Eh, 15h, 11h
dacValues db 34h, 34h, 34h, 31h, 33h, 34h, 2Eh, 32h, 35h, 2Bh, 32h, 36h ; colors 60h to FFh, by day
    db 28h, 31h, 37h, 25h, 30h, 37h, 22h, 30h, 38h, 1Eh, 2Fh, 39h
    db 1Bh, 2Eh, 3Ah, 17h, 2Dh, 3Ah, 14h, 2Ch, 3Bh, 10h, 2Bh, 3Ch
    db 0Ch, 2Ah, 3Dh, 8, 2Ah, 3Dh, 4, 28h, 3Eh, 0, 27h, 3Fh
dacGroundPalette db 34h, 34h, 34h, 2Fh, 33h, 2Fh, 2Ch, 32h, 2Bh, 27h, 31h, 27h
    db 24h, 30h, 23h, 20h, 2Fh, 20h, 1Dh, 2Fh, 1Ch, 19h, 2Eh, 18h
    db 16h, 2Dh, 15h, 12h, 2Ch, 11h, 0Fh, 2Bh, 0Eh, 0Ch, 2Ah, 0Bh
    db 9, 29h, 8, 6, 28h, 5, 4, 28h, 3, 1, 27h, 0
    db 0, 0, 0, 0, 0, 2Ah, 0, 2Ah, 0, 0, 2Ah, 2Ah
    db 2Ah, 0, 0, 2Ah, 0, 2Ah, 2Ah, 15h, 0, 2Ah, 2Ah, 2Ah
    db 15h, 15h, 15h, 15h, 15h, 3Fh, 15h, 3Fh, 15h, 15h, 3Fh, 3Fh
    db 3Fh, 15h, 15h, 3Fh, 15h, 3Fh, 3Fh, 3Fh, 15h, 3Fh, 3Fh, 3Fh
    db 3, 3, 3, 5, 5, 2Ah, 5, 2Ah, 4, 5, 2Ah, 29h
    db 2Ah, 5, 5, 29h, 5, 2Ah, 2Ah, 17h, 5, 29h, 29h, 29h
    db 17h, 17h, 17h, 19h, 19h, 3Dh, 19h, 3Dh, 19h, 19h, 3Dh, 3Ch
    db 3Dh, 18h, 18h, 3Dh, 19h, 3Dh, 3Dh, 3Ch, 18h, 3Bh, 3Bh, 3Bh
    db 6, 6, 6, 9, 0Ah, 2Ah, 9, 2Ah, 9, 9, 2Ah, 29h
    db 2Ah, 9, 9, 29h, 0Ah, 2Ah, 2Ah, 1Ah, 0Ah, 27h, 27h, 27h
    db 19h, 19h, 19h, 1Ch, 1Dh, 3Bh, 1Dh, 3Bh, 1Ch, 1Ch, 3Bh, 3Ah
    db 3Bh, 1Ch, 1Ch, 3Bh, 1Dh, 3Bh, 3Bh, 3Ah, 1Ch, 37h, 37h, 37h
    db 9, 9, 9, 0Eh, 0Eh, 2Ah, 0Eh, 2Ah, 0Dh, 0Eh, 2Ah, 29h
    db 2Ah, 0Eh, 0Eh, 29h, 0Fh, 2Ah, 2Ah, 1Dh, 10h, 26h, 26h, 26h
    db 1Ah, 1Ah, 1Ah, 1Fh, 1Fh, 39h, 20h, 3Ah, 20h, 1Fh, 39h, 38h
    db 3Ah, 1Fh, 1Fh, 3Ah, 20h, 3Ah, 39h, 38h, 1Eh, 32h, 32h, 32h
    db 0Ch, 0Ch, 0Ch, 12h, 13h, 2Ah, 12h, 2Ah, 11h, 12h, 2Ah, 29h
    db 2Ah, 12h, 12h, 29h, 14h, 2Ah, 2Ah, 1Fh, 15h, 25h, 25h, 25h
    db 1Ch, 1Ch, 1Ch, 22h, 22h, 37h, 23h, 38h, 23h, 22h, 37h, 36h
    db 38h, 21h, 21h, 38h, 24h, 38h, 37h, 36h, 21h, 2Fh, 2Fh, 2Fh
    db 0Fh, 0Fh, 0Fh, 17h, 17h, 2Ah, 16h, 2Ah, 16h, 17h, 2Ah, 29h
    db 2Ah, 17h, 17h, 2Ah, 19h, 2Ah, 2Ah, 22h, 1Ah, 24h, 24h, 24h
    db 1Eh, 1Eh, 1Eh, 24h, 25h, 35h, 26h, 36h, 25h, 24h, 35h, 34h
    db 36h, 24h, 24h, 36h, 27h, 36h, 35h, 34h, 23h, 2Ah, 2Ah, 2Ah
    db 11h, 11h, 11h, 1Ch, 1Ch, 2Ah, 1Ah, 2Ah, 1Ah, 1Ch, 2Ah, 29h
    db 2Ah, 1Ch, 1Ch, 2Ah, 1Eh, 2Ah, 2Ah, 24h, 1Fh, 23h, 23h, 23h
    db 20h, 20h, 20h, 27h, 27h, 34h, 28h, 34h, 28h, 27h, 32h, 32h
    db 34h, 27h, 27h, 34h, 29h, 34h, 32h, 32h, 25h, 26h, 26h, 26h
    db 14h, 14h, 14h, 20h, 20h, 2Ah, 1Fh, 2Ah, 1Fh, 20h, 2Ah, 29h
    db 2Ah, 20h, 20h, 2Ah, 23h, 2Ah, 2Ah, 27h, 24h, 22h, 22h, 22h
    db 22h, 22h, 22h, 29h, 29h, 32h, 2Ah, 32h, 2Ah, 29h, 30h, 30h
    db 32h, 29h, 29h, 32h, 2Ch, 32h, 30h, 30h, 27h, 22h, 22h, 22h
otherDacValues db 1Fh, 10h, 1Eh, 1Dh, 0Fh, 1Eh, 1Bh, 0Fh, 1Dh, 19h, 0Eh, 1Ch ; the same by night
    db 17h, 0Dh, 1Bh, 15h, 0Dh, 1Ah, 13h, 0Ch, 19h, 11h, 0Ch, 18h
    db 0Fh, 0Bh, 17h, 0Dh, 0Bh, 16h, 0Ch, 0Ah, 15h, 0Ah, 0Ah, 14h
    db 9, 0Ah, 13h, 9, 0Ah, 12h, 8, 0Ah, 12h, 8, 0Bh, 11h
    db 6, 4, 1, 6, 4, 1, 7, 5, 2, 8, 6, 2
    db 9, 7, 3, 0Ah, 7, 3, 0Bh, 8, 4, 0Ch, 9, 5
    db 0Dh, 0Ah, 6, 0Dh, 0Bh, 7, 0Eh, 0Ch, 8, 0Fh, 0Dh, 8
    db 10h, 0Eh, 9, 11h, 0Fh, 0Ah, 12h, 10h, 0Ch, 13h, 11h, 0Dh
    db 0, 0, 0, 0, 0, 1Eh, 0, 20h, 0, 0, 20h, 1Fh
    db 1Eh, 0, 0, 20h, 0, 20h, 1Eh, 0Fh, 0, 1Eh, 1Eh, 1Eh
    db 13h, 19h, 1Eh, 10h, 11h, 30h, 0Eh, 28h, 0Eh, 10h, 30h, 30h
    db 30h, 10h, 10h, 2Ah, 0, 0, 30h, 30h, 10h, 39h, 39h, 39h
    db 3, 3, 3, 4, 4, 1Eh, 4, 20h, 3, 4, 20h, 1Fh
    db 20h, 4, 4, 1Dh, 3, 1Eh, 1Eh, 10h, 3, 1Ch, 1Ch, 1Ch
    db 11h, 18h, 1Ch, 11h, 12h, 2Ah, 11h, 28h, 10h, 13h, 2Fh, 2Dh
    db 2Fh, 12h, 12h, 2Ah, 0, 0, 2Fh, 2Dh, 12h, 34h, 34h, 34h
    db 6, 6, 6, 6, 8, 1Ch, 7, 1Eh, 6, 6, 1Eh, 1Dh
    db 1Eh, 6, 6, 1Ah, 6, 1Ah, 1Eh, 12h, 7, 1Ah, 1Ah, 1Ah
    db 10h, 16h, 1Ah, 14h, 15h, 2Ah, 13h, 26h, 12h, 15h, 2Ch, 2Bh
    db 2Ch, 15h, 15h, 2Ah, 0, 0, 2Ch, 2Bh, 15h, 32h, 32h, 32h
    db 9, 9, 9, 9, 0Ah, 1Ch, 9, 1Ch, 9, 0Ah, 1Eh, 1Dh
    db 1Eh, 0Ah, 0Ah, 19h, 9, 1Ah, 1Ch, 13h, 0Bh, 1Ch, 1Ch, 1Ch
    db 0Fh, 14h, 18h, 17h, 17h, 2Ah, 15h, 26h, 15h, 18h, 2Ch, 2Bh
    db 2Ch, 17h, 17h, 2Ah, 0, 0, 2Ah, 2Ah, 16h, 2Ch, 2Ch, 2Ch
    db 0Ch, 0Ch, 0Ch, 0Ch, 0Dh, 1Ch, 0Dh, 1Ch, 0Ch, 0Ch, 1Ch, 1Ch
    db 1Ch, 0Ch, 0Ch, 19h, 0Ch, 1Ah, 1Ch, 15h, 0Eh, 1Ah, 1Ah, 1Ah
    db 0Eh, 12h, 16h, 19h, 19h, 28h, 17h, 24h, 17h, 1Ah, 2Ah, 29h
    db 2Ah, 19h, 19h, 2Ah, 0, 0, 2Ah, 29h, 19h, 26h, 26h, 26h
    db 0Fh, 0Fh, 0Fh, 0Eh, 0Eh, 1Ah, 0Eh, 1Ah, 0Eh, 0Eh, 1Ah, 19h
    db 1Ah, 0Fh, 0Fh, 1Ah, 0Fh, 1Ah, 1Ah, 15h, 10h, 1Ah, 1Ah, 1Ah
    db 0Ch, 11h, 14h, 19h, 1Ah, 24h, 1Ah, 24h, 19h, 1Dh, 2Ah, 29h
    db 28h, 1Bh, 1Bh, 2Ah, 0, 0, 2Ah, 29h, 1Ch, 26h, 26h, 26h
    db 11h, 11h, 11h, 0Fh, 0Fh, 16h, 0Eh, 16h, 0Eh, 0Fh, 16h, 16h
    db 1Ah, 11h, 11h, 18h, 11h, 18h, 18h, 14h, 11h, 18h, 18h, 18h
    db 0Ch, 11h, 14h, 1Eh, 1Eh, 28h, 19h, 20h, 18h, 20h, 28h, 28h
    db 28h, 1Eh, 1Eh, 2Ah, 0, 0, 28h, 28h, 1Eh, 22h, 22h, 22h
    db 14h, 14h, 14h, 12h, 12h, 18h, 12h, 18h, 12h, 11h, 16h, 15h
    db 16h, 11h, 11h, 16h, 12h, 16h, 16h, 14h, 13h, 16h, 16h, 16h
    db 0Bh, 0Fh, 12h, 1Fh, 20h, 26h, 19h, 1Eh, 19h, 20h, 26h, 26h
    db 20h, 1Ah, 1Ah, 2Ah, 0, 0, 26h, 26h, 1Fh, 1Eh, 1Eh, 1Eh
dacGroundPaletteSrc db 34h, 34h, 34h, 33h, 31h, 2Fh, 32h, 2Fh, 2Ch, 32h, 2Dh, 28h ; replaces dacGroundPalette, except over water
    db 31h, 2Ah, 24h, 30h, 28h, 20h, 30h, 26h, 1Dh, 2Fh, 24h, 19h
    db 2Eh, 22h, 16h, 2Eh, 20h, 12h, 2Dh, 1Eh, 0Fh, 2Ch, 1Ch, 0Ch
    db 2Ch, 1Ah, 9, 2Bh, 18h, 6, 2Ah, 16h, 3, 2Ah, 15h, 0
; sin(i * 2*pi / 256) * 7FFFh, and once more the first. sineTable is the same table.
; The entry after each is used for interpolation.
sineTableBase dw 0
sineTableDelta dw 324h, 648h, 96Bh, 0C8Ch, 0FABh, 12C8h, 15E2h, 18F9h
    dw 1C0Ch, 1F1Ah, 2224h, 2528h, 2827h, 2B1Fh, 2E11h, 30FCh
    dw 33DFh, 36BAh, 398Dh, 3C57h, 3F17h, 41CEh, 447Bh, 471Dh
    dw 49B4h, 4C40h, 4EC0h, 5134h, 539Bh, 55F6h, 5843h, 5A82h
    dw 5CB4h, 5ED7h, 60ECh, 62F2h, 64E9h, 66D0h, 68A7h, 6A6Eh
    dw 6C24h, 6DCAh, 6F5Fh, 70E3h, 7255h, 73B6h, 7505h, 7642h
    dw 776Ch, 7885h, 798Ah, 7A7Dh, 7B5Dh, 7C2Ah, 7CE4h, 7D8Ah
    dw 7E1Eh, 7E9Dh, 7F0Ah, 7F62h, 7FA7h, 7FD9h, 7FF6h, 7FFFh
    dw 7FF6h, 7FD9h, 7FA7h, 7F62h, 7F0Ah, 7E9Dh, 7E1Eh, 7D8Ah
    dw 7CE4h, 7C2Ah, 7B5Dh, 7A7Dh, 798Ah, 7885h, 776Ch, 7642h
    dw 7505h, 73B6h, 7255h, 70E3h, 6F5Fh, 6DCAh, 6C24h, 6A6Eh
    dw 68A7h, 66D0h, 64E9h, 62F2h, 60ECh, 5ED7h, 5CB4h, 5A82h
    dw 5843h, 55F6h, 539Bh, 5134h, 4EC0h, 4C40h, 49B4h, 471Dh
    dw 447Bh, 41CEh, 3F17h, 3C57h, 398Dh, 36BAh, 33DFh, 30FCh
    dw 2E11h, 2B1Fh, 2827h, 2528h, 2224h, 1F1Ah, 1C0Ch, 18F9h
    dw 15E2h, 12C8h, 0FABh, 0C8Ch, 96Bh, 648h, 324h, 0
    dw 0FCDCh, 0F9B8h, 0F695h, 0F374h, 0F055h, 0ED38h, 0EA1Eh, 0E707h
    dw 0E3F4h, 0E0E6h, 0DDDCh, 0DAD8h, 0D7D9h, 0D4E1h, 0D1EFh, 0CF04h
    dw 0CC21h, 0C946h, 0C673h, 0C3A9h, 0C0E9h, 0BE32h, 0BB85h, 0B8E3h
    dw 0B64Ch, 0B3C0h, 0B140h, 0AECCh, 0AC65h, 0AA0Ah, 0A7BDh, 0A57Eh
    dw 0A34Ch, 0A129h, 9F14h, 9D0Eh, 9B17h, 9930h, 9759h, 9592h
    dw 93DCh, 9236h, 90A1h, 8F1Dh, 8DABh, 8C4Ah, 8AFBh, 89BEh
    dw 8894h, 877Bh, 8676h, 8583h, 84A3h, 83D6h, 831Ch, 8276h
    dw 81E2h, 8163h, 80F6h, 809Eh, 8059h, 8027h, 800Ah, 8001h
    dw 800Ah, 8027h, 8059h, 809Eh, 80F6h, 8163h, 81E2h, 8276h
    dw 831Ch, 83D6h, 84A3h, 8583h, 8676h, 877Bh, 8894h, 89BEh
    dw 8AFBh, 8C4Ah, 8DABh, 8F1Dh, 90A1h, 9236h, 93DCh, 9592h
    dw 9759h, 9930h, 9B17h, 9D0Eh, 9F14h, 0A129h, 0A34Ch, 0A57Eh
    dw 0A7BDh, 0AA0Ah, 0AC65h, 0AECCh, 0B140h, 0B3C0h, 0B64Ch, 0B8E3h
    dw 0BB85h, 0BE32h, 0C0E9h, 0C3A9h, 0C673h, 0C946h, 0CC21h, 0CF04h
    dw 0D1EFh, 0D4E1h, 0D7D9h, 0DAD8h, 0DDDCh, 0E0E6h, 0E3F4h, 0E707h
    dw 0EA1Eh, 0ED38h, 0F055h, 0F374h, 0F695h, 0F9B8h, 0FCDCh, 0
_sineTable dw 0, 324h, 648h, 96Bh, 0C8Ch, 0FABh, 12C8h, 15E2h
    dw 18F9h, 1C0Ch, 1F1Ah, 2224h, 2528h, 2827h, 2B1Fh, 2E11h
    dw 30FCh, 33DFh, 36BAh, 398Dh, 3C57h, 3F17h, 41CEh, 447Bh
    dw 471Dh, 49B4h, 4C40h, 4EC0h, 5134h, 539Bh, 55F6h, 5843h
    dw 5A82h, 5CB4h, 5ED7h, 60ECh, 62F2h, 64E9h, 66D0h, 68A7h
    dw 6A6Eh, 6C24h, 6DCAh, 6F5Fh, 70E3h, 7255h, 73B6h, 7505h
    dw 7642h, 776Ch, 7885h, 798Ah, 7A7Dh, 7B5Dh, 7C2Ah, 7CE4h
    dw 7D8Ah, 7E1Eh, 7E9Dh, 7F0Ah, 7F62h, 7FA7h, 7FD9h, 7FF6h
    dw 7FFFh, 7FF6h, 7FD9h, 7FA7h, 7F62h, 7F0Ah, 7E9Dh, 7E1Eh
    dw 7D8Ah, 7CE4h, 7C2Ah, 7B5Dh, 7A7Dh, 798Ah, 7885h, 776Ch
    dw 7642h, 7505h, 73B6h, 7255h, 70E3h, 6F5Fh, 6DCAh, 6C24h
    dw 6A6Eh, 68A7h, 66D0h, 64E9h, 62F2h, 60ECh, 5ED7h, 5CB4h
    dw 5A82h, 5843h, 55F6h, 539Bh, 5134h, 4EC0h, 4C40h, 49B4h
    dw 471Dh, 447Bh, 41CEh, 3F17h, 3C57h, 398Dh, 36BAh, 33DFh
    dw 30FCh, 2E11h, 2B1Fh, 2827h, 2528h, 2224h, 1F1Ah, 1C0Ch
    dw 18F9h, 15E2h, 12C8h, 0FABh, 0C8Ch, 96Bh, 648h, 324h
    dw 0, 0FCDCh, 0F9B8h, 0F695h, 0F374h, 0F055h, 0ED38h, 0EA1Eh
    dw 0E707h, 0E3F4h, 0E0E6h, 0DDDCh, 0DAD8h, 0D7D9h, 0D4E1h, 0D1EFh
    dw 0CF04h, 0CC21h, 0C946h, 0C673h, 0C3A9h, 0C0E9h, 0BE32h, 0BB85h
    dw 0B8E3h, 0B64Ch, 0B3C0h, 0B140h, 0AECCh, 0AC65h, 0AA0Ah, 0A7BDh
    dw 0A57Eh, 0A34Ch, 0A129h, 9F14h, 9D0Eh, 9B17h, 9930h, 9759h
    dw 9592h, 93DCh, 9236h, 90A1h, 8F1Dh, 8DABh, 8C4Ah, 8AFBh
    dw 89BEh, 8894h, 877Bh, 8676h, 8583h, 84A3h, 83D6h, 831Ch
    dw 8276h, 81E2h, 8163h, 80F6h, 809Eh, 8059h, 8027h, 800Ah
    dw 8001h, 800Ah, 8027h, 8059h, 809Eh, 80F6h, 8163h, 81E2h
    dw 8276h, 831Ch, 83D6h, 84A3h, 8583h, 8676h, 877Bh, 8894h
    dw 89BEh, 8AFBh, 8C4Ah, 8DABh, 8F1Dh, 90A1h, 9236h, 93DCh
    dw 9592h, 9759h, 9930h, 9B17h, 9D0Eh, 9F14h, 0A129h, 0A34Ch
    dw 0A57Eh, 0A7BDh, 0AA0Ah, 0AC65h, 0AECCh, 0B140h, 0B3C0h, 0B64Ch
    dw 0B8E3h, 0BB85h, 0BE32h, 0C0E9h, 0C3A9h, 0C673h, 0C946h, 0CC21h
    dw 0CF04h, 0D1EFh, 0D4E1h, 0D7D9h, 0DAD8h, 0DDDCh, 0E0E6h, 0E3F4h
    dw 0E707h, 0EA1Eh, 0ED38h, 0F055h, 0F374h, 0F695h, 0F9B8h, 0FCDCh
    dw 0

_DATA ends

_TEXT segment byte public 'CODE'
    assume cs:_TEXT, ds:DGROUP

_setupDac proc near
    mov ax, ds
    mov es, ax
    mov bx, 10h
    mov cx, 50h
    mov dx, offset DGROUP:dacValues1
    mov ax, 1012h
    int 10h ;- VIDEO - SET BLOCK OF DAC REGISTERS (EGA, VGA/MCGA)
    cmp _horizonGroundColor, 2
    jz short loc_13B16
    mov cx, 30h
    push si
    push di
    mov si, offset DGROUP:dacGroundPaletteSrc
    mov di, offset DGROUP:dacGroundPalette
    rep movsb
    pop di
    pop si
loc_13B16:
    mov dx, offset DGROUP:dacValues
    cmp _nightMode, 0
    jz short loc_13B23
    mov dx, offset DGROUP:otherDacValues
loc_13B23:
    mov bx, 60h
    mov cx, 0A0h
    mov ax, 1012h
    int 10h ;- VIDEO - SET BLOCK OF DAC REGISTERS (EGA, VGA/MCGA)
    retn
_setupDac endp
; ==== seg000:0x3b2f ====
fixedMulQ15Round proc near
_fixedMulQ15Round:
    mov BX,SP
    mov AX,word ptr SS:[BX + 2h]
    imul word ptr SS:[BX + 4h]
    shl AX,1h
    rcl DX,1h
    shl AX,1h
    adc DX,0h
    mov AX,DX
    ret
fixedMulQ15Round endp
; ==== seg000:0x3b45 ====
; int fixedMulQ15(int a, int b), not used
_fixedMulQ15 proc near
    mov BX,SP
    mov AX,word ptr SS:[BX + 2h]
    imul word ptr SS:[BX + 4h]
    shl AX,1h
    rcl DX,1h
    ret
_fixedMulQ15 endp
; ==== seg000:0x3b54 ====
; int divideQ8(int a, int b), not used. 7FFFh or -7FFFh if the result doesn't fit.
_divideQ8 proc near
    mov BX,SP
    mov AX,word ptr SS:[BX + 2h]
    cwd
    mov DL,AH
    mov AH,AL
    sub AL,AL
    mov BX,word ptr SS:[BX + 4h]
    or BX,BX
    jle short divideOverflow
    mov CX,DX
    or CX,CX
    jns short dividePositive
    neg CX
dividePositive:
    shr BX,1h
    cmp CX,BX
    jae short divideOverflow
    rcl BX,1h
    idiv BX
    ret
divideOverflow:
    mov AX,7FFFh
    or DX,DX
    jns short divideDone
    neg AX
divideDone:
    ret
_divideQ8 endp
; ==== seg000:0x3b86 ====
cosine proc near
    mov BX,SP
    mov BX,word ptr SS:[BX + 2h]
    add BX,4000h
    call sineLookup
    mov AX,BX
    ret
cosine endp
_cosine equ cosine
; ==== seg000:0x3b96 ====
sine proc near
_sine:
    mov BX,SP
    mov BX,word ptr SS:[BX + 2h]
    call sineLookup
    mov AX,BX
    ret
sine endp
; ==== seg000:0x3ba2 ====
sineLookup proc near
    mov DL,BL
    sub DH,DH
    mov BL,BH
    mov BH,DH
    shl BX,1h
    mov AX,word ptr [BX + offset DGROUP:sineTableDelta]
    mov BX,word ptr [BX + offset DGROUP:sineTableBase]
    sub AX,BX
    imul DX
    mov DH,DL
    mov DL,AH
    shl AL,1h
    adc BX,DX
    ret
sineLookup endp
; ==== seg000:0x3bc1 ====
lookupSineFar proc far
    call lookupSine
    retf
lookupSineFar endp
; ==== seg000:0x3bc5 ====
lookupCosineFar proc far
    call lookupCosine
    retf
lookupCosineFar endp
; ==== seg000:0x3bc9 ====
lookupCosine proc near
    add BX,4000h
lookupCosine endp
; ==== seg000:0x3bcd ====
lookupSine proc near
    mov DL,BL
    sub DH,DH
    mov BL,BH
    mov BH,DH
    shl BX,1h
    mov AX,word ptr [BX + offset DGROUP:_sineTable + 2]
    mov BX,word ptr [BX + offset DGROUP:_sineTable]
    sub AX,BX
    imul DX
    mov DH,DL
    mov DL,AH
    shl AL,1h
    adc BX,DX
    ret
lookupSine endp

_TEXT ends

END
