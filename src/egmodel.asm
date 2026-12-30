; egmodel.asm - rotates, projects and draws the models of the 3D view
;
; A model has these parts, one after the other:
;   planes        the planes of its faces, see findVisiblePlanes in egscene.asm
;   vertices      see transformVertices
;   edges         pairs of vertices, see projectModelEdges
;   display list  the faces and lines to draw, see drawDisplayList
;
; Vertices, edges and lines start with a mask, with a bit for each plane that they
; belong to. When all of those planes face away from the viewer, they are skipped.
;
; A position in a model is x, y and z, with z for the height. In camera space X is
; to the right, Y is up, and depth is ahead. Those have 32 bits, 16 of them below
; the point.
;
; Sines, cosines and the entries of matrices have 15 bits below the point. After an
; IMUL with one of those, a shift of DX:AX to the left puts the whole part of the
; product in DX.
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
PUBLIC addEdgeToSpans
PUBLIC multiplyMatrix3x3
PUBLIC multiplyMatrix3x3Far
PUBLIC projectModelEdges
PUBLIC projectModelEdgesFar
PUBLIC drawPrimitive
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
PUBLIC _addEdgeToSpans
PUBLIC _multiplyMatrix3x3
PUBLIC _multiplyMatrix3x3Far
PUBLIC _projectModelEdges
PUBLIC _projectModelEdgesFar
PUBLIC _drawPrimitive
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
PUBLIC _objCamYLo
PUBLIC _objCamYHi
PUBLIC _objCamDepthLo
PUBLIC _objCamDepthHi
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
PUBLIC _toViewerX
PUBLIC _toViewerZ
PUBLIC _toViewerY
PUBLIC _savedToViewerY
PUBLIC _insideObjectCount
PUBLIC _skipSharedVertices
PUBLIC _vtxLoopEnd
PUBLIC vtxModelY
PUBLIC planeBits
PUBLIC primListCount
PUBLIC planeOrder
PUBLIC planeHidden
PUBLIC _nodeOffsets
PUBLIC _nodeCounts
PUBLIC _nodePrimitives
PUBLIC _nodePrimCount
PUBLIC _faceEdgeCount
PUBLIC _cutEdgeCount
PUBLIC closingX1Lo
PUBLIC closingX1Hi
PUBLIC closingY1Lo
PUBLIC closingY1Hi
PUBLIC closingX2Lo
PUBLIC closingX2Hi
PUBLIC closingY2Lo
PUBLIC closingY2Hi
PUBLIC _closingFlags
PUBLIC _dotCount
PUBLIC _dotModelY

.DATA

_modelStreamPtr dw 2 dup(0) ; far pointer
_objRelX dw 0
_objRelY dw 0
_objTransform dw 4 dup(0)
; decodePic uses the memory from here on for its dictionary, 6144 bytes
_vtxScratch label word
_objCamXLo dw 0
_objCamXHi dw 0
_objCamYLo dw 0
_objCamYHi dw 0
_objCamDepthLo dw 0
_objCamDepthHi dw 0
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
; The vertices of the model: their place in camera space and on the screen, with one
; entry of 32 bits for each. The last one, NEAR_CUT_VTX, is for cutAtNearPlane.
vtxCamX dw 242 dup(0)
vtxCamY dw 242 dup(0)
vtxDepth dw 242 dup(0)
vtxScreenX dw 242 dup(0)
vtxScreenY dw 242 dup(0)
; Vertices shared by the models of the region, rotated but not moved
sharedVtxX dw 300 dup(0)
sharedVtxY dw 300 dup(0)
sharedVtxDepth dw 300 dup(0)
; The view matrix times each value in the tables of coordinates that those use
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
; The position of the viewer from the object, turned to how the model is stored
_toViewerX dw 0
_toViewerZ dw 0
_toViewerY dw 0
_savedToViewerY dw 0
_insideObjectCount dw 0
_skipSharedVertices db 0
_vtxLoopEnd dw 0
vtxModelY dw 0 ; y of the vertex being transformed
    db 0 ; not used
; The bit of a plane in visiblePlanesLo or visiblePlanesHi
planeBits dw 1, 2, 4, 8, 10h, 20h, 40h, 80h
    dw 100h, 200h, 400h, 800h, 1000h, 2000h, 4000h, 8000h
primListCount db 0
planeOrder db 65 dup(0) ; the planes from back to front, see sortModelPlanes
planeHidden db 32 dup(0) ; 0 for each plane that faces the viewer, 0FFh for the others
; The parts of the tree in a display list
_nodeOffsets dw 0
_nodeCounts dw 0
_nodePrimitives dw 0
_nodePrimCount db 0 ; left to draw for this plane
_faceEdgeCount db 0 ; left to do for this face
_cutEdgeCount db 0 ; how many of them are cut at the near plane
; An edge between the places where two others are cut, like those in scratchBuf
closingX1Lo dw 0
closingX1Hi dw 0
closingY1Lo dw 0
closingY1Hi dw 0
closingX2Lo dw 0
closingX2Hi dw 0
closingY2Lo dw 0
closingY2Hi dw 0
    db 8 dup(0) ; not used
_closingFlags db 0
_dotCount db 0
_dotModelY dw 0

; An edge in scratchBuf, see EDGE_X1 in egclip.asm
EDGE_X1 equ 0
EDGE_Y1 equ 4
EDGE_OUTSIDE_Y1 equ 6
EDGE_X2 equ 8
EDGE_Y2 equ 0Ch
EDGE_OUTSIDE_Y2 equ 0Eh
EDGE_CUT_X equ 10h ; with EDGE_NEAR_CUT, where on the screen that is, in 32 bits
EDGE_CUT_Y equ 14h
EDGE_FLAGS equ 18h
EDGE_SIZE equ 1Ah

EDGE_HIDDEN equ 80h ; no part is inside the window
EDGE_NEAR_CUT equ 40h ; one end is behind the viewer
EDGE_SIDE1 equ 20h ; the first end was clipped to another row
EDGE_SIDE2 equ 10h ; the second end was

NEAR_CUT_VTX equ 120 * 4
SHARED_VERTICES equ 80h ; in the number of vertices of a model
DISPLAY_TREE equ 0FFh ; instead of the number of primitives
PRIM_FACE equ 1 ; in the lowest two bits of a primitive
NO_COLOR equ 0FFh ; of a face that isn't drawn

; Points of a point cloud get darker with the distance
DOT_FAR equ 5000
DOT_MIDDLE equ 2500
COLOR_GRAY equ 7
COLOR_DARKGRAY equ 8
COLOR_WHITE equ 15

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

; void far rotateSharedVerticesFar(void)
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

; transformVertices with modelStreamPtr. Not used.
transformVerticesThunk proc near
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
transformVerticesThunk endp

; Rotate the vertices that the models of the region share. Once per frame, so that
; for each object only its position has to be added.
;
; The coordinates of the vertices are numbers of entries in three small tables. So
; this first multiplies each entry by its three entries of the matrix. After that,
; a vertex takes 6 additions, and not 9 multiplications.
;
; In:   viewRotMatrix, sharedVertexCount and the tables
; Out:  sharedVtxX, sharedVtxY, sharedVtxDepth
; Uses: all registers
rotateSharedVertices proc near
    CMP WORD PTR [_sharedVertexCount],0
    JNZ short multiplyTables
    RET

multiplyTables:
    MOV BX,[_coordCountX]
    DEC BX
    SHL BX,1
    MOV DI,BX
    SHL DI,1
multiplyX:
    MOV CX,[BX+offset _pointVertPoolOfX]
    MOV AX,[_viewRotMatrix]
    IMUL WORD PTR CX
    SHL AX,1
    RCL DX,1
    MOV [DI+offset DGROUP:alongXx],AX
    MOV [DI+offset DGROUP:alongXx+2],DX
    MOV AX,[_viewRotMatrix+2]
    IMUL WORD PTR CX
    SHL AX,1
    RCL DX,1
    MOV [DI+offset DGROUP:alongXy],AX
    MOV [DI+offset DGROUP:alongXy+2],DX
    MOV AX,[_viewRotMatrix+4]
    IMUL WORD PTR CX
    SHL AX,1
    RCL DX,1
    MOV [DI+offset DGROUP:alongXdepth],AX
    MOV [DI+offset DGROUP:alongXdepth+2],DX
    SUB DI,4
    SUB BX,2
    JNS short multiplyX

    MOV BX,[_coordCountZ]
    DEC BX
    SHL BX,1
    MOV DI,BX
    SHL DI,1
multiplyZ:
    MOV CX,[BX+offset _pointVertPoolOfZ]
    MOV AX,[_viewRotMatrix+6]
    IMUL WORD PTR CX
    SHL AX,1
    RCL DX,1
    MOV [DI+offset DGROUP:alongZx],AX
    MOV [DI+offset DGROUP:alongZx+2],DX
    MOV AX,[_viewRotMatrix+8]
    IMUL WORD PTR CX
    SHL AX,1
    RCL DX,1
    MOV [DI+offset DGROUP:alongZy],AX
    MOV [DI+offset DGROUP:alongZy+2],DX
    MOV AX,[_viewRotMatrix+10]
    IMUL WORD PTR CX
    SHL AX,1
    RCL DX,1
    MOV [DI+offset DGROUP:alongZdepth],AX
    MOV [DI+offset DGROUP:alongZdepth+2],DX
    SUB DI,4
    SUB BX,2
    JNS short multiplyZ

    MOV BX,[_coordCountY]
    DEC BX
    SHL BX,1
    MOV DI,BX
    SHL DI,1
multiplyY:
    MOV CX,[BX+offset _pointVertPoolOfY]
    MOV AX,[_viewRotMatrix+12]
    IMUL WORD PTR CX
    SHL AX,1
    RCL DX,1
    MOV [DI+offset DGROUP:alongYx],AX
    MOV [DI+offset DGROUP:alongYx+2],DX
    MOV AX,[_viewRotMatrix+14]
    IMUL WORD PTR CX
    SHL AX,1
    RCL DX,1
    MOV [DI+offset DGROUP:alongYy],AX
    MOV [DI+offset DGROUP:alongYy+2],DX
    MOV AX,[_viewRotMatrix+16]
    IMUL WORD PTR CX
    SHL AX,1
    RCL DX,1
    MOV [DI+offset DGROUP:alongYdepth],AX
    MOV [DI+offset DGROUP:alongYdepth+2],DX
    SUB DI,4
    SUB BX,2
    JNS short multiplyY

; Add up the three parts of each vertex, from the last to the first
    MOV SI,[_sharedVertexCount]
    DEC SI
nextSharedVertex:
    MOV BX,[SI+offset _objectPointXSlots]
    AND BX,0FFh
    SHL BX,1
    SHL BX,1
    MOV DI,[SI+offset _objectPointYSlots]
    AND DI,0FFh
    SHL DI,1
    SHL DI,1
    MOV BP,[SI+offset _objectPointZSlots]
    AND BP,0FFh
    SHL BP,1
    SHL BP,1

; An LES loads 32 bits at once, with the high word in ES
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
    JS short sharedVerticesDone
    JMP near ptr nextSharedVertex
sharedVerticesDone:
    RET
rotateSharedVertices endp

; The part of transformVertices for shared vertices with skipSharedVertices, when
; they haven't been rotated yet: get their coordinates from the tables.
transformPoolVertices:
    MOV BL,AL
    AND BX,7Fh
    SHL BX,1
    SHL BX,1
    MOV [_vtxLoopEnd],BX
    MOV BX,-4
nextPoolVertex:
    ADD BX,4
    CMP BX,[_vtxLoopEnd]
    JL short readPoolVertex
    RET
readPoolVertex:
    CALL testVisibilityMask
    INC SI
    OR AX,AX
    JZ short nextPoolVertex
    MOV BP,[ES:SI-1h]
    AND BP,0FFh
    MOV AL,[BP+offset _objectPointZSlots]
    SUB AH,AH
    SHL AX,1
    MOV BP,AX
    MOV CX,[BP+offset _pointVertPoolOfZ]
    MOV BP,[ES:SI-1h]
    AND BP,0FFh
    MOV AL,[BP+offset _objectPointYSlots]
    SUB AH,AH
    SHL AX,1
    MOV BP,AX
    MOV AX,[BP+offset _pointVertPoolOfY]
    MOV [vtxModelY],AX
    MOV BP,[ES:SI-1h]
    AND BP,0FFh
    MOV AL,[BP+offset _objectPointXSlots]
    SUB AH,AH
    SHL AX,1
    MOV BP,AX
    MOV BP,[BP+offset _pointVertPoolOfX]

    PUSH SI
    MOV AX,[vtxModelY]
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

    MOV AX,[vtxModelY]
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
    ADD SI,[_objCamYLo]
    ADC DI,[_objCamYHi]
    MOV [BX+offset DGROUP:vtxCamY],SI
    MOV [BX+offset DGROUP:vtxCamY+2],DI

    MOV AX,[vtxModelY]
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
    ADD SI,[_objCamDepthLo]
    ADC DI,[_objCamDepthHi]
    MOV [BX+offset DGROUP:vtxDepth],SI
    MOV [BX+offset DGROUP:vtxDepth+2],DI
    CALL projectVertexToScreen
    POP SI
    JMP near ptr nextPoolVertex

jumpPoolVertices:
    JMP near ptr transformPoolVertices

; The part of transformVertices for shared vertices: add the position of the object
; to what rotateSharedVertices has made of them. CX is the number that is left.
transformSharedVertices:
    CMP BYTE PTR [_skipSharedVertices],0h
    JNZ short jumpPoolVertices
    MOV CL,AL
    AND CX,7Fh
    SUB BX,BX
nextSharedRef:
    CALL testVisibilityMask
    JNZ short projectSharedRef
    INC SI
    ADD BX,4
    LOOP short nextSharedRef
    RET
projectSharedRef:
    LODS BYTE PTR ES:[SI]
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
    MOV AX,[_objCamYLo]
    ADD AX,[DI+offset DGROUP:sharedVtxY]
    MOV [BX+offset DGROUP:vtxCamY],AX
    MOV AX,[_objCamYHi]
    ADC AX,[DI+offset DGROUP:sharedVtxY+2]
    MOV [BX+offset DGROUP:vtxCamY+2],AX
    MOV AX,[_objCamDepthLo]
    ADD AX,[DI+offset DGROUP:sharedVtxDepth]
    MOV [BX+offset DGROUP:vtxDepth],AX
    MOV AX,[_objCamDepthHi]
    ADC AX,[DI+offset DGROUP:sharedVtxDepth+2]
    MOV [BX+offset DGROUP:vtxDepth+2],AX
    PUSH CX
    PUSH SI
    CALL projectVertexToScreen
    POP SI
    POP CX
    ADD BX,4
    LOOP short nextSharedRef
    RET

; Read the vertices of a model, and project the ones that are visible.
;
; In:   ES:SI   the number of vertices. Then for each one a mask, and its x, y and z.
;               Or, if SHARED_VERTICES is added to the number, a mask and a byte
;               with the number of a shared vertex.
;       modelViewMatrix, objCamX, objCamY, objCamDepth
; Out:  ES:SI   the byte after the vertices
;       vtxCamX, vtxCamY, vtxDepth, vtxScreenX, vtxScreenY
; Uses: AX BX CX DX BP DI
;
; BX is the number of the vertex * 4. The vertex is rotated and then moved, with
; x, y and z in BP, vtxModelY and CX:
;   camera X = matrix[0] * x + matrix[3] * z + matrix[6] * y + objCamX
;   camera Y = matrix[1] * x + matrix[4] * z + matrix[7] * y + objCamY
;   depth    = matrix[2] * x + matrix[5] * z + matrix[8] * y + objCamDepth
transformVertices proc near
    LODS BYTE PTR ES:[SI]
    TEST AL,SHARED_VERTICES
    JNZ short transformSharedVertices
    TEST AL,7Fh
    JZ short verticesDone
    MOV BL,AL
    AND BX,7Fh
    SHL BX,1
    SHL BX,1
    MOV [_vtxLoopEnd],BX
    MOV BX,-4
nextVertex:
    ADD BX,4
    CMP BX,[_vtxLoopEnd]
    JL short readVertex
verticesDone:
    RET
readVertex:
    CALL testVisibilityMask
    ADD SI,6
    OR AX,AX
    JZ short nextVertex
    MOV BP,[ES:SI-6h]
    MOV CX,[ES:SI-2h]
    MOV AX,[ES:SI-4h]
    MOV [vtxModelY],AX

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

    MOV AX,[vtxModelY]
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
    ADD SI,[_objCamYLo]
    ADC DI,[_objCamYHi]
    MOV [BX+offset DGROUP:vtxCamY],SI
    MOV [BX+offset DGROUP:vtxCamY+2],DI

    MOV AX,[vtxModelY]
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
    ADD SI,[_objCamDepthLo]
    ADC DI,[_objCamDepthHi]
    MOV [BX+offset DGROUP:vtxDepth],SI
    MOV [BX+offset DGROUP:vtxDepth+2],DI
    CALL projectVertexToScreen
    POP SI
    JMP near ptr nextVertex
transformVertices endp

    db 0                        ; padding

; void far projectModelEdgesFar(void)
; projectModelEdges with modelStreamPtr
projectModelEdgesFar proc far
    PUSH BP
    PUSH SI
    PUSH DI
    LES SI,DWORD PTR [_modelStreamPtr]
    CALL projectModelEdges
    MOV [_modelStreamPtr],SI
    POP DI
    POP SI
    POP BP
    RETF
projectModelEdgesFar endp

; Read the edges of a model, and clip the ones that are visible to the window.
;
; In:   ES:SI   the number of edges. Then for each one a mask, and two bytes with
;               the numbers of its vertices.
;       vtxScreenX, vtxScreenY, vtxDepth
; Out:  ES:SI   the byte after the edges
;       scratchBuf  an edge for each, see EDGE_X1
; Uses: AX BX CX DX BP DI
projectModelEdges proc near
    SUB AH,AH
    LODS BYTE PTR ES:[SI]
    OR AX,AX
    JZ short edgesDone
    MOV CX,AX
    SUB DI,DI
    ADD DI, offset DGROUP:_scratchBuf
nextEdge:
    CALL testVisibilityMask
    JNZ short readEdge
    ADD SI,2
    ADD DI,EDGE_SIZE
    LOOP short nextEdge
edgesDone:
    RET

; BX and BP are the vertices * 4
readEdge:
    SUB AH,AH
    LODS BYTE PTR ES:[SI]
    MOV BX,AX
    SHL BX,1
    SHL BX,1
    LODS BYTE PTR ES:[SI]
    MOV BP,AX
    SHL BP,1
    SHL BP,1
    MOV BYTE PTR [DI+EDGE_FLAGS],0h

; A vertex with a depth below 1 is behind the viewer, and has no place on the screen
    CMP WORD PTR [BX+offset DGROUP:vtxDepth+2],1
    JL short firstBehind
    CMP WORD PTR [BP+offset DGROUP:vtxDepth+2],1
    JL short secondBehind
    MOV AX,[BX+offset DGROUP:vtxScreenX]
    MOV [DI+EDGE_X1],AX
    MOV AX,[BX+offset DGROUP:vtxScreenX+2h]
    MOV [DI+EDGE_X1+2],AX
    MOV AX,[BX+offset DGROUP:vtxScreenY]
    MOV [DI+EDGE_Y1],AX
    MOV AX,[BX+offset DGROUP:vtxScreenY+2h]
    MOV [DI+EDGE_Y1+2],AX
    JMP short setSecondEnd
    NOP
secondBehind:
    XCHG BP,BX
    CALL cutAtNearPlane
    JMP short setSecondEnd
    NOP
firstBehind:
    CMP WORD PTR [BP+offset DGROUP:vtxDepth+2],1
    JNL short cutFirst
    OR BYTE PTR [DI+EDGE_FLAGS],EDGE_HIDDEN
    JMP short edgeDone
    NOP
cutFirst:
    CALL cutAtNearPlane

setSecondEnd:
    MOV AX,[BP+offset DGROUP:vtxScreenX]
    MOV [DI+EDGE_X2],AX
    MOV AX,[BP+offset DGROUP:vtxScreenX+2h]
    MOV [DI+EDGE_X2+2],AX
    MOV AX,[BP+offset DGROUP:vtxScreenY]
    MOV [DI+EDGE_Y2],AX
    MOV AX,[BP+offset DGROUP:vtxScreenY+2h]
    MOV [DI+EDGE_Y2+2],AX
    PUSH CX
    PUSH SI
    CALL clipLineSegment
    MOV ES,[_modelStreamPtr+2]
    POP SI
    POP CX
edgeDone:
    ADD DI,EDGE_SIZE
    DEC CX
    JZ short allEdgesDone
    JMP near ptr nextEdge
allEdgesDone:
    RET
projectModelEdges endp

; Cut an edge where it goes behind the viewer, at a depth of 1.
;
; In:   BX      the vertex that is behind, * 4
;       BP      the one that is in front, * 4
;       DI      the edge
; Out:  its first end is at the cut, and EDGE_CUT_X and EDGE_CUT_Y are too
; Uses: AX DX
cutAtNearPlane proc near
    PUSH ES
    PUSH CX
    PUSH SI
    PUSH DI

; CX = (front depth - 1) / (front depth - behind depth), as a fraction. This is how
; far the cut is on the way from the front to behind.
    MOV AX,[BP+offset DGROUP:vtxDepth]
    MOV DX,[BP+offset DGROUP:vtxDepth+2]
    MOV CX,DX
    SUB CX,[BX+offset DGROUP:vtxDepth+2]
    DEC DX
    DIV CX
    SHR AX,1
    MOV CX,AX

; X and Y of the cut = front - (front - behind) * CX
    MOV DX,[BP+offset DGROUP:vtxCamX]
    MOV AX,[BP+offset DGROUP:vtxCamX+2]
    MOV SI,DX
    MOV DI,AX
    SUB DX,[BX+offset DGROUP:vtxCamX]
    SBB AX,[BX+offset DGROUP:vtxCamX+2]
    SHL DX,1                    ; round
    ADC AX,word ptr 0
    IMUL CX
    SHL AX,1
    RCL DX,1
    SUB SI,AX
    SBB DI,DX
    MOV [vtxCamX+NEAR_CUT_VTX],SI
    MOV [vtxCamX+NEAR_CUT_VTX+2],DI

    MOV DX,[BP+offset DGROUP:vtxCamY]
    MOV AX,[BP+offset DGROUP:vtxCamY+2]
    MOV SI,DX
    MOV DI,AX
    SUB DX,[BX+offset DGROUP:vtxCamY]
    SBB AX,[BX+offset DGROUP:vtxCamY+2]
    SHL DX,1
    ADC AX,word ptr 0
    IMUL CX
    SHL AX,1
    RCL DX,1
    SUB SI,AX
    SBB DI,DX
    MOV [vtxCamY+NEAR_CUT_VTX],SI
    MOV [vtxCamY+NEAR_CUT_VTX+2],DI
    MOV WORD PTR [vtxDepth+NEAR_CUT_VTX],0h
    MOV WORD PTR [vtxDepth+NEAR_CUT_VTX+2],1h

    PUSH BX
    MOV BX,NEAR_CUT_VTX
    CALL projectVertexToScreen
    POP BX
    POP DI
    LES AX,DWORD PTR [vtxScreenX+NEAR_CUT_VTX]
    MOV [DI+EDGE_X1],AX
    MOV [DI+EDGE_X1+2],ES
    MOV [DI+EDGE_CUT_X],AX
    MOV [DI+EDGE_CUT_X+2],ES
    LES AX,DWORD PTR [vtxScreenY+NEAR_CUT_VTX]
    MOV [DI+EDGE_Y1],AX
    MOV [DI+EDGE_Y1+2],ES
    MOV [DI+EDGE_CUT_Y],AX
    MOV [DI+EDGE_CUT_Y+2],ES
    OR WORD PTR [DI+EDGE_FLAGS],EDGE_NEAR_CUT
    POP SI
    POP CX
    POP ES
    RET
cutAtNearPlane endp

    db 0                        ; padding

; void far buildRotationMatrixFar(int *matrix, int yaw, int pitch, int roll)
buildRotationMatrixFar proc far
    PUSH BP
    MOV BP,SP
    PUSH SI
    PUSH DI
    MOV DI,[BP+6h]
    MOV CX,[BP+8]
    MOV SI,[BP+0Ah]
    MOV BP,[BP+0Ch]
    CALL buildRotationMatrix
    POP DI
    POP SI
    POP BP
    RETF
buildRotationMatrixFar endp

; Set objRotMatrix to the rotation of the object. Not used.
buildObjRotMatrixThunk proc near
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
buildObjRotMatrixThunk endp

; Make the matrix that turns the world to how the viewer sees it: first by the yaw,
; then the pitch, and then the roll.
;
; In:   DI      the matrix
;       CX SI BP  yaw, pitch and roll
; Out:  the matrix, and the rot* variables
; Uses: AX BX CX DX BP SI
;
; With s and c for sine and cosine, and y, p and r for yaw, pitch and roll:
;    sp*sr*sy + cy*cr    sp*cr*sy - cy*sr    sy*cp
;    sr*cp               cr*cp               -sp
;    sp*sr*cy - sy*cr    sp*cr*cy + sy*sr    cy*cp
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

; SI = sp*sr and BP = sp*cr, which are used twice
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
    MOV [DI+8],DX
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

; The same for an object, to turn it to its place in the world. That takes the same
; three turns in the opposite order: roll, pitch and then yaw.
;
;    cy*cr - sp*sr*sy    -sr*cp              sp*sr*cy + sy*cr
;    sp*cr*sy + cy*sr    cr*cp               sy*sr - sp*cr*cy
;    -sy*cp              sp                  cy*cp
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
    MOV [DI+8],DX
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

; Swap the rows and columns of objRotMatrix, so that it turns the other way.
; Uses AX and BX.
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

; void far multiplyMatrix3x3Far(int *a, int *b, int *result)
multiplyMatrix3x3Far proc far
    PUSH BP
    MOV BP,SP
    PUSH SI
    PUSH DI
    MOV BX,[BP+6h]
    MOV SI,[BP+8]
    MOV DI,[BP+0Ah]
    CALL multiplyMatrix3x3
    POP DI
    POP SI
    POP BP
    RETF
multiplyMatrix3x3Far endp

; Multiply two matrices: the result turns like the first one, and then the second.
;
; In:   BX SI   the matrices
;       DI      where to put the result
; Uses: AX CX DX BP
;
; BUGFIX: an entry that rounds to just past 1.0 or -1.0 wraps around to the opposite sign, which flips
; that axis. The sums should be limited to +/-7FFFh.
multiplyMatrix3x3 proc near
; result[0] = a[0] * b[0] + a[1] * b[3] + a[2] * b[6]
    MOV AX,[BX]
    IMUL WORD PTR [SI]
    SHL AX,1
    RCL DX,1
    MOV BP,AX
    MOV CX,DX
    MOV AX,[BX+2]
    IMUL WORD PTR [SI+6]
    SHL AX,1
    RCL DX,1
    ADD BP,AX
    ADC CX,DX
    MOV AX,[BX+4]
    IMUL WORD PTR [SI+0Ch]
    SHL AX,1
    RCL DX,1
    ADD BP,AX
    ADC CX,DX
    MOV [DI],CX

; result[1] = a[0] * b[1] + a[1] * b[4] + a[2] * b[7]
    MOV AX,[BX]
    IMUL WORD PTR [SI+2]
    SHL AX,1
    RCL DX,1
    MOV BP,AX
    MOV CX,DX
    MOV AX,[BX+2]
    IMUL WORD PTR [SI+8]
    SHL AX,1
    RCL DX,1
    ADD BP,AX
    ADC CX,DX
    MOV AX,[BX+4]
    IMUL WORD PTR [SI+0Eh]
    SHL AX,1
    RCL DX,1
    ADD BP,AX
    ADC CX,DX
    MOV [DI+2],CX

; result[2] = a[0] * b[2] + a[1] * b[5] + a[2] * b[8]
    MOV AX,[BX]
    IMUL WORD PTR [SI+4]
    SHL AX,1
    RCL DX,1
    MOV BP,AX
    MOV CX,DX
    MOV AX,[BX+2]
    IMUL WORD PTR [SI+0Ah]
    SHL AX,1
    RCL DX,1
    ADD BP,AX
    ADC CX,DX
    MOV AX,[BX+4]
    IMUL WORD PTR [SI+10h]
    SHL AX,1
    RCL DX,1
    ADD BP,AX
    ADC CX,DX
    MOV [DI+4],CX

; result[3] = a[3] * b[0] + a[4] * b[3] + a[5] * b[6]
    MOV AX,[BX+6]
    IMUL WORD PTR [SI]
    SHL AX,1
    RCL DX,1
    MOV BP,AX
    MOV CX,DX
    MOV AX,[BX+8]
    IMUL WORD PTR [SI+6]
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
    MOV [DI+6],CX

; result[4] = a[3] * b[1] + a[4] * b[4] + a[5] * b[7]
    MOV AX,[BX+6]
    IMUL WORD PTR [SI+2]
    SHL AX,1
    RCL DX,1
    MOV BP,AX
    MOV CX,DX
    MOV AX,[BX+8]
    IMUL WORD PTR [SI+8]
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
    MOV [DI+8],CX

; result[5] = a[3] * b[2] + a[4] * b[5] + a[5] * b[8]
    MOV AX,[BX+6]
    IMUL WORD PTR [SI+4]
    SHL AX,1
    RCL DX,1
    MOV BP,AX
    MOV CX,DX
    MOV AX,[BX+8]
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

; result[6] = a[6] * b[0] + a[7] * b[3] + a[8] * b[6]
    MOV AX,[BX+0Ch]
    IMUL WORD PTR [SI]
    SHL AX,1
    RCL DX,1
    MOV BP,AX
    MOV CX,DX
    MOV AX,[BX+0Eh]
    IMUL WORD PTR [SI+6]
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

; result[7] = a[6] * b[1] + a[7] * b[4] + a[8] * b[7]
    MOV AX,[BX+0Ch]
    IMUL WORD PTR [SI+2]
    SHL AX,1
    RCL DX,1
    MOV BP,AX
    MOV CX,DX
    MOV AX,[BX+0Eh]
    IMUL WORD PTR [SI+8]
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

; result[8] = a[6] * b[2] + a[7] * b[5] + a[8] * b[8]
    MOV AX,[BX+0Ch]
    IMUL WORD PTR [SI+4]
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

; void far drawModelDisplayList(void)
; drawDisplayList with modelStreamPtr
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

; Draw the primitives of a model, its faces and lines, see drawPrimitive.
;
; In:   ES:SI   the display list, which is one of
;               - the number of primitives, and the primitives. That is for models
;                 where no face can cover another one that faces the viewer.
;               - DISPLAY_TREE, and a tree of the planes, see sortModelPlanes. Then a
;                 word for each plane with the offset of its primitives, a byte for
;                 each plane with the number of them, and the primitives.
; Uses: all registers
drawDisplayList proc near
    LODS BYTE PTR ES:[SI]
    OR AL,AL
    JZ short displayListDone
    CMP AL,DISPLAY_TREE
    JZ short drawTree
    MOV [primListCount],AL
nextPrimitive:
    CALL drawPrimitive
    DEC BYTE PTR [primListCount]
    JNZ short nextPrimitive
displayListDone:
    RET

; Make a byte for each plane from the bits, 0 for the visible ones
drawTree:
    MOV AX,[_visiblePlanesLo]
    MOV BP,[_visiblePlanesHi]
    MOV CX,[_modelPlaneCount]
    MOV DI,offset DGROUP:planeHidden
    MOV BX,DI
nextPlaneBit:
    SHR BP,1
    RCR AX,1
    MOV DL,0FFh
    ADC DL,0h
    MOV [DI],DL
    INC DI
    LOOP short nextPlaneBit
    MOV DI,offset DGROUP:planeOrder
    PUSH SI
    CALL sortModelPlanes
    POP SI

; The tables after the tree, which has a byte for the root and two for each plane
    MOV BX,[_modelPlaneCount]
    MOV AX,BX
    SHL AX,1
    ADD SI,AX
    INC SI
    MOV [_nodeOffsets],SI
    ADD SI,AX
    MOV [_nodeCounts],SI
    ADD SI,BX
    MOV [_nodePrimitives],SI

    MOV SI,offset DGROUP:planeOrder
    LODSB
nextNode:
    SUB AH,AH
    PUSH SI
    MOV DI,[_nodeCounts]
    ADD DI,AX
    MOV BL,[ES:DI]
    MOV [_nodePrimCount],BL
    MOV SI,[_nodeOffsets]
    SHL AX,1
    ADD SI,AX
    MOV SI,[ES:SI]
    ADD SI,[_nodePrimitives]
nextNodePrimitive:
    CALL drawPrimitive
    DEC BYTE PTR [_nodePrimCount]
    JNZ short nextNodePrimitive
    POP SI
    LODSB
    CMP AL,0FFh
    JNZ short nextNode
    RET
drawDisplayList endp

; Draw a face or a line of a model, if it is visible.
;
; In:   ES:SI   for a face: PRIM_FACE + 8 * the number of its plane, the number of
;               edges, the numbers of those edges, and the color or NO_COLOR.
;               For a line: any other byte, a mask, the number of its edge, and the
;               color.
; Out:  ES:SI   the byte after it
; Uses: AX BX CX DX BP DI
drawPrimitive proc near
    LODS BYTE PTR ES:[SI]
    MOV BL,AL
    AND AL,3h
    CMP AL,PRIM_FACE
    JZ short drawFace

    CALL testVisibilityMask
    JNZ short checkLineEdge
    ADD SI,2
    RET
checkLineEdge:
    LODS BYTE PTR ES:[SI]

; BX = the address of the edge. AL * EDGE_SIZE is added up from 2, 8 and 16 times AL.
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
    TEST BYTE PTR [BX+EDGE_FLAGS],EDGE_HIDDEN
    JZ short drawModelLine
    INC SI
    RET
drawModelLine:
    LODS BYTE PTR ES:[SI]
    SUB AH,AH
    MOV DI,AX
    MOV AH,[DI+offset _colorLut]
    ADD AH,[_objShade]
    call far ptr _gfx_setDrawColor
    MOV CX,[BX+EDGE_X2]
    MOV DX,[BX+EDGE_Y2]
    MOV AX,[BX+EDGE_X1]
    MOV BX,[BX+EDGE_Y1]
    PUSH SI
    call far ptr _gfx_drawLine
    POP SI
    RET

; Is the plane of the face visible? Bit 5 of CL is set for planes 16 to 31.
drawFace:
    LODS BYTE PTR ES:[SI]
    SHR BL,1
    SHR BL,1
    MOV CL,BL
    AND BX,1Eh
    MOV BX,[BX+offset DGROUP:planeBits]
    TEST CL,20h
    JNZ short checkHighPlane
    TEST [_visiblePlanesLo],BX
    JNZ short checkFaceColor
skipFace:
    SUB AH,AH
    ADD SI,AX
    INC SI
    RET
checkHighPlane:
    TEST [_visiblePlanesHi],BX
    JZ short skipFace

checkFaceColor:
    MOV [_faceEdgeCount],AL
    MOV BL,AL
    SUB BH,BH
    MOV BL,[ES:BX+SI]
    CMP BL,NO_COLOR
    JZ short skipFace
    CMP WORD PTR [_objColorBase],400h ; then only faces of color 1 are drawn
    JNZ short setFaceColor
    CMP BL,1h
    JNZ short skipFace
setFaceColor:
    MOV DI,BX
    MOV AH,[DI+offset _colorLut]
    ADD AH,[_objShade]
    call far ptr _gfx_setDrawColor
    CALL resetScanlineSpansImpl
    MOV ES,[_modelStreamPtr+2]
    MOV BYTE PTR [_cutEdgeCount],0h

; Add the edges to the spans. Of the ones that are cut at the near plane, keep the
; place of the cut in closing, the first as one end and the second as the other.
nextFaceEdge:
    LODS BYTE PTR ES:[SI]

; BX = the address of the edge. AL * EDGE_SIZE is added up from 2, 8 and 16 times AL.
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
    TEST BYTE PTR [BX+EDGE_FLAGS],EDGE_NEAR_CUT
    JZ short addFaceEdge
    MOV AX,[BX+EDGE_CUT_X]
    MOV DX,[BX+EDGE_CUT_X+2]
    MOV CX,[BX+EDGE_CUT_Y]
    MOV DI,[BX+EDGE_CUT_Y+2]
    CMP BYTE PTR [_cutEdgeCount],0h
    JNZ short secondCut
    MOV [closingX1Lo],AX
    MOV [closingX1Hi],DX
    MOV [closingY1Lo],CX
    MOV [closingY1Hi],DI
    JMP short countCut
    NOP
secondCut:
    MOV [closingX2Lo],AX
    MOV [closingX2Hi],DX
    MOV [closingY2Lo],CX
    MOV [closingY2Hi],DI
countCut:
    INC BYTE PTR [_cutEdgeCount]
addFaceEdge:
    PUSH SI
    CALL addEdgeToSpans
    POP SI
    DEC BYTE PTR [_faceEdgeCount]
    JNZ short nextFaceEdge

; A face that is partly behind the viewer is open there. Close it with an edge
; between the two cuts.
    INC SI
    PUSH SI
    CMP BYTE PTR [_cutEdgeCount],2h
    JL short fillFace
    MOV BYTE PTR [_closingFlags],0h
    MOV DI,offset DGROUP:closingX1Lo
    CALL clipLineSegment
    MOV ES,[_modelStreamPtr+2]
    MOV BX,DI
    CALL addEdgeToSpans
fillFace:
    MOV AX,[_dirtyRectMinY]
    MOV CX,[_dirtyRectMaxY]
    MOV BX,offset spanMinX
    call far ptr _gfx_dirtyRect
    POP SI
    RET
drawPrimitive endp

; Extend the spans with an edge, and with the sides of the window for the parts of
; it that were cut off.
;
; In:   BX      the edge
; Out:  ES      the segment of the model
; Uses: AX CX DX BP SI DI
addEdgeToSpans proc near
    TEST BYTE PTR [BX+EDGE_FLAGS],EDGE_HIDDEN
    JNZ short addFirstSide
    MOV AX,[BX+EDGE_X1]
    MOV [_lineX1],AX
    MOV AX,[BX+EDGE_Y1]
    MOV [_lineY1],AX
    MOV AX,[BX+EDGE_X2]
    MOV [_lineX2],AX
    MOV AX,[BX+EDGE_Y2]
    MOV [_lineY2],AX
    PUSH BX
    CALL rasterizeEdge
    POP BX
addFirstSide:
    TEST BYTE PTR [BX+EDGE_FLAGS],EDGE_SIDE1
    JZ short addSecondSide
    MOV SI,[BX+EDGE_X1]
    MOV DI,[BX+EDGE_Y1]
    MOV DX,[BX+EDGE_OUTSIDE_Y1]
    PUSH BX
    CALL clampScanlineSpan
    MOV ES,[_modelStreamPtr+2]
    POP BX
addSecondSide:
    TEST BYTE PTR [BX+EDGE_FLAGS],EDGE_SIDE2
    JZ short edgeAdded
    MOV SI,[BX+EDGE_X2]
    MOV DI,[BX+EDGE_Y2]
    MOV DX,[BX+EDGE_OUTSIDE_Y2]
    CALL clampScanlineSpan
    MOV ES,[_modelStreamPtr+2]
edgeAdded:
    RET
addEdgeToSpans endp

; Draw an object that is a single point.
;
; In:   ES:SI   the type of the model, and a byte with the color
;       objCamX, objCamY, objCamDepth
; Uses: all registers
drawModelDot:
    MOV AX,[_objCamDepthHi]
    CMP AX,word ptr 1
    JL short dotDone
    MOV [vtxDepth+2],AX
    MOV AX,[_objCamDepthLo]
    MOV [vtxDepth],AX
    MOV AX,[_objCamXLo]
    MOV [vtxCamX],AX
    MOV AX,[_objCamXHi]
    MOV [vtxCamX+2],AX
    MOV AX,[_objCamYLo]
    MOV [vtxCamY],AX
    MOV AX,[_objCamYHi]
    MOV [vtxCamY+2],AX
    INC SI
    LODS BYTE PTR ES:[SI]
    SUB AH,AH
    MOV DI,AX
    MOV AH,[DI+offset _colorLut]
    ADD AH,[_objShade]
    call far ptr _gfx_setDrawColor
    CALL installDivZeroHandler
    SUB BX,BX
    CALL projectVertexToScreen
    CALL restoreDivZeroVector

; Draw the point as a line to itself
    MOV AX,[vtxScreenX]
    MOV [_lineX1],AX
    MOV [_lineX2],AX
    MOV AX,[vtxScreenY]
    MOV [_lineY1],AX
    MOV [_lineY2],AX
    CALL clipToWindow
dotDone:
    RET

; The part of drawModelDots with skipSharedVertices, see transformPoolVertices
nextPoolDot:
    LODS BYTE PTR ES:[SI]
    SUB AH,AH
    MOV DI,AX
    MOV BL,[DI+offset _objectPointZSlots]
    SUB BH,BH
    SHL BX,1
    MOV CX,[BX+offset _pointVertPoolOfZ]
    MOV BL,[DI+offset _objectPointYSlots]
    SUB BH,BH
    SHL BX,1
    MOV AX,[BX+offset _pointVertPoolOfY]
    MOV [_dotModelY],AX
    MOV BL,[DI+offset _objectPointXSlots]
    SUB BH,BH
    SHL BX,1
    MOV BX,[BX+offset _pointVertPoolOfX]

    PUSH SI
    MOV AX,[_dotModelY]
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

    MOV AX,[_dotModelY]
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
    ADD SI,[_objCamYLo]
    ADC DI,[_objCamYHi]
    MOV [vtxCamY],SI
    MOV [vtxCamY+2],DI

    MOV AX,[_dotModelY]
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
    ADD SI,[_objCamDepthLo]
    ADC DI,[_objCamDepthHi]
    MOV [vtxDepth],SI
    MOV [vtxDepth+2],DI

    MOV BX,COLOR_DARKGRAY
    CMP DI,DOT_FAR
    JG short setPoolDotColor
    DEC BX                      ; COLOR_GRAY
    CMP DI,DOT_MIDDLE
    JG short setPoolDotColor
    MOV BX,COLOR_WHITE
setPoolDotColor:
    MOV AH,[BX+offset _colorLut]
    call far ptr _gfx_setDrawColor
    SUB BX,BX
    CALL projectVertexToScreen

; Draw the point as a line to itself
    MOV AX,[vtxScreenX]
    MOV [_lineX1],AX
    MOV [_lineX2],AX
    MOV AX,[vtxScreenY]
    MOV [_lineY1],AX
    MOV [_lineY2],AX
    CALL clipToWindow
    POP SI
    MOV ES,[_modelStreamPtr+2]
    DEC BYTE PTR [_dotCount]
    JZ short poolDotsDone
    JMP near ptr nextPoolDot
poolDotsDone:
    CALL restoreDivZeroVector
    RET

jumpPoolDots:
    JMP near ptr nextPoolDot

; Draw an object that is a number of shared vertices, as points.
;
; In:   ES:SI   the type of the model, a byte that isn't used, the number of points,
;               and the numbers of the shared vertices
;       objCamX, objCamY, objCamDepth
; Uses: all registers
drawModelDots:
    CALL installDivZeroHandler
    ADD SI,2
    LODS BYTE PTR ES:[SI]
    MOV [_dotCount],AL
    CMP BYTE PTR [_skipSharedVertices],0h
    JNZ short jumpPoolDots

nextDot:
    LODS BYTE PTR ES:[SI]
    SUB AH,AH
    SHL AX,1
    SHL AX,1
    MOV DI,AX
    MOV AX,[DI+offset DGROUP:sharedVtxDepth]
    ADD AX,[_objCamDepthLo]
    MOV [vtxDepth],AX
    MOV AX,[DI+offset DGROUP:sharedVtxDepth+2]
    ADC AX,[_objCamDepthHi]
    CMP AX,word ptr 1
    JL short skipDot
    MOV [vtxDepth+2],AX
    MOV DX,AX
    MOV AX,[DI+offset DGROUP:sharedVtxX]
    ADD AX,[_objCamXLo]
    MOV [vtxCamX],AX
    MOV AX,[DI+offset DGROUP:sharedVtxX+2]
    ADC AX,[_objCamXHi]
    MOV [vtxCamX+2],AX
    MOV AX,[DI+offset DGROUP:sharedVtxY]
    ADD AX,[_objCamYLo]
    MOV [vtxCamY],AX
    MOV AX,[DI+offset DGROUP:sharedVtxY+2]
    ADC AX,[_objCamYHi]
    MOV [vtxCamY+2],AX

    MOV BX,COLOR_DARKGRAY
    CMP DX,DOT_FAR
    JG short setDotColor
    DEC BX                      ; COLOR_GRAY
    CMP DX,DOT_MIDDLE
    JG short setDotColor
    MOV BX,COLOR_WHITE
setDotColor:
    MOV AH,[BX+offset _colorLut]
    call far ptr _gfx_setDrawColor
    PUSH SI
    SUB BX,BX
    CALL projectVertexToScreen

; Draw the point as a line to itself
    MOV AX,[vtxScreenX]
    MOV [_lineX1],AX
    MOV [_lineX2],AX
    MOV AX,[vtxScreenY]
    MOV [_lineY1],AX
    MOV [_lineY2],AX
    CALL clipToWindow
    POP SI
    MOV ES,[_modelStreamPtr+2]
skipDot:
    DEC BYTE PTR [_dotCount]
    JZ short dotsDone
    JMP near ptr nextDot
dotsDone:
    CALL restoreDivZeroVector
    RET

; Read a mask, and check if any of its planes is visible. Models with more than 16
; planes have masks of 32 bits.
;
; In:   ES:SI   the mask
; Out:  ES:SI   the byte after it
;       AX      0, with Z, if none are
; Uses: DX
testVisibilityMask proc near
    CMP BYTE PTR [_modelWidePlaneMasks],0h
    JNZ short testWideMask
    LODS WORD PTR ES:[SI]
    AND AX,[_visiblePlanesLo]
    RET
testWideMask:
    LODS WORD PTR ES:[SI]
    MOV DX,[ES:SI]
    ADD SI,2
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
_addEdgeToSpans equ addEdgeToSpans
_multiplyMatrix3x3 equ multiplyMatrix3x3
_multiplyMatrix3x3Far equ multiplyMatrix3x3Far
_projectModelEdges equ projectModelEdges
_projectModelEdgesFar equ projectModelEdgesFar
_drawPrimitive equ drawPrimitive
_drawDisplayList equ drawDisplayList
_testVisibilityMask equ testVisibilityMask
_rotateSharedVertices equ rotateSharedVertices
_rotateSharedVerticesFar equ rotateSharedVerticesFar
_transformVertices equ transformVertices
_transposeOrientationMatrix equ transposeOrientationMatrix

end
