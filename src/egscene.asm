; egscene.asm - sorts and draws the objects of the 3D view
.MODEL large

EXTRN _camTransXHi:word
EXTRN _camTransXLo:word
EXTRN _camTransYHi:word
EXTRN _camTransYLo:word
EXTRN _mapDetailLevel:word
EXTRN _dacSupported:byte
EXTRN _graphicsDetails:word
EXTRN _extraScaleShift:byte
EXTRN _halfScaleRender:byte
EXTRN _cockpitVisible:word
EXTRN _modelPlaneCount:word
EXTRN _modelStreamPtr:word
EXTRN _modelWidePlaneMasks:word
EXTRN _objCamXHi:word
EXTRN _objCamXLo:word
EXTRN _objDirX:word
EXTRN _objDirY:word
EXTRN _objDirZ:word
EXTRN _objDistance:word
EXTRN _objHasRotation:word
EXTRN _objRelX:word
EXTRN _objRelY:word
EXTRN _objSizeClass:word
EXTRN _objTransform:word
EXTRN _curPaddingX:word
EXTRN _curPaddingY:word
EXTRN _insideObjectCount:word
EXTRN _rotInputX:word
EXTRN _sortedObjCount:word
EXTRN _spinAngle:word
EXTRN _viewPosX:word
EXTRN _viewPosY:word
EXTRN _viewPosZ:word
EXTRN _viewRotMatrix:word
EXTRN _visiblePlanesHi:word
EXTRN _visiblePlanesLo:word
EXTRN modelViewMatrix:word
EXTRN objRotMatrix:word
EXTRN sceneObjects:byte
EXTRN sortedObjList:word

PUBLIC advanceModelPointerLod
PUBLIC queueObject
PUBLIC drawSceneObject
PUBLIC drawOrQueueObject
PUBLIC renderSortedList
PUBLIC renderSortedListFar
PUBLIC findVisiblePlanes
PUBLIC findVisiblePlanesFar
PUBLIC selectLod
PUBLIC storeObjTransformByOpcode
PUBLIC transformAndCullObject
PUBLIC transformAndCullObjectFar
PUBLIC _advanceModelPointerLod
PUBLIC _queueObject
PUBLIC _drawSceneObject
PUBLIC _drawOrQueueObject
PUBLIC _renderSortedList
PUBLIC _renderSortedListFar
PUBLIC _findVisiblePlanes
PUBLIC _findVisiblePlanesFar
PUBLIC _selectLod
PUBLIC _storeObjTransformByOpcode
PUBLIC _transformAndCullObject
PUBLIC _transformAndCullObjectFar
PUBLIC _objShade
PUBLIC _colorLut
PUBLIC _lodDistances
PUBLIC _cullDistances
PUBLIC nearClipDistances

.DATA

_objShade db 0
    db 0 ; not used
_colorLut db 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15
; Distances by level of detail. setupLodDistances in egkeys.c sets most of them.
_lodDistances dw 80h, 100h, 200h, 400h, 800h, 1000h, 2000h, 4000h
_cullDistances dw 8 dup(10000)
nearClipDistances dw -1, -23, -91, -182, -363, -725, -1450, -2900

seg001 segment word public 'CODE'
    assume cs:seg001

EXTRN buildInverseRotationMatrix:near
EXTRN drawModelDot:near
EXTRN drawModelDots:near
EXTRN installDivZeroHandler:near
EXTRN restoreDivZeroVector:near
EXTRN multiplyMatrix3x3:near
EXTRN projectModelEdges:near
EXTRN drawDisplayList:near
EXTRN transformVertices:near
EXTRN transposeOrientationMatrix:near

drawOrQueueObject proc far
    PUSH BP
    MOV BP,SP
    PUSH SI
    PUSH DI
    MOV AX,[BP+0Ah]
    MOV [_objTransform+2],AX
    MOV AX,[BP+0Ch]
    MOV [_objTransform+4],AX
    MOV AX,[BP+0Eh]
    MOV [_objTransform+6],AX
    LES SI,DWORD PTR [BP+6h]
    MOV [_modelStreamPtr],SI
    MOV [_modelStreamPtr+2],ES
    db 026h
    LODSB
MOV byte ptr [_objSizeClass], AL
    MOV BX,[BP+12h]
    SUB BX,[_viewPosY]
    MOV [_objRelY],BX
    MOV CX,[BP+14h]
    SUB CX,[_viewPosZ]
    MOV [_objTransform],CX
    MOV BP,[BP+10h]
    SUB BP,[_viewPosX]
    MOV [_objRelX],BP
    CALL transformAndCullObject
        JNZ short loc_0904
        CALL selectLod
    CMP SI,BYTE PTR +0x1
    JNZ short loc_08E0
    CMP WORD PTR [_graphicsDetails],BYTE PTR +0x2
    JNZ short loc_0904
loc_08E0:
    MOV CL,AL
    AND AL,60h
    CMP AL,60h
    JNZ short loc_08EB
    CALL storeObjTransformByOpcode
loc_08EB:
    TEST CL,40h
    JNZ short loc_08FB
    MOV AX,[_viewPosZ]
    NEG AX
    CMP AX,[_objTransform]
    JZ short loc_0901
loc_08FB:
    CALL queueObject
    JMP short loc_0904
    NOP
loc_0901:
    CALL drawSceneObject
loc_0904:
    POP DI
    POP SI
    POP BP
    RETF
drawOrQueueObject endp

transformAndCullObject proc near
    PUSH SI
    MOV AX,[_viewRotMatrix+0Ch]
    IMUL BX
    MOV DI,DX
    MOV SI,AX
    MOV AX,[_viewRotMatrix+6]
    IMUL CX
    ADD SI,AX
    ADC DI,DX
    MOV AX,[_viewRotMatrix]
    IMUL BP
    ADD SI,AX
    ADC DI,DX
    SHL SI,1
    RCL DI,1
    MOV [_objCamXLo],SI
    MOV [_objCamXHi],DI
    MOV AX,[_viewRotMatrix+0Eh]
    IMUL BX
    MOV DI,DX
    MOV SI,AX
    MOV AX,[_viewRotMatrix+8]
    IMUL CX
    ADD SI,AX
    ADC DI,DX
    MOV AX,[_viewRotMatrix+2]
    IMUL BP
    ADD SI,AX
    ADC DI,DX
    SHL SI,1
    RCL DI,1
    MOV [_camTransXLo],SI
    MOV [_camTransXHi],DI
    MOV AX,[_viewRotMatrix+10h]
    IMUL BX
    MOV DI,DX
    MOV SI,AX
    MOV AX,[_viewRotMatrix+0Ah]
    IMUL CX
    ADD SI,AX
    ADC DI,DX
    MOV AX,[_viewRotMatrix+4]
    IMUL BP
    ADD SI,AX
    ADC DI,DX
    SHL SI,1
    RCL DI,1
    MOV [_camTransYLo],SI
    MOV [_camTransYHi],DI
    CMP DI,[_cullDistances]
    JG short loc_0A02
    MOV BX,[_objSizeClass]
    SHL BX,1
    CMP DI,[BX+offset DGROUP:nearClipDistances]
    JL short loc_0A02
    MOV SI,[_curPaddingX]
    MOV BP,[_curPaddingY]
    ADD SI,BX
    ADD BP,BX
    MOV CL,[_halfScaleRender]
    XOR CL,1h
    MOV AX,DI
    CWD
    XOR AX,DX
    SUB AX,DX
    MOV DI,AX
    ADD AX,[SI]
    SAR AX,CL
    MOV SI,AX
    SAR SI,1
    SAR SI,1
    ADD SI,AX
    MOV AX,[_objCamXHi]
    CWD
    XOR AX,DX
    SUB AX,DX
    CMP AX,SI
    JG short loc_0A02
    MOV SI,AX
    MOV AX,DI
    ADD AX,[BP+0h]
    SAR AX,CL
    MOV BX,AX
    CMP BYTE PTR [_cockpitVisible],0h
    JZ short loc_09E0
    SAR BX,1
    SAR BX,1
    SAR BX,1
    ADD BX,AX
    SAR BX,1
loc_09E0:
    MOV AX,[_camTransXHi]
    CWD
    XOR AX,DX
    SUB AX,DX
    CMP AX,BX
    JG short loc_0A02
    ADD SI,AX
    SAR SI,1
    SAR SI,1
    ADD SI,DI
    MOV [_objDistance],SI
    CMP SI,[_cullDistances]
    JG short loc_0A02
    SUB AX,AX
    POP SI
    RET
loc_0A02:
    MOV AX,1h
    OR AX,AX
    POP SI
    RET
transformAndCullObject endp

selectLod proc near
    MOV AL,[ES:SI]
    TEST AL,80h
    JZ short loc_0A31
    db 025h, 007h, 000h
    SHL AX,1
    MOV BX,AX
    MOV AX,[_objDistance]
    MOV CL,[_extraScaleShift]
    SAR AX,CL
    CMP AX,[BX+offset DGROUP:_lodDistances]
    JNG short loc_0A2C
    ADD SI,[ES:SI+1h]
    JMP short selectLod
loc_0A2C:
    ADD SI,BYTE PTR +0x3
    JMP short selectLod
loc_0A31:
    RET
selectLod endp

sub_202B2:
    LES SI,DWORD PTR [_modelStreamPtr]     ; far entry: load model far ptr, fall through into storeObjTransformByOpcode
storeObjTransformByOpcode proc near
    db 026h
    LODSB
    db 025h, 003h, 000h
    SHL AX,1
    MOV BX,AX
    MOV AX,[_spinAngle]
    MOV [BX+offset _objTransform],AX
    RET
storeObjTransformByOpcode endp

transformAndCullObjectFar proc far
    PUSH BP
    MOV BP,SP
    PUSH DI
    MOV CX,[BP+0Ah]
    MOV BX,[BP+8h]
    MOV BP,[BP+6h]
    CALL transformAndCullObject
    POP DI
    POP BP
    RETF
transformAndCullObjectFar endp

advanceModelPointerLod proc far
    PUSH SI
    LES SI,DWORD PTR [_modelStreamPtr]
    CALL selectLod
    MOV [_modelStreamPtr],SI
    POP SI
    RETF
advanceModelPointerLod endp

insertSortedObjectThunk proc near
    PUSH BP
    PUSH SI
    PUSH DI
    LES SI,DWORD PTR [_modelStreamPtr]
    CALL queueObject
    POP DI
    POP SI
    POP BP
    RET
insertSortedObjectThunk endp

renderSortedListFar proc far
    PUSH BP
    PUSH SI
    PUSH DI
    CALL renderSortedList
    POP DI
    POP SI
    POP BP
    RETF
renderSortedListFar endp

queueObject proc near
    MOV [_modelStreamPtr],SI
    MOV [_modelStreamPtr+2],ES
    MOV AX,DS
    MOV ES,AX
    MOV AX,[_sortedObjCount]
    db 03Dh, 023h, 000h
    JL short loc_0AAC
    MOV BX,[sortedObjList]
    MOV CX,22h
    MOV SI,offset sortedObjList+2
    MOV DI,offset sortedObjList
    REP movsw
    MOV DI,BX
    DEC AX
    MOV [_sortedObjCount],AX
    JMP short loc_0AB5
    NOP
loc_0AAC:
    MOV DI,offset sceneObjects
    MOV CL,5h
    SHL AX,CL
    ADD DI,AX
loc_0AB5:
    MOV AX,[_camTransYLo]
    MOV DX,[_camTransYHi]
    MOV CX,[_mapDetailLevel]
    MOV BX,CX
    SHL CX,1
    NEG CX
    ADD CX,BYTE PTR +0x8
    JZ short loc_0AD1
loc_0ACB:
    SAR DX,1
    RCR AX,1
    LOOP short loc_0ACB
loc_0AD1:
    CMP BX,BYTE PTR +0x2
    JNZ short loc_0AE0
    CMP WORD PTR [_objSizeClass],BYTE PTR +0x5
    JNZ short loc_0AE0
    ADD DX,BYTE PTR +0x20
loc_0AE0:
    MOV BP,DI
    PUSH AX
    PUSH DX
    STOSW
    MOV AX,DX
    STOSW
    MOV AX,[_modelStreamPtr]
    STOSW
    MOV AX,[_modelStreamPtr+2]
    STOSW
    MOV AX,[_objRelX]
    STOSW
    MOV AX,[_objRelY]
    STOSW
    MOV AX,[_objTransform]
    STOSW
    MOV AX,[_objTransform+2]
    STOSW
    MOV AX,[_objTransform+4]
    STOSW
    MOV AX,[_objTransform+6]
    STOSW
    MOV AX,[_objCamXLo]
    STOSW
    MOV AX,[_objCamXHi]
    STOSW
    MOV AX,[_camTransXLo]
    STOSW
    MOV AX,[_camTransXHi]
    STOSW
    MOV AX,[_camTransYLo]
    STOSW
    MOV AX,[_camTransYHi]
    STOSW
    POP DX
    POP AX
    MOV BX,[_sortedObjCount]
    SHL BX,1
    MOV CX,BX
loc_0B2A:
    SUB BX,BYTE PTR +0x2
    JS short loc_0B3E
    MOV DI,[BX+offset sortedObjList]
    CMP DX,[DI+2h]
    JG short loc_0B2A
    JL short loc_0B3E
    CMP AX,[DI]
    JA short loc_0B2A
loc_0B3E:
    SUB CX,BYTE PTR +0x2
    MOV DI,CX
    ADD DI, offset sortedObjList+2
    MOV SI,CX
    ADD SI, offset sortedObjList
    SUB CX,BX
    JNG short loc_0B59
    SHR CX,1
    CLI
    STD
    REP movsw
    CLD
    STI
loc_0B59:
    MOV [DI],BP
    INC WORD PTR [_sortedObjCount]
    RET
queueObject endp

renderSortedList proc near
    CMP WORD PTR [_sortedObjCount],BYTE PTR +0x0
    JZ short loc_0BBB
    MOV SI,offset sortedObjList-2
loc_0B6A:
    ADD SI,BYTE PTR +0x2
    PUSH SI
    MOV SI,[SI]
    ADD SI,BYTE PTR +0x4
    LODSW
    MOV [_modelStreamPtr],AX
    LODSW
    MOV [_modelStreamPtr+2],AX
    LODSW
    MOV [_objRelX],AX
    LODSW
    MOV [_objRelY],AX
    LODSW
    MOV [_objTransform],AX
    LODSW
    MOV [_objTransform+2],AX
    LODSW
    MOV [_objTransform+4],AX
    LODSW
    MOV [_objTransform+6],AX
    LODSW
    MOV [_objCamXLo],AX
    LODSW
    MOV [_objCamXHi],AX
    LODSW
    MOV [_camTransXLo],AX
    LODSW
    MOV [_camTransXHi],AX
    LODSW
    MOV [_camTransYLo],AX
    LODSW
    MOV [_camTransYHi],AX
    LES SI,DWORD PTR [_modelStreamPtr]
    CALL drawSceneObject
    POP SI
    DEC WORD PTR [_sortedObjCount]
    JZ short loc_0BBB
    JMP short loc_0B6A
loc_0BBB:
    RET
renderSortedList endp

processSceneObjectThunk proc near
    PUSH BP
    PUSH SI
    PUSH DI
    LES SI,DWORD PTR [_modelStreamPtr]
    CALL drawSceneObject
    POP DI
    POP SI
    POP BP
    RET
processSceneObjectThunk endp

findVisiblePlanesFar proc far
    PUSH BP
    PUSH SI
    PUSH DI
    MOV CX,[_objTransform]
    MOV AX,[_objRelY]
    MOV BP,[_objRelX]
    LES SI,DWORD PTR [_modelStreamPtr]
    CALL findVisiblePlanes
    MOV [_modelStreamPtr],SI
    POP DI
    POP SI
    POP BP
    RETF
findVisiblePlanesFar endp

drawSceneObject proc near
    MOV AH,[_dacSupported]
    OR AH,AH
    JZ short loc_0C16
MOV AL, byte ptr [_camTransYHi + 1]
    CBW
    NOT AH
    AND AL,AH
    SUB AH,AH
    SHR AX,1
    MOV AH,AL
    SUB AH,0h
    JNS short loc_0C04
    SUB AH,AH
loc_0C04:
    CMP AH,7h
    JNG short loc_0C0B
    MOV AH,7h
loc_0C0B:
    SHL AH,1
    SHL AH,1
    SHL AH,1
    SHL AH,1
    ADD AH,80h
loc_0C16:
    MOV [_objShade],AH
    MOV AL,[ES:SI]
    AND AL,3Fh
    CMP AL,3Eh
    JL short loc_0C2B
    JZ short loc_0C28
    JMP near ptr drawModelDot
loc_0C28:
    JMP near ptr drawModelDots
loc_0C2B:
    MOV AX,[_objTransform+2]
    OR AX,[_objTransform+4]
    OR AX,[_objTransform+6]
    OR AL,AH
MOV byte ptr [_objHasRotation], AL
    JZ short loc_0C60
    PUSH SI
    MOV DI,offset objRotMatrix
    MOV CX,[_objTransform+2]
    MOV SI,[_objTransform+4]
    MOV BP,[_objTransform+6]
    CALL buildInverseRotationMatrix
    MOV BX,offset objRotMatrix
    MOV SI,offset _viewRotMatrix
    MOV DI,offset modelViewMatrix
    CALL multiplyMatrix3x3
    POP SI
    JMP short loc_0C96
    NOP
loc_0C60:
    MOV AX,[_viewRotMatrix]
    MOV [modelViewMatrix],AX
    MOV AX,[_viewRotMatrix+2]
    MOV [modelViewMatrix+2],AX
    MOV AX,[_viewRotMatrix+4]
    MOV [modelViewMatrix+4],AX
    MOV AX,[_viewRotMatrix+6]
    MOV [modelViewMatrix+6],AX
    MOV AX,[_viewRotMatrix+8]
    MOV [modelViewMatrix+8],AX
    MOV AX,[_viewRotMatrix+0Ah]
    MOV [modelViewMatrix+10],AX
    MOV AX,[_viewRotMatrix+0Ch]
    MOV [modelViewMatrix+12],AX
    MOV AX,[_viewRotMatrix+0Eh]
    MOV [modelViewMatrix+14],AX
    MOV AX,[_viewRotMatrix+10h]
    MOV [modelViewMatrix+16],AX
loc_0C96:
    MOV CX,[_objTransform]
    MOV AX,[_objRelY]
    MOV BP,[_objRelX]
    CALL findVisiblePlanes
    CALL installDivZeroHandler
    CALL transformVertices
    CALL projectModelEdges
    CALL drawDisplayList
    CALL restoreDivZeroVector
    RET
drawSceneObject endp

findVisiblePlanes proc near
    NEG BP
    NEG AX
    NEG CX
    CMP BYTE PTR [_objHasRotation],0h
    JNZ short loc_0CCF
    MOV [_objDirX],BP
    MOV [_objDirY],CX
    MOV [_objDirZ],AX
    JMP near ptr loc_0D5E
loc_0CCF:
    MOV [_rotInputX],AX
    CALL transposeOrientationMatrix
    PUSH SI
    MOV AX,[_rotInputX]
    IMUL WORD PTR [objRotMatrix+12]
    MOV DI,DX
    MOV SI,AX
    MOV AX,CX
    IMUL WORD PTR [objRotMatrix+6]
    ADD SI,AX
    ADC DI,DX
    MOV AX,BP
    IMUL WORD PTR [objRotMatrix]
    ADD SI,AX
    ADC DI,DX
    SHL SI,1
    RCL DI,1
    SHL SI,1
    ADC DI,BYTE PTR +0x0
    MOV [_objDirX],DI
    MOV AX,[_rotInputX]
    IMUL WORD PTR [objRotMatrix+14]
    MOV DI,DX
    MOV SI,AX
    MOV AX,CX
    IMUL WORD PTR [objRotMatrix+8]
    ADD SI,AX
    ADC DI,DX
    MOV AX,BP
    IMUL WORD PTR [objRotMatrix+2]
    ADD SI,AX
    ADC DI,DX
    SHL SI,1
    RCL DI,1
    SHL SI,1
    ADC DI,BYTE PTR +0x0
    MOV [_objDirY],DI
    MOV AX,[_rotInputX]
    IMUL WORD PTR [objRotMatrix+16]
    MOV DI,DX
    MOV SI,AX
    MOV AX,CX
    IMUL WORD PTR [objRotMatrix+10]
    ADD SI,AX
    ADC DI,DX
    MOV AX,BP
    IMUL WORD PTR [objRotMatrix+4]
    ADD SI,AX
    ADC DI,DX
    SHL SI,1
    RCL DI,1
    SHL SI,1
    ADC DI,BYTE PTR +0x0
    MOV [_objDirZ],DI
    POP SI
    CALL transposeOrientationMatrix
loc_0D5E:
    db 026h
    LODSB
    db 025h, 01Fh, 000h
    MOV [_modelPlaneCount],AX
    MOV CX,AX
    SUB AX,AX
    CMP CX,BYTE PTR +0x10
    JNG short loc_0D70
    INC AX
loc_0D70:
MOV byte ptr [_modelWidePlaneMasks], AL
    MOV WORD PTR [_visiblePlanesLo],0FFFFh
    MOV WORD PTR [_visiblePlanesHi],0FFFFh
    OR CX,CX
    JZ short loc_0DC7
    MOV BX,1h
    SUB DI,DI
loc_0D88:
    PUSH BX
    db 026h
    LODSW
    IMUL WORD PTR [_objDirX]
    MOV BP,AX
    MOV BX,DX
    db 026h
    LODSW
    IMUL WORD PTR [_objDirZ]
    ADD BP,AX
    ADC BX,DX
    db 026h
    LODSW
    IMUL WORD PTR [_objDirY]
    ADD BP,AX
    ADC BX,DX
    db 026h
    LODSW
    CWD
    CMP BX,DX
    POP BX
    JG short loc_0DBF
    JL short loc_0DB5
    CMP BP,AX
    JNC short loc_0DBF
loc_0DB5:
    XOR [_visiblePlanesLo],BX
    XOR [_visiblePlanesHi],DI
    INC CH
loc_0DBF:
    SHL BX,1
    RCL DI,1
    DEC CL
    JNZ short loc_0D88
loc_0DC7:
MOV AL, byte ptr [_modelPlaneCount]
    CMP AL,4h
    JL short loc_0DD6
    CMP AL,CH
    JNZ short loc_0DD6
    INC WORD PTR [_insideObjectCount]
loc_0DD6:
    RET
findVisiblePlanes endp

    db 0C3h

seg001 ends

_advanceModelPointerLod equ advanceModelPointerLod
_queueObject equ queueObject
_drawSceneObject equ drawSceneObject
_drawOrQueueObject equ drawOrQueueObject
_renderSortedList equ renderSortedList
_renderSortedListFar equ renderSortedListFar
_findVisiblePlanes equ findVisiblePlanes
_findVisiblePlanesFar equ findVisiblePlanesFar
_selectLod equ selectLod
_storeObjTransformByOpcode equ storeObjTransformByOpcode
_transformAndCullObject equ transformAndCullObject
_transformAndCullObjectFar equ transformAndCullObjectFar

end
