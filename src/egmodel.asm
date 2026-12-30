; egmodel.asm - rotates, projects and draws the models of the 3D view
.MODEL large

EXTRN _objectPointXSlots:byte
EXTRN _objectPointYSlots:byte
EXTRN _objectPointZSlots:byte
EXTRN _colorLut:byte
EXTRN _dirtyRectMaxY:word
EXTRN _dirtyRectMinY:word
EXTRN _lineX1:word
EXTRN _lineX2:word
EXTRN _lineY1:word
EXTRN _lineY2:word
EXTRN _pointVertPoolOfY:byte
EXTRN _pointVertPoolOfZ:byte
EXTRN _objColorBase:word
EXTRN _objShade:byte
EXTRN _pointVertPoolOfX:byte
EXTRN _gfx_dirtyRect:far
EXTRN _gfx_drawLine:far
EXTRN _gfx_setDrawColor:far
EXTRN _sharedVertexCount:word
EXTRN _coordCountX:word
EXTRN _coordCountY:word
EXTRN _coordCountZ:word
EXTRN spanMinX:byte
EXTRN lookupCosineFar:far
EXTRN lookupSineFar:far

PUBLIC buildInverseRotationMatrix
PUBLIC buildRotationMatrix
PUBLIC buildRotationMatrixFar
PUBLIC cutAtNearPlane
PUBLIC drawModelDisplayList
PUBLIC drawModelDot
PUBLIC drawModelDots
PUBLIC drawPrimitiveEdges
PUBLIC multiplyMatrix3x3
PUBLIC multiplyMatrix3x3Far
PUBLIC projectModelEdges
PUBLIC projectModelEdgesFar
PUBLIC renderPrimitiveCommand
PUBLIC drawDisplayList
PUBLIC testVisibilityMask
PUBLIC rotateSharedVertices
PUBLIC rotateSharedVerticesFar
PUBLIC transformVertices
PUBLIC transposeOrientationMatrix
PUBLIC _buildInverseRotationMatrix
PUBLIC _buildRotationMatrix
PUBLIC _buildRotationMatrixFar
PUBLIC _cutAtNearPlane
PUBLIC _drawModelDisplayList
PUBLIC _drawPrimitiveEdges
PUBLIC _multiplyMatrix3x3
PUBLIC _multiplyMatrix3x3Far
PUBLIC _projectModelEdges
PUBLIC _projectModelEdgesFar
PUBLIC _renderPrimitiveCommand
PUBLIC _drawDisplayList
PUBLIC _testVisibilityMask
PUBLIC _rotateSharedVertices
PUBLIC _rotateSharedVerticesFar
PUBLIC _transformVertices
PUBLIC _transposeOrientationMatrix
PUBLIC _modelStreamPtr
PUBLIC _objRelX
PUBLIC _objRelY
PUBLIC _objTransform
PUBLIC _vtxScratch
PUBLIC _objCamXLo
PUBLIC _objCamXHi
PUBLIC _camTransXLo
PUBLIC _camTransXHi
PUBLIC _camTransYLo
PUBLIC _camTransYHi
PUBLIC _objHasRotation
PUBLIC _objDistance
PUBLIC _objSizeClass
PUBLIC _viewPosX
PUBLIC _viewPosY
PUBLIC _viewPosZ
PUBLIC _rotSinYaw
PUBLIC _rotCosYaw
PUBLIC _rotSinPitch
PUBLIC _rotCosPitch
PUBLIC _rotSinRoll
PUBLIC _rotCosRoll
PUBLIC _viewRotMatrix
PUBLIC objRotMatrix
PUBLIC modelViewMatrix
PUBLIC _sortedObjCount
PUBLIC _modelVtxCount
PUBLIC _modelPlaneCount
PUBLIC _modelWidePlaneMasks
PUBLIC _visiblePlanesLo
PUBLIC _visiblePlanesHi
PUBLIC _spinAngle
PUBLIC vtxCamX
PUBLIC vtxCamY
PUBLIC vtxDepth
PUBLIC vtxScreenX
PUBLIC vtxScreenY
PUBLIC sharedVtxX
PUBLIC sharedVtxY
PUBLIC sharedVtxDepth
PUBLIC alongXx
PUBLIC alongXy
PUBLIC alongXdepth
PUBLIC alongZx
PUBLIC alongZy
PUBLIC alongZdepth
PUBLIC alongYx
PUBLIC alongYy
PUBLIC alongYdepth
PUBLIC sceneObjects
PUBLIC sortedObjList
PUBLIC _scratchBuf
PUBLIC _objDirX
PUBLIC _objDirY
PUBLIC _objDirZ
PUBLIC _rotInputX
PUBLIC _insideObjectCount
PUBLIC _skipSharedVertices
PUBLIC _vtxLoopEnd
PUBLIC vtxScale
PUBLIC primBitMasks
PUBLIC primListCount
PUBLIC planeOrder
PUBLIC planeHidden
PUBLIC _primCoordPtr
PUBLIC _primCountPtr
PUBLIC _primDataBase
PUBLIC _primRunCount
PUBLIC _faceVtxCount
PUBLIC _vtxSlotPhase
PUBLIC clipVtxA0
PUBLIC clipVtxA1
PUBLIC clipVtxA2
PUBLIC clipVtxA3
PUBLIC clipVtxB0
PUBLIC clipVtxB1
PUBLIC clipVtxB2
PUBLIC clipVtxB3
PUBLIC _unusedClipFlag
PUBLIC _edgeRunCount
PUBLIC _savedPrimVtxScale

.DATA

_modelStreamPtr dw 2 dup(0) ; far pointer
_objRelX dw 0
_objRelY dw 0
_objTransform dw 4 dup(0)
; decodePic uses the memory from here on for its dictionary, 6144 bytes
_vtxScratch label word
_objCamXLo dw 0
_objCamXHi dw 0
_camTransXLo dw 0
_camTransXHi dw 0
_camTransYLo dw 0
_camTransYHi dw 0
_objHasRotation dw 0
    dw 3 dup(0) ; not used
_objDistance dw 0
_objSizeClass dw 0
_viewPosX dw 0
_viewPosY dw 0
_viewPosZ dw 0
_rotSinYaw dw 0
_rotCosYaw dw 0
_rotSinPitch dw 0
_rotCosPitch dw 0
_rotSinRoll dw 0
_rotCosRoll dw 0
; 3x3 matrices
_viewRotMatrix dw 9 dup(0)
objRotMatrix dw 9 dup(0)
modelViewMatrix dw 9 dup(0)
_sortedObjCount dw 0
_modelVtxCount dw 0
_modelPlaneCount dw 0
    dw 0 ; not used
_modelWidePlaneMasks dw 0
_visiblePlanesLo dw 0
_visiblePlanesHi dw 0
_spinAngle dw 0
; Four arrays with one entry of 32 bits for each vertex. The third holds the depth,
; or the numerator and denominator of a projection.
vtxCamX dw 242 dup(0)
vtxCamY dw 242 dup(0)
vtxDepth dw 242 dup(0)
vtxScreenX dw 242 dup(0)
vtxScreenY dw 242 dup(0)
; vertices shared by the primitives of a model
sharedVtxX dw 300 dup(0)
sharedVtxY dw 300 dup(0)
sharedVtxDepth dw 300 dup(0)
; view matrix times each value of the coordinate tables of the model
alongXx dw 64 dup(0)
alongXy dw 64 dup(0)
alongXdepth dw 64 dup(0)
alongZx dw 16 dup(0)
alongZy dw 16 dup(0)
alongZdepth dw 16 dup(0)
alongYx dw 64 dup(0)
alongYy dw 64 dup(0)
alongYdepth dw 64 dup(0)
; objects to draw, 32 bytes each, and pointers to them in the order of their distance
sceneObjects db 35 * 32 dup(0)
sortedObjList dw 35 dup(0)
; the edges of the model being drawn, 26 bytes each. Also the file buffer while loading.
_scratchBuf db 4160 dup(0)
; a point, rotated
_objDirX dw 0
_objDirY dw 0
_objDirZ dw 0
_rotInputX dw 0
_insideObjectCount dw 0
_skipSharedVertices db 0
_vtxLoopEnd dw 0
vtxScale dw 0
    db 0 ; not used
primBitMasks dw 1, 2, 4, 8, 10h, 20h, 40h, 80h
    dw 100h, 200h, 400h, 800h, 1000h, 2000h, 4000h, 8000h
primListCount db 0
planeOrder db 65 dup(0) ; the planes from back to front, see sortModelPlanes
planeHidden db 32 dup(0) ; 0 for each plane that faces the viewer, 0FFh for the others
_primCoordPtr dw 0
_primCountPtr dw 0
_primDataBase dw 0
_primRunCount db 0
_faceVtxCount db 0
_vtxSlotPhase db 0
clipVtxA0 dw 0
clipVtxA1 dw 0
clipVtxA2 dw 0
clipVtxA3 dw 0
clipVtxB0 dw 0
clipVtxB1 dw 0
clipVtxB2 dw 0
clipVtxB3 dw 0
    db 8 dup(0) ; not used
_unusedClipFlag db 0
_edgeRunCount db 0
_savedPrimVtxScale dw 0

seg001 segment word public 'CODE'
    assume cs:seg001

EXTRN clipLineSegment:near
EXTRN sortModelPlanes:near
EXTRN installDivZeroHandler:near
EXTRN restoreDivZeroVector:near
EXTRN projectVertexToScreen:near
EXTRN resetScanlineSpansImpl:near
EXTRN rasterizeEdge:near
EXTRN clampScanlineSpan:near
EXTRN clipToWindow:near

rotateSharedVerticesFar proc far
    PUSH BP
    PUSH SI
    PUSH DI
    CALL rotateSharedVertices
    POP DI
    POP SI
    POP BP
    RETF
rotateSharedVerticesFar endp

transformVertexListThunk proc near
    PUSH BP
    PUSH SI
    PUSH DI
    LES SI,DWORD PTR [_modelStreamPtr]
    CALL transformVertices
    MOV [_modelStreamPtr],SI
    POP DI
    POP SI
    POP BP
    RET
transformVertexListThunk endp

rotateSharedVertices proc near
    CMP WORD PTR [_sharedVertexCount],BYTE PTR +0x0
    JNZ short loc_0DFC
    RET
loc_0DFC:
    MOV BX,[_coordCountX]
    DEC BX
    SHL BX,1
    MOV DI,BX
    SHL DI,1
loc_0E07:
    MOV CX,[BX + offset _pointVertPoolOfX]
    MOV AX,[_viewRotMatrix]
    IMUL CX
    SHL AX,1
    RCL DX,1
    MOV [DI+offset DGROUP:alongXx],AX
    MOV [DI+offset DGROUP:alongXx+2],DX
    MOV AX,[_viewRotMatrix+2]
    IMUL CX
    SHL AX,1
    RCL DX,1
    MOV [DI+offset DGROUP:alongXy],AX
    MOV [DI+offset DGROUP:alongXy+2],DX
    MOV AX,[_viewRotMatrix+4]
    IMUL CX
    SHL AX,1
    RCL DX,1
    MOV [DI+offset DGROUP:alongXdepth],AX
    MOV [DI+offset DGROUP:alongXdepth+2],DX
    SUB DI,BYTE PTR +0x4
    SUB BX,BYTE PTR +0x2
    JNS short loc_0E07
    MOV BX,[_coordCountZ]
    DEC BX
    SHL BX,1
    MOV DI,BX
    SHL DI,1
loc_0E51:
    MOV CX,[BX + offset _pointVertPoolOfZ]
    MOV AX,[_viewRotMatrix+6]
    IMUL CX
    SHL AX,1
    RCL DX,1
    MOV [DI+offset DGROUP:alongZx],AX
    MOV [DI+offset DGROUP:alongZx+2],DX
    MOV AX,[_viewRotMatrix+8]
    IMUL CX
    SHL AX,1
    RCL DX,1
    MOV [DI+offset DGROUP:alongZy],AX
    MOV [DI+offset DGROUP:alongZy+2],DX
    MOV AX,[_viewRotMatrix+0Ah]
    IMUL CX
    SHL AX,1
    RCL DX,1
    MOV [DI+offset DGROUP:alongZdepth],AX
    MOV [DI+offset DGROUP:alongZdepth+2],DX
    SUB DI,BYTE PTR +0x4
    SUB BX,BYTE PTR +0x2
    JNS short loc_0E51
    MOV BX,[_coordCountY]
    DEC BX
    SHL BX,1
    MOV DI,BX
    SHL DI,1
loc_0E9B:
    MOV CX,[BX + offset _pointVertPoolOfY]
    MOV AX,[_viewRotMatrix+0Ch]
    IMUL CX
    SHL AX,1
    RCL DX,1
    MOV [DI+offset DGROUP:alongYx],AX
    MOV [DI+offset DGROUP:alongYx+2],DX
    MOV AX,[_viewRotMatrix+0Eh]
    IMUL CX
    SHL AX,1
    RCL DX,1
    MOV [DI+offset DGROUP:alongYy],AX
    MOV [DI+offset DGROUP:alongYy+2],DX
    MOV AX,[_viewRotMatrix+10h]
    IMUL CX
    SHL AX,1
    RCL DX,1
    MOV [DI+offset DGROUP:alongYdepth],AX
    MOV [DI+offset DGROUP:alongYdepth+2],DX
    SUB DI,BYTE PTR +0x4
    SUB BX,BYTE PTR +0x2
    JNS short loc_0E9B
    MOV SI,[_sharedVertexCount]
    DEC SI
loc_0EDF:
    MOV BX,[SI + offset _objectPointXSlots]
    AND BX,0FFh
    SHL BX,1
    SHL BX,1
    MOV DI,[SI + offset _objectPointYSlots]
    AND DI,0FFh
    SHL DI,1
    SHL DI,1
    MOV BP,[SI + offset _objectPointZSlots]
    AND BP,0FFh
    SHL BP,1
    SHL BP,1
    LES AX,DWORD PTR [BX+offset DGROUP:alongXx]
    MOV DX,ES
    LES CX,DWORD PTR [BP+offset DGROUP:alongZx]
    ADD AX,CX
    MOV CX,ES
    ADC DX,CX
    LES CX,DWORD PTR [DI+offset DGROUP:alongYx]
    ADD AX,CX
    MOV CX,ES
    ADC DX,CX
    SHL SI,1
    SHL SI,1
    MOV [SI+offset DGROUP:sharedVtxX],AX
    MOV [SI+offset DGROUP:sharedVtxX+2],DX
    LES AX,DWORD PTR [BX+offset DGROUP:alongXy]
    MOV DX,ES
    LES CX,DWORD PTR [BP+offset DGROUP:alongZy]
    ADD AX,CX
    MOV CX,ES
    ADC DX,CX
    LES CX,DWORD PTR [DI+offset DGROUP:alongYy]
    ADD AX,CX
    MOV CX,ES
    ADC DX,CX
    MOV [SI+offset DGROUP:sharedVtxY],AX
    MOV [SI+offset DGROUP:sharedVtxY+2],DX
    LES AX,DWORD PTR [BX+offset DGROUP:alongXdepth]
    MOV DX,ES
    LES CX,DWORD PTR [BP+offset DGROUP:alongZdepth]
    ADD AX,CX
    MOV CX,ES
    ADC DX,CX
    LES CX,DWORD PTR [DI+offset DGROUP:alongYdepth]
    ADD AX,CX
    MOV CX,ES
    ADC DX,CX
    MOV [SI+offset DGROUP:sharedVtxDepth],AX
    MOV [SI+offset DGROUP:sharedVtxDepth+2],DX
    SHR SI,1
    SHR SI,1
    DEC SI
    JS short loc_0F77
    JMP near ptr loc_0EDF
loc_0F77:
    RET
rotateSharedVertices endp

loc_0F78:
    MOV BL,AL
    AND BX,BYTE PTR +0x7f
    SHL BX,1
    SHL BX,1
    MOV [_vtxLoopEnd],BX
    MOV BX,0FFFCh
loc_0F88:
    ADD BX,BYTE PTR +0x4
    CMP BX,[_vtxLoopEnd]
    JL short loc_0F92
    RET
loc_0F92:
    CALL testVisibilityMask
    INC SI
    OR AX,AX
    JZ short loc_0F88
    MOV BP,[ES:SI-1h]
    AND BP,0FFh
    MOV AL,[BP + offset _objectPointZSlots]
    SUB AH,AH
    SHL AX,1
    MOV BP,AX
    MOV CX,[BP + offset _pointVertPoolOfZ]
    MOV BP,[ES:SI-1h]
    AND BP,0FFh
    MOV AL,[BP + offset _objectPointYSlots]
    SUB AH,AH
    SHL AX,1
    MOV BP,AX
    MOV AX,[BP + offset _pointVertPoolOfY]
    MOV [vtxScale],AX
    MOV BP,[ES:SI-1h]
    AND BP,0FFh
    MOV AL,[BP + offset _objectPointXSlots]
    SUB AH,AH
    SHL AX,1
    MOV BP,AX
    MOV BP,[BP + offset _pointVertPoolOfX]
    PUSH SI
    MOV AX,[vtxScale]
    IMUL WORD PTR [modelViewMatrix+12]
    MOV DI,DX
    MOV SI,AX
    MOV AX,[modelViewMatrix+6]
    IMUL CX
    ADD SI,AX
    ADC DI,DX
    MOV AX,[modelViewMatrix]
    IMUL BP
    ADD SI,AX
    ADC DI,DX
    SHL SI,1
    RCL DI,1
    ADD SI,[_objCamXLo]
    ADC DI,[_objCamXHi]
    MOV [BX+offset DGROUP:vtxCamX],SI
    MOV [BX+offset DGROUP:vtxCamX+2],DI
    MOV AX,[vtxScale]
    IMUL WORD PTR [modelViewMatrix+14]
    MOV DI,DX
    MOV SI,AX
    MOV AX,[modelViewMatrix+8]
    IMUL CX
    ADD SI,AX
    ADC DI,DX
    MOV AX,[modelViewMatrix+2]
    IMUL BP
    ADD SI,AX
    ADC DI,DX
    SHL SI,1
    RCL DI,1
    ADD SI,[_camTransXLo]
    ADC DI,[_camTransXHi]
    MOV [BX+offset DGROUP:vtxCamY],SI
    MOV [BX+offset DGROUP:vtxCamY+2],DI
    MOV AX,[vtxScale]
    IMUL WORD PTR [modelViewMatrix+16]
    MOV DI,DX
    MOV SI,AX
    MOV AX,[modelViewMatrix+10]
    IMUL CX
    ADD SI,AX
    ADC DI,DX
    MOV AX,[modelViewMatrix+4]
    IMUL BP
    ADD SI,AX
    ADC DI,DX
    SHL SI,1
    RCL DI,1
    ADD SI,[_camTransYLo]
    ADC DI,[_camTransYHi]
    MOV [BX+offset DGROUP:vtxDepth],SI
    MOV [BX+offset DGROUP:vtxDepth+2],DI
    CALL projectVertexToScreen
    POP SI
    JMP near ptr loc_0F88
loc_107A:
    JMP near ptr loc_0F78
loc_107D:
    CMP BYTE PTR [_skipSharedVertices],0h
    JNZ short loc_107A
    MOV CL,AL
    AND CX,BYTE PTR +0x7f
    SUB BX,BX
loc_108B:
    CALL testVisibilityMask
    JNZ short loc_1097
    INC SI
    ADD BX,BYTE PTR +0x4
    LOOP short loc_108B
    RET
loc_1097:
    db 026h
    LODSB
    SUB AH,AH
    SHL AX,1
    SHL AX,1
    MOV DI,AX
    MOV AX,[_objCamXLo]
    ADD AX,[DI+offset DGROUP:sharedVtxX]
    MOV [BX+offset DGROUP:vtxCamX],AX
    MOV AX,[_objCamXHi]
    ADC AX,[DI+offset DGROUP:sharedVtxX+2]
    MOV [BX+offset DGROUP:vtxCamX+2],AX
    MOV AX,[_camTransXLo]
    ADD AX,[DI+offset DGROUP:sharedVtxY]
    MOV [BX+offset DGROUP:vtxCamY],AX
    MOV AX,[_camTransXHi]
    ADC AX,[DI+offset DGROUP:sharedVtxY+2]
    MOV [BX+offset DGROUP:vtxCamY+2],AX
    MOV AX,[_camTransYLo]
    ADD AX,[DI+offset DGROUP:sharedVtxDepth]
    MOV [BX+offset DGROUP:vtxDepth],AX
    MOV AX,[_camTransYHi]
    ADC AX,[DI+offset DGROUP:sharedVtxDepth+2]
    MOV [BX+offset DGROUP:vtxDepth+2],AX
    PUSH CX
    PUSH SI
    CALL projectVertexToScreen
    POP SI
    POP CX
    ADD BX,BYTE PTR +0x4
    LOOP short loc_108B
    RET
transformVertices proc near
    db 026h
    LODSB
    TEST AL,80h
    JNZ short loc_107D
    TEST AL,7Fh
    JZ short loc_1113
    MOV BL,AL
    AND BX,BYTE PTR +0x7f
    SHL BX,1
    SHL BX,1
    MOV [_vtxLoopEnd],BX
    MOV BX,0FFFCh
loc_110A:
    ADD BX,BYTE PTR +0x4
    CMP BX,[_vtxLoopEnd]
    JL short loc_1114
loc_1113:
    RET
loc_1114:
    CALL testVisibilityMask
    ADD SI,BYTE PTR +0x6
    OR AX,AX
    JZ short loc_110A
    MOV BP,[ES:SI-6h]
    MOV CX,[ES:SI-2h]
    MOV AX,[ES:SI-4h]
    MOV [vtxScale],AX
    PUSH SI
    IMUL WORD PTR [modelViewMatrix+12]
    MOV DI,DX
    MOV SI,AX
    MOV AX,[modelViewMatrix+6]
    IMUL CX
    ADD SI,AX
    ADC DI,DX
    MOV AX,[modelViewMatrix]
    IMUL BP
    ADD SI,AX
    ADC DI,DX
    SHL SI,1
    RCL DI,1
    ADD SI,[_objCamXLo]
    ADC DI,[_objCamXHi]
    MOV [BX+offset DGROUP:vtxCamX],SI
    MOV [BX+offset DGROUP:vtxCamX+2],DI
    MOV AX,[vtxScale]
    IMUL WORD PTR [modelViewMatrix+14]
    MOV DI,DX
    MOV SI,AX
    MOV AX,[modelViewMatrix+8]
    IMUL CX
    ADD SI,AX
    ADC DI,DX
    MOV AX,[modelViewMatrix+2]
    IMUL BP
    ADD SI,AX
    ADC DI,DX
    SHL SI,1
    RCL DI,1
    ADD SI,[_camTransXLo]
    ADC DI,[_camTransXHi]
    MOV [BX+offset DGROUP:vtxCamY],SI
    MOV [BX+offset DGROUP:vtxCamY+2],DI
    MOV AX,[vtxScale]
    IMUL WORD PTR [modelViewMatrix+16]
    MOV DI,DX
    MOV SI,AX
    MOV AX,[modelViewMatrix+10]
    IMUL CX
    ADD SI,AX
    ADC DI,DX
    MOV AX,[modelViewMatrix+4]
    IMUL BP
    ADD SI,AX
    ADC DI,DX
    SHL SI,1
    RCL DI,1
    ADD SI,[_camTransYLo]
    ADC DI,[_camTransYHi]
    MOV [BX+offset DGROUP:vtxDepth],SI
    MOV [BX+offset DGROUP:vtxDepth+2],DI
    CALL projectVertexToScreen
    POP SI
    JMP near ptr loc_110A
transformVertices endp

    db 000h
projectModelEdgesFar proc far
    db 055h
    db 056h
    PUSH DI
    LES SI,DWORD PTR [_modelStreamPtr]
    CALL projectModelEdges
    MOV [_modelStreamPtr],SI
    POP DI
    POP SI
    POP BP
    RETF
projectModelEdgesFar endp

projectModelEdges proc near
    SUB AH,AH
    db 026h
    LODSB
    OR AX,AX
    JZ short loc_11F5
    MOV CX,AX
    SUB DI,DI
    ADD DI, offset DGROUP:_scratchBuf
loc_11E8:
    CALL testVisibilityMask
    JNZ short loc_11F6
    ADD SI,BYTE PTR +0x2
    ADD DI,BYTE PTR +0x1a
    LOOP short loc_11E8
loc_11F5:
    RET
loc_11F6:
    SUB AH,AH
    db 026h
    LODSB
    MOV BX,AX
    SHL BX,1
    SHL BX,1
    db 026h
    LODSB
    MOV BP,AX
    SHL BP,1
    SHL BP,1
    MOV BYTE PTR [DI+18h],0h
    CMP WORD PTR [BX+offset DGROUP:vtxDepth+2],BYTE PTR +0x1
    JL short loc_1240
    CMP WORD PTR [BP+offset DGROUP:vtxDepth+2],BYTE PTR +0x1
    JL short loc_1238
    MOV AX,[BX+offset DGROUP:vtxScreenX]
    MOV [DI],AX
    MOV AX,[BX+offset DGROUP:vtxScreenX+2h]
    MOV [DI+2h],AX
    MOV AX,[BX+offset DGROUP:vtxScreenY]
    MOV [DI+4h],AX
    MOV AX,[BX+offset DGROUP:vtxScreenY+2h]
    MOV [DI+6h],AX
    JMP short loc_1251
    NOP
loc_1238:
    db 087h, 0EBh
    CALL cutAtNearPlane
    JMP short loc_1251
    NOP
loc_1240:
    CMP WORD PTR [BP+offset DGROUP:vtxDepth+2],BYTE PTR +0x1
    JNL short loc_124E
    OR BYTE PTR [DI+18h],80h
    JMP short loc_1278
    NOP
loc_124E:
    CALL cutAtNearPlane
loc_1251:
    MOV AX,[BP+offset DGROUP:vtxScreenX]
    MOV [DI+8h],AX
    MOV AX,[BP+offset DGROUP:vtxScreenX+2h]
    MOV [DI+0Ah],AX
    MOV AX,[BP+offset DGROUP:vtxScreenY]
    MOV [DI+0Ch],AX
    MOV AX,[BP+offset DGROUP:vtxScreenY+2h]
    MOV [DI+0Eh],AX
    PUSH CX
    PUSH SI
    CALL clipLineSegment
    MOV ES,[_modelStreamPtr+2]
    POP SI
    POP CX
loc_1278:
    ADD DI,BYTE PTR +0x1a
    DEC CX
    JZ short loc_1281
    JMP near ptr loc_11E8
loc_1281:
    RET
projectModelEdges endp

cutAtNearPlane proc near
    PUSH ES
    PUSH CX
    PUSH SI
    PUSH DI
    MOV AX,[BP+offset DGROUP:vtxDepth]
    MOV DX,[BP+offset DGROUP:vtxDepth+2]
    MOV CX,DX
    SUB CX,[BX+offset DGROUP:vtxDepth+2]
    DEC DX
    DIV CX
    SHR AX,1
    MOV CX,AX
    MOV DX,[BP+offset DGROUP:vtxCamX]
    MOV AX,[BP+offset DGROUP:vtxCamX+2]
    MOV SI,DX
    MOV DI,AX
    SUB DX,[BX+offset DGROUP:vtxCamX]
    SBB AX,[BX+offset DGROUP:vtxCamX+2]
    SHL DX,1
    db 015h, 000h, 000h
    IMUL CX
    SHL AX,1
    RCL DX,1
    SUB SI,AX
    SBB DI,DX
    MOV [vtxCamX+1E0h],SI
    MOV [vtxCamX+1E2h],DI
    MOV DX,[BP+offset DGROUP:vtxCamY]
    MOV AX,[BP+offset DGROUP:vtxCamY+2]
    MOV SI,DX
    MOV DI,AX
    SUB DX,[BX+offset DGROUP:vtxCamY]
    SBB AX,[BX+offset DGROUP:vtxCamY+2]
    SHL DX,1
    db 015h, 000h, 000h
    IMUL CX
    SHL AX,1
    RCL DX,1
    SUB SI,AX
    SBB DI,DX
    MOV [vtxCamY+1E0h],SI
    MOV [vtxCamY+1E2h],DI
    MOV WORD PTR [vtxDepth+1E0h],0h
    MOV WORD PTR [vtxDepth+1E2h],1h
    PUSH BX
    MOV BX,1E0h
    CALL projectVertexToScreen
    POP BX
    POP DI
    LES AX,DWORD PTR [vtxScreenX+1E0h]
    MOV [DI],AX
    MOV [DI+2h],ES
    MOV [DI+10h],AX
    MOV [DI+12h],ES
    LES AX,DWORD PTR [vtxScreenY+1E0h]
    MOV [DI+4h],AX
    MOV [DI+6h],ES
    MOV [DI+14h],AX
    MOV [DI+16h],ES
    OR WORD PTR [DI+18h],BYTE PTR +0x40
    POP SI
    POP CX
    POP ES
    RET
cutAtNearPlane endp

    db 000h
buildRotationMatrixFar proc far
    db 055h
    db 08Bh
    IN AL,DX
    PUSH SI
    PUSH DI
    MOV DI,[BP+6h]
    MOV CX,[BP+8h]
    MOV SI,[BP+0Ah]
    MOV BP,[BP+0Ch]
    CALL buildRotationMatrix
    POP DI
    POP SI
    POP BP
    RETF
buildRotationMatrixFar endp

buildOrientationFromAngles proc near
    PUSH BP
    PUSH SI
    PUSH DI
    MOV DI,offset DGROUP:objRotMatrix
    MOV CX,[_objTransform+2]
    MOV SI,[_objTransform+4]
    MOV BP,[_objTransform+6]
    CALL buildInverseRotationMatrix
    POP DI
    POP SI
    POP BP
    RET
buildOrientationFromAngles endp

buildRotationMatrix proc near
    MOV BX,CX
    call far ptr lookupSineFar
    MOV [_rotSinYaw],BX
    MOV BX,CX
    call far ptr lookupCosineFar
    MOV [_rotCosYaw],BX
    MOV BX,BP
    call far ptr lookupSineFar
    MOV [_rotSinRoll],BX
    MOV BX,BP
    call far ptr lookupCosineFar
    MOV [_rotCosRoll],BX
    MOV BX,SI
    call far ptr lookupSineFar
    MOV [_rotSinPitch],BX
    MOV BX,SI
    call far ptr lookupCosineFar
    MOV [_rotCosPitch],BX
    MOV AX,[_rotSinPitch]
    IMUL WORD PTR [_rotSinRoll]
    SHL AX,1
    RCL DX,1
    MOV SI,DX
    MOV AX,DX
    IMUL WORD PTR [_rotSinYaw]
    SHL AX,1
    RCL DX,1
    MOV BX,AX
    MOV CX,DX
    MOV AX,[_rotCosYaw]
    IMUL WORD PTR [_rotCosRoll]
    SHL AX,1
    RCL DX,1
    ADD AX,BX
    ADC DX,CX
    MOV [DI],DX
    MOV AX,[_rotSinPitch]
    IMUL WORD PTR [_rotCosRoll]
    SHL AX,1
    RCL DX,1
    MOV BP,DX
    MOV AX,DX
    IMUL WORD PTR [_rotSinYaw]
    SHL AX,1
    RCL DX,1
    MOV BX,AX
    MOV CX,DX
    MOV AX,[_rotCosYaw]
    IMUL WORD PTR [_rotSinRoll]
    SHL AX,1
    RCL DX,1
    SUB BX,AX
    SBB CX,DX
    MOV [DI+2h],CX
    MOV AX,[_rotSinYaw]
    IMUL WORD PTR [_rotCosPitch]
    SHL AX,1
    RCL DX,1
    MOV [DI+4h],DX
    MOV AX,[_rotSinRoll]
    IMUL WORD PTR [_rotCosPitch]
    SHL AX,1
    RCL DX,1
    MOV [DI+6h],DX
    MOV AX,[_rotCosRoll]
    IMUL WORD PTR [_rotCosPitch]
    SHL AX,1
    RCL DX,1
    MOV [DI+8h],DX
    MOV AX,[_rotSinPitch]
    NEG AX
    MOV [DI+0Ah],AX
    MOV AX,SI
    IMUL WORD PTR [_rotCosYaw]
    SHL AX,1
    RCL DX,1
    MOV BX,AX
    MOV CX,DX
    MOV AX,[_rotSinYaw]
    IMUL WORD PTR [_rotCosRoll]
    SHL AX,1
    RCL DX,1
    SUB BX,AX
    SBB CX,DX
    MOV [DI+0Ch],CX
    MOV AX,BP
    IMUL WORD PTR [_rotCosYaw]
    SHL AX,1
    RCL DX,1
    MOV BX,AX
    MOV CX,DX
    MOV AX,[_rotSinYaw]
    IMUL WORD PTR [_rotSinRoll]
    SHL AX,1
    RCL DX,1
    ADD AX,BX
    ADC DX,CX
    MOV [DI+0Eh],DX
    MOV AX,[_rotCosYaw]
    IMUL WORD PTR [_rotCosPitch]
    SHL AX,1
    RCL DX,1
    MOV [DI+10h],DX
    RET
buildRotationMatrix endp

buildInverseRotationMatrix proc near
    MOV BX,CX
    call far ptr lookupSineFar
    MOV [_rotSinYaw],BX
    MOV BX,CX
    call far ptr lookupCosineFar
    MOV [_rotCosYaw],BX
    MOV BX,BP
    call far ptr lookupSineFar
    MOV [_rotSinRoll],BX
    MOV BX,BP
    call far ptr lookupCosineFar
    MOV [_rotCosRoll],BX
    MOV BX,SI
    call far ptr lookupSineFar
    MOV [_rotSinPitch],BX
    MOV BX,SI
    call far ptr lookupCosineFar
    MOV [_rotCosPitch],BX
    MOV AX,[_rotSinPitch]
    IMUL WORD PTR [_rotSinRoll]
    SHL AX,1
    RCL DX,1
    MOV SI,DX
    MOV AX,DX
    IMUL WORD PTR [_rotSinYaw]
    SHL AX,1
    RCL DX,1
    MOV BX,AX
    MOV CX,DX
    MOV AX,[_rotCosYaw]
    IMUL WORD PTR [_rotCosRoll]
    SHL AX,1
    RCL DX,1
    SUB AX,BX
    SBB DX,CX
    MOV [DI],DX
    MOV AX,[_rotSinPitch]
    IMUL WORD PTR [_rotCosRoll]
    SHL AX,1
    RCL DX,1
    MOV BP,DX
    MOV AX,DX
    IMUL WORD PTR [_rotSinYaw]
    SHL AX,1
    RCL DX,1
    MOV BX,AX
    MOV CX,DX
    MOV AX,[_rotCosYaw]
    IMUL WORD PTR [_rotSinRoll]
    SHL AX,1
    RCL DX,1
    ADD BX,AX
    ADC CX,DX
    MOV [DI+6h],CX
    MOV AX,[_rotSinYaw]
    IMUL WORD PTR [_rotCosPitch]
    SHL AX,1
    RCL DX,1
    NEG DX
    MOV [DI+0Ch],DX
    MOV AX,[_rotSinRoll]
    IMUL WORD PTR [_rotCosPitch]
    SHL AX,1
    RCL DX,1
    NEG DX
    MOV [DI+2h],DX
    MOV AX,[_rotCosRoll]
    IMUL WORD PTR [_rotCosPitch]
    SHL AX,1
    RCL DX,1
    MOV [DI+8h],DX
    MOV AX,[_rotSinPitch]
    MOV [DI+0Eh],AX
    MOV AX,SI
    IMUL WORD PTR [_rotCosYaw]
    SHL AX,1
    RCL DX,1
    MOV BX,AX
    MOV CX,DX
    MOV AX,[_rotSinYaw]
    IMUL WORD PTR [_rotCosRoll]
    SHL AX,1
    RCL DX,1
    ADD BX,AX
    ADC CX,DX
    MOV [DI+4h],CX
    MOV AX,BP
    IMUL WORD PTR [_rotCosYaw]
    SHL AX,1
    RCL DX,1
    MOV BX,AX
    MOV CX,DX
    MOV AX,[_rotSinYaw]
    IMUL WORD PTR [_rotSinRoll]
    SHL AX,1
    RCL DX,1
    SUB AX,BX
    SBB DX,CX
    MOV [DI+0Ah],DX
    MOV AX,[_rotCosYaw]
    IMUL WORD PTR [_rotCosPitch]
    SHL AX,1
    RCL DX,1
    MOV [DI+10h],DX
    RET
buildInverseRotationMatrix endp

transposeOrientationMatrix proc near
    MOV BX,offset DGROUP:objRotMatrix
    MOV AX,[BX+2h]
    XCHG [BX+6h],AX
    MOV [BX+2h],AX
    MOV AX,[BX+4h]
    XCHG [BX+0Ch],AX
    MOV [BX+4h],AX
    MOV AX,[BX+0Ah]
    XCHG [BX+0Eh],AX
    MOV [BX+0Ah],AX
    RET
transposeOrientationMatrix endp

multiplyMatrix3x3Far proc far
    PUSH BP
    MOV BP,SP
    PUSH SI
    PUSH DI
    MOV BX,[BP+6h]
    MOV SI,[BP+8h]
    MOV DI,[BP+0Ah]
    CALL multiplyMatrix3x3
    POP DI
    POP SI
    POP BP
    RETF
multiplyMatrix3x3Far endp

; BUGFIX: an entry that rounds to just past 1.0 or -1.0 wraps around to the opposite sign, which flips
; that axis. The sums should be limited to +/-7FFFh.
multiplyMatrix3x3 proc near
    MOV AX,[BX]
    IMUL WORD PTR [SI]
    SHL AX,1
    RCL DX,1
    MOV BP,AX
    MOV CX,DX
    MOV AX,[BX+2h]
    IMUL WORD PTR [SI+6h]
    SHL AX,1
    RCL DX,1
    ADD BP,AX
    ADC CX,DX
    MOV AX,[BX+4h]
    IMUL WORD PTR [SI+0Ch]
    SHL AX,1
    RCL DX,1
    ADD BP,AX
    ADC CX,DX
    MOV [DI],CX
    MOV AX,[BX]
    IMUL WORD PTR [SI+2h]
    SHL AX,1
    RCL DX,1
    MOV BP,AX
    MOV CX,DX
    MOV AX,[BX+2h]
    IMUL WORD PTR [SI+8h]
    SHL AX,1
    RCL DX,1
    ADD BP,AX
    ADC CX,DX
    MOV AX,[BX+4h]
    IMUL WORD PTR [SI+0Eh]
    SHL AX,1
    RCL DX,1
    ADD BP,AX
    ADC CX,DX
    MOV [DI+2h],CX
    MOV AX,[BX]
    IMUL WORD PTR [SI+4h]
    SHL AX,1
    RCL DX,1
    MOV BP,AX
    MOV CX,DX
    MOV AX,[BX+2h]
    IMUL WORD PTR [SI+0Ah]
    SHL AX,1
    RCL DX,1
    ADD BP,AX
    ADC CX,DX
    MOV AX,[BX+4h]
    IMUL WORD PTR [SI+10h]
    SHL AX,1
    RCL DX,1
    ADD BP,AX
    ADC CX,DX
    MOV [DI+4h],CX
    MOV AX,[BX+6h]
    IMUL WORD PTR [SI]
    SHL AX,1
    RCL DX,1
    MOV BP,AX
    MOV CX,DX
    MOV AX,[BX+8h]
    IMUL WORD PTR [SI+6h]
    SHL AX,1
    RCL DX,1
    ADD BP,AX
    ADC CX,DX
    MOV AX,[BX+0Ah]
    IMUL WORD PTR [SI+0Ch]
    SHL AX,1
    RCL DX,1
    ADD BP,AX
    ADC CX,DX
    MOV [DI+6h],CX
    MOV AX,[BX+6h]
    IMUL WORD PTR [SI+2h]
    SHL AX,1
    RCL DX,1
    MOV BP,AX
    MOV CX,DX
    MOV AX,[BX+8h]
    IMUL WORD PTR [SI+8h]
    SHL AX,1
    RCL DX,1
    ADD BP,AX
    ADC CX,DX
    MOV AX,[BX+0Ah]
    IMUL WORD PTR [SI+0Eh]
    SHL AX,1
    RCL DX,1
    ADD BP,AX
    ADC CX,DX
    MOV [DI+8h],CX
    MOV AX,[BX+6h]
    IMUL WORD PTR [SI+4h]
    SHL AX,1
    RCL DX,1
    MOV BP,AX
    MOV CX,DX
    MOV AX,[BX+8h]
    IMUL WORD PTR [SI+0Ah]
    SHL AX,1
    RCL DX,1
    ADD BP,AX
    ADC CX,DX
    MOV AX,[BX+0Ah]
    IMUL WORD PTR [SI+10h]
    SHL AX,1
    RCL DX,1
    ADD BP,AX
    ADC CX,DX
    MOV [DI+0Ah],CX
    MOV AX,[BX+0Ch]
    IMUL WORD PTR [SI]
    SHL AX,1
    RCL DX,1
    MOV BP,AX
    MOV CX,DX
    MOV AX,[BX+0Eh]
    IMUL WORD PTR [SI+6h]
    SHL AX,1
    RCL DX,1
    ADD BP,AX
    ADC CX,DX
    MOV AX,[BX+10h]
    IMUL WORD PTR [SI+0Ch]
    SHL AX,1
    RCL DX,1
    ADD BP,AX
    ADC CX,DX
    MOV [DI+0Ch],CX
    MOV AX,[BX+0Ch]
    IMUL WORD PTR [SI+2h]
    SHL AX,1
    RCL DX,1
    MOV BP,AX
    MOV CX,DX
    MOV AX,[BX+0Eh]
    IMUL WORD PTR [SI+8h]
    SHL AX,1
    RCL DX,1
    ADD BP,AX
    ADC CX,DX
    MOV AX,[BX+10h]
    IMUL WORD PTR [SI+0Eh]
    SHL AX,1
    RCL DX,1
    ADD BP,AX
    ADC CX,DX
    MOV [DI+0Eh],CX
    MOV AX,[BX+0Ch]
    IMUL WORD PTR [SI+4h]
    SHL AX,1
    RCL DX,1
    MOV BP,AX
    MOV CX,DX
    MOV AX,[BX+0Eh]
    IMUL WORD PTR [SI+0Ah]
    SHL AX,1
    RCL DX,1
    ADD BP,AX
    ADC CX,DX
    MOV AX,[BX+10h]
    IMUL WORD PTR [SI+10h]
    SHL AX,1
    RCL DX,1
    ADD BP,AX
    ADC CX,DX
    MOV [DI+10h],CX
    RET
multiplyMatrix3x3 endp

drawModelDisplayList proc far
    PUSH BP
    PUSH SI
    PUSH DI
    LES SI,DWORD PTR [_modelStreamPtr]
    CALL drawDisplayList
    POP DI
    POP SI
    POP BP
    RETF
drawModelDisplayList endp

drawDisplayList proc near
    db 026h
    LODSB
    OR AL,AL
    JZ short loc_1780
    CMP AL,0FFh
    JZ short loc_1781
    MOV [primListCount],AL
loc_1777:
    CALL renderPrimitiveCommand
    DEC BYTE PTR [primListCount]
    JNZ short loc_1777
loc_1780:
    RET
loc_1781:
    MOV AX,[_visiblePlanesLo]
    MOV BP,[_visiblePlanesHi]
    MOV CX,[_modelPlaneCount]
    MOV DI,offset DGROUP:planeHidden
    MOV BX,DI
loc_1791:
    SHR BP,1
    RCR AX,1
    MOV DL,0FFh
    ADC DL,0h
    MOV [DI],DL
    INC DI
    LOOP short loc_1791
    MOV DI,offset DGROUP:planeOrder
    PUSH SI
    CALL sortModelPlanes
    POP SI
    MOV BX,[_modelPlaneCount]
    MOV AX,BX
    SHL AX,1
    ADD SI,AX
    INC SI
    MOV [_primCoordPtr],SI
    ADD SI,AX
    MOV [_primCountPtr],SI
    ADD SI,BX
    MOV [_primDataBase],SI
    MOV SI,offset DGROUP:planeOrder
    LODSB
loc_17C6:
    SUB AH,AH
    PUSH SI
    MOV DI,[_primCountPtr]
    ADD DI,AX
    MOV BL,[ES:DI]
    MOV [_primRunCount],BL
    MOV SI,[_primCoordPtr]
    SHL AX,1
    ADD SI,AX
    MOV SI,[ES:SI]
    ADD SI,[_primDataBase]
loc_17E5:
    CALL renderPrimitiveCommand
    DEC BYTE PTR [_primRunCount]
    JNZ short loc_17E5
    POP SI
    LODSB
    CMP AL,0FFh
    JNZ short loc_17C6
    RET
drawDisplayList endp

renderPrimitiveCommand proc near
    db 026h
    LODSB
    MOV BL,AL
    AND AL,3h
    CMP AL,1h
    JZ short loc_184E
    CALL testVisibilityMask
    JNZ short loc_1808
    ADD SI,BYTE PTR +0x2
    RET
loc_1808:
    db 026h
    LODSB
    SUB AH,AH
    SHL AX,1
    MOV BX,AX
    SHL BX,1
    SHL BX,1
    MOV CX,BX
    SHL CX,1
    ADD BX,CX
    ADD BX,AX
    ADD BX, offset DGROUP:_scratchBuf
    TEST BYTE PTR [BX+18h],80h
    JZ short loc_1828
    INC SI
    RET
loc_1828:
    db 026h
    LODSB
    SUB AH,AH
    MOV DI,AX
    MOV AH,[DI+offset _colorLut]
    ADD AH,[_objShade]
    call far ptr _gfx_setDrawColor
    MOV CX,[BX+8h]
    MOV DX,[BX+0Ch]
    MOV AX,[BX]
    MOV BX,[BX+4h]
    PUSH SI
    call far ptr _gfx_drawLine
    POP SI
    RET
loc_184E:
    db 026h
    LODSB
    SHR BL,1
    SHR BL,1
    MOV CL,BL
    AND BX,BYTE PTR +0x1e
    MOV BX,[BX+offset DGROUP:primBitMasks]
    TEST CL,20h
    JNZ short loc_186E
    TEST [_visiblePlanesLo],BX
    JNZ short loc_1874
loc_1868:
    SUB AH,AH
    ADD SI,AX
    INC SI
    RET
loc_186E:
    TEST [_visiblePlanesHi],BX
    JZ short loc_1868
loc_1874:
    MOV [_faceVtxCount],AL
    MOV BL,AL
    SUB BH,BH
    MOV BL,[ES:BX+SI]
    CMP BL,0FFh
    JZ short loc_1868
    CMP WORD PTR [_objColorBase],400h
    JNZ short loc_1890
    CMP BL,1h
    JNZ short loc_1868
loc_1890:
    MOV DI,BX
    MOV AH,[DI+offset _colorLut]
    ADD AH,[_objShade]
    call far ptr _gfx_setDrawColor
    CALL resetScanlineSpansImpl
    MOV ES,[_modelStreamPtr+2]
    MOV BYTE PTR [_vtxSlotPhase],0h
loc_18AB:
    db 026h
    LODSB
    SUB AH,AH
    SHL AX,1
    MOV BX,AX
    SHL BX,1
    SHL BX,1
    MOV CX,BX
    SHL CX,1
    ADD BX,CX
    ADD BX,AX
    ADD BX, offset DGROUP:_scratchBuf
    TEST BYTE PTR [BX+18h],40h
    JZ short loc_1901
    MOV AX,[BX+10h]
    MOV DX,[BX+12h]
    MOV CX,[BX+14h]
    MOV DI,[BX+16h]
    CMP BYTE PTR [_vtxSlotPhase],0h
    JNZ short loc_18EE
    MOV [clipVtxA0],AX
    MOV [clipVtxA1],DX
    MOV [clipVtxA2],CX
    MOV [clipVtxA3],DI
    JMP short loc_18FD
    NOP
loc_18EE:
    MOV [clipVtxB0],AX
    MOV [clipVtxB1],DX
    MOV [clipVtxB2],CX
    MOV [clipVtxB3],DI
loc_18FD:
    INC BYTE PTR [_vtxSlotPhase]
loc_1901:
    PUSH SI
    CALL drawPrimitiveEdges
    POP SI
    DEC BYTE PTR [_faceVtxCount]
    JNZ short loc_18AB
    INC SI
    PUSH SI
    CMP BYTE PTR [_vtxSlotPhase],2h
    JL short loc_1929
    MOV BYTE PTR [_unusedClipFlag],0h
    MOV DI,offset DGROUP:clipVtxA0
    CALL clipLineSegment
    MOV ES,[_modelStreamPtr+2]
    MOV BX,DI
    CALL drawPrimitiveEdges
loc_1929:
    MOV AX,[_dirtyRectMinY]
    MOV CX,[_dirtyRectMaxY]
    MOV BX,offset spanMinX
    call far ptr _gfx_dirtyRect
    POP SI
    RET
renderPrimitiveCommand endp

drawPrimitiveEdges proc near
    TEST BYTE PTR [BX+18h],80h
    JNZ short loc_195C
    MOV AX,[BX]
    MOV [_lineX1],AX
    MOV AX,[BX+4h]
    MOV [_lineY1],AX
    MOV AX,[BX+8h]
    MOV [_lineX2],AX
    MOV AX,[BX+0Ch]
    MOV [_lineY2],AX
    PUSH BX
    CALL rasterizeEdge
    POP BX
loc_195C:
    TEST BYTE PTR [BX+18h],20h
    JZ short loc_1973
    MOV SI,[BX]
    MOV DI,[BX+4h]
    MOV DX,[BX+6h]
    PUSH BX
    CALL clampScanlineSpan
    MOV ES,[_modelStreamPtr+2]
    POP BX
loc_1973:
    TEST BYTE PTR [BX+18h],10h
    JZ short loc_1989
    MOV SI,[BX+8h]
    MOV DI,[BX+0Ch]
    MOV DX,[BX+0Eh]
    CALL clampScanlineSpan
    MOV ES,[_modelStreamPtr+2]
loc_1989:
    RET
drawPrimitiveEdges endp

drawModelDot:
    MOV AX,[_camTransYHi]
    CMP AX,word ptr 1
    JL short loc_19E7
    MOV [vtxDepth+2],AX
    MOV AX,[_camTransYLo]
    MOV [vtxDepth],AX
    MOV AX,[_objCamXLo]
    MOV [vtxCamX],AX
    MOV AX,[_objCamXHi]
    MOV [vtxCamX+2],AX
    MOV AX,[_camTransXLo]
    MOV [vtxCamY],AX
    MOV AX,[_camTransXHi]
    MOV [vtxCamY+2],AX
    INC SI
    db 026h
    LODSB
    SUB AH,AH
    MOV DI,AX
    MOV AH,[DI+offset _colorLut]
    ADD AH,[_objShade]
    call far ptr _gfx_setDrawColor
    CALL installDivZeroHandler
    SUB BX,BX
    CALL projectVertexToScreen
    CALL restoreDivZeroVector
    MOV AX,[vtxScreenX]
    MOV [_lineX1],AX
    MOV [_lineX2],AX
    MOV AX,[vtxScreenY]
    MOV [_lineY1],AX
    MOV [_lineY2],AX
    CALL clipToWindow
loc_19E7:
    RET
loc_19E8:
    db 026h
    LODSB
    SUB AH,AH
    MOV DI,AX
    MOV BL,[DI + offset _objectPointZSlots]
    SUB BH,BH
    SHL BX,1
    MOV CX,[BX + offset _pointVertPoolOfZ]
    MOV BL,[DI + offset _objectPointYSlots]
    SUB BH,BH
    SHL BX,1
    MOV AX,[BX + offset _pointVertPoolOfY]
    MOV [_savedPrimVtxScale],AX
    MOV BL,[DI + offset _objectPointXSlots]
    SUB BH,BH
    SHL BX,1
    MOV BX,[BX + offset _pointVertPoolOfX]
    PUSH SI
    MOV AX,[_savedPrimVtxScale]
    IMUL WORD PTR [modelViewMatrix+12]
    MOV DI,DX
    MOV SI,AX
    MOV AX,[modelViewMatrix+6]
    IMUL CX
    ADD SI,AX
    ADC DI,DX
    MOV AX,[modelViewMatrix]
    IMUL BX
    ADD SI,AX
    ADC DI,DX
    SHL SI,1
    RCL DI,1
    ADD SI,[_objCamXLo]
    ADC DI,[_objCamXHi]
    MOV [vtxCamX],SI
    MOV [vtxCamX+2],DI
    MOV AX,[_savedPrimVtxScale]
    IMUL WORD PTR [modelViewMatrix+14]
    MOV DI,DX
    MOV SI,AX
    MOV AX,[modelViewMatrix+8]
    IMUL CX
    ADD SI,AX
    ADC DI,DX
    MOV AX,[modelViewMatrix+2]
    IMUL BX
    ADD SI,AX
    ADC DI,DX
    SHL SI,1
    RCL DI,1
    ADD SI,[_camTransXLo]
    ADC DI,[_camTransXHi]
    MOV [vtxCamY],SI
    MOV [vtxCamY+2],DI
    MOV AX,[_savedPrimVtxScale]
    IMUL WORD PTR [modelViewMatrix+16]
    MOV DI,DX
    MOV SI,AX
    MOV AX,[modelViewMatrix+10]
    IMUL CX
    ADD SI,AX
    ADC DI,DX
    MOV AX,[modelViewMatrix+4]
    IMUL BX
    ADD SI,AX
    ADC DI,DX
    SHL SI,1
    RCL DI,1
    ADD SI,[_camTransYLo]
    ADC DI,[_camTransYHi]
    MOV [vtxDepth],SI
    MOV [vtxDepth+2],DI
    MOV BX,8h
    CMP DI,1388h
    JG short loc_1ABC
    DEC BX
    CMP DI,9C4h
    JG short loc_1ABC
    MOV BX,0Fh
loc_1ABC:
    MOV AH,[BX+offset _colorLut]
    call far ptr _gfx_setDrawColor
    SUB BX,BX
    CALL projectVertexToScreen
    MOV AX,[vtxScreenX]
    MOV [_lineX1],AX
    MOV [_lineX2],AX
    MOV AX,[vtxScreenY]
    MOV [_lineY1],AX
    MOV [_lineY2],AX
    CALL clipToWindow
    POP SI
    MOV ES,[_modelStreamPtr+2]
    DEC BYTE PTR [_edgeRunCount]
    JZ short loc_1AED
    JMP near ptr loc_19E8
loc_1AED:
    CALL restoreDivZeroVector
    RET
loc_1AF1:
    JMP near ptr loc_19E8
drawModelDots:
    CALL installDivZeroHandler
    ADD SI,BYTE PTR +0x2
    db 026h
    LODSB
    MOV [_edgeRunCount],AL
    CMP BYTE PTR [_skipSharedVertices],0h
    JNZ short loc_1AF1
loc_1B06:
    db 026h
    LODSB
    SUB AH,AH
    SHL AX,1
    SHL AX,1
    MOV DI,AX
    MOV AX,[DI+offset DGROUP:sharedVtxDepth]
    ADD AX,[_camTransYLo]
    MOV [vtxDepth],AX
    MOV AX,[DI+offset DGROUP:sharedVtxDepth+2]
    ADC AX,[_camTransYHi]
    CMP AX,word ptr 1
    JL short loc_1B95
    MOV [vtxDepth+2],AX
    MOV DX,AX
    MOV AX,[DI+offset DGROUP:sharedVtxX]
    ADD AX,[_objCamXLo]
    MOV [vtxCamX],AX
    MOV AX,[DI+offset DGROUP:sharedVtxX+2]
    ADC AX,[_objCamXHi]
    MOV [vtxCamX+2],AX
    MOV AX,[DI+offset DGROUP:sharedVtxY]
    ADD AX,[_camTransXLo]
    MOV [vtxCamY],AX
    MOV AX,[DI+offset DGROUP:sharedVtxY+2]
    ADC AX,[_camTransXHi]
    MOV [vtxCamY+2],AX
    MOV BX,8h
    CMP DX,1388h
    JG short loc_1B6C
    DEC BX
    CMP DX,9C4h
    JG short loc_1B6C
    MOV BX,0Fh
loc_1B6C:
    MOV AH,[BX+offset _colorLut]
    call far ptr _gfx_setDrawColor
    PUSH SI
    SUB BX,BX
    CALL projectVertexToScreen
    MOV AX,[vtxScreenX]
    MOV [_lineX1],AX
    MOV [_lineX2],AX
    MOV AX,[vtxScreenY]
    MOV [_lineY1],AX
    MOV [_lineY2],AX
    CALL clipToWindow
    POP SI
    MOV ES,[_modelStreamPtr+2]
loc_1B95:
    DEC BYTE PTR [_edgeRunCount]
    JZ short loc_1B9E
    JMP near ptr loc_1B06
loc_1B9E:
    CALL restoreDivZeroVector
    RET
testVisibilityMask proc near
    CMP BYTE PTR [_modelWidePlaneMasks],0h
    JNZ short loc_1BB0
    db 026h
    LODSW
    AND AX,[_visiblePlanesLo]
    RET
loc_1BB0:
    db 026h
    LODSW
    MOV DX,[ES:SI]
    ADD SI,BYTE PTR +0x2
    AND AX,[_visiblePlanesLo]
    AND DX,[_visiblePlanesHi]
    OR AX,DX
    RET
testVisibilityMask endp

seg001 ends

_buildInverseRotationMatrix equ buildInverseRotationMatrix
_buildRotationMatrix equ buildRotationMatrix
_buildRotationMatrixFar equ buildRotationMatrixFar
_cutAtNearPlane equ cutAtNearPlane
_drawModelDisplayList equ drawModelDisplayList
_drawPrimitiveEdges equ drawPrimitiveEdges
_multiplyMatrix3x3 equ multiplyMatrix3x3
_multiplyMatrix3x3Far equ multiplyMatrix3x3Far
_projectModelEdges equ projectModelEdges
_projectModelEdgesFar equ projectModelEdgesFar
_renderPrimitiveCommand equ renderPrimitiveCommand
_drawDisplayList equ drawDisplayList
_testVisibilityMask equ testVisibilityMask
_rotateSharedVertices equ rotateSharedVertices
_rotateSharedVerticesFar equ rotateSharedVerticesFar
_transformVertices equ transformVertices
_transposeOrientationMatrix equ transposeOrientationMatrix

end
