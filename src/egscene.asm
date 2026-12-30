; egscene.asm - culls, sorts and draws the objects of the 3D view
;
; Objects that lie flat on the ground can't be in front of anything, so they are
; drawn right away. The others are queued by their depth, and drawn from far to
; near after that, so that the near ones cover the far ones.
;
; Positions of objects are relative to the viewer: x and y are on the map, z is
; the height. In camera space X is to the right, Y is up, and depth is ahead.
; Those have 32 bits, with 16 of them below the point.
.MODEL large

EXTRN _objCamYHi:word
EXTRN _objCamYLo:word
EXTRN _objCamDepthHi:word
EXTRN _objCamDepthLo:word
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
EXTRN _toViewerX:word
EXTRN _toViewerZ:word
EXTRN _toViewerY:word
EXTRN _objDistance:word
EXTRN _objHasRotation:word
EXTRN _objRelX:word
EXTRN _objRelY:word
EXTRN _objSizeClass:word
EXTRN _objTransform:word
EXTRN _curPaddingX:word
EXTRN _curPaddingY:word
EXTRN _insideObjectCount:word
EXTRN _savedToViewerY:word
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
PUBLIC setSpinAngle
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
PUBLIC _setSpinAngle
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
; setupLodDistances in egkeys.c sets most of these.
; lodDistances is how far away each level of detail of a model is still used. Of
; cullDistances only the first is used: objects beyond that aren't drawn.
_lodDistances dw 80h, 100h, 200h, 400h, 800h, 1000h, 2000h, 4000h
_cullDistances dw 8 dup(10000)
; How far behind the viewer an object can be and still show, by its size
nearClipDistances dw -1, -23, -91, -182, -363, -725, -1450, -2900

; The first bytes of a model: its size, then for each level of detail LOD_ENTRY plus
; the level, and a word with the distance to the next one if it isn't used. Then a
; byte with these flags. If the object spins, the next byte is the type instead of
; this one: MODEL_POINT_CLOUD, 3Fh for a single point, or the number of planes.
LOD_ENTRY equ 80h
MODEL_RAISED equ 40h ; not flat on the ground
MODEL_SPINS equ 60h ; turns around one axis, which is in the lowest two bits
MODEL_TYPE equ 3Fh
MODEL_POINT_CLOUD equ 3Eh
PLANE_COUNT equ 1Fh

DETAIL_HIGH equ 2
MAX_QUEUED equ 35
MAX_SHADE equ 7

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

; void far drawOrQueueObject(char far *model, int yaw, int pitch, int roll,
;                            int posX, int posY, int posZ)
; Add an object to the scene, if it is in view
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
    LODS BYTE PTR ES:[SI]
    MOV byte ptr [_objSizeClass],AL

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
    JNZ short objectDone

; The model at offset 1 is only drawn at DETAIL_HIGH
    CALL selectLod
    CMP SI,1
    JNZ short checkSpin
    CMP WORD PTR [_graphicsDetails],DETAIL_HIGH
    JNZ short objectDone
checkSpin:
    MOV CL,AL
    AND AL,MODEL_SPINS
    CMP AL,MODEL_SPINS
    JNZ short checkRaised
    CALL setSpinAngle

; Draw it now if it is flat and at a height of 0
checkRaised:
    TEST CL,MODEL_RAISED
    JNZ short queueIt
    MOV AX,[_viewPosZ]
    NEG AX
    CMP AX,[_objTransform]
    JZ short drawNow
queueIt:
    CALL queueObject
    JMP short objectDone
    NOP
drawNow:
    CALL drawSceneObject

objectDone:
    POP DI
    POP SI
    POP BP
    RETF
drawOrQueueObject endp

; Rotate the position of an object into camera space, and check if it is in view.
;
; In:   BP BX CX  x, y and z of the object from the viewer
;       objSizeClass
; Out:  Z       if it can be in view
;       objCamX, objCamY, objCamDepth, and objDistance if it is
; Uses: AX BX CX DX BP DI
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
    MOV [_objCamYLo],SI
    MOV [_objCamYHi],DI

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
    MOV [_objCamDepthLo],SI
    MOV [_objCamDepthHi],DI

; From here on only with whole numbers. DI is the depth.
    CMP DI,[_cullDistances]
    JG short outOfView
    MOV BX,[_objSizeClass]
    SHL BX,1
    CMP DI,[BX+offset DGROUP:nearClipDistances]
    JL short outOfView
    MOV SI,[_curPaddingX]       ; how far objects of this size can stick out
    MOV BP,[_curPaddingY]
    ADD SI,BX
    ADD BP,BX
    MOV CL,[_halfScaleRender]   ; CL = 1 at the normal scale
    XOR CL,1h

; Out of view to the side if |x| > (|depth| + padding) / 2 * 5/4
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
    JG short outOfView
    MOV SI,AX

; Above or below if |y| > (|depth| + padding) / 2, times 9/16 with the cockpit
    MOV AX,DI
    ADD AX,[BP+0h]
    SAR AX,CL
    MOV BX,AX
    CMP BYTE PTR [_cockpitVisible],0h
    JZ short checkHeight
    SAR BX,1
    SAR BX,1
    SAR BX,1
    ADD BX,AX
    SAR BX,1
checkHeight:
    MOV AX,[_objCamYHi]
    CWD
    XOR AX,DX
    SUB AX,DX
    CMP AX,BX
    JG short outOfView

; About its distance: |depth| + (|x| + |y|) / 4
    ADD SI,AX
    SAR SI,1
    SAR SI,1
    ADD SI,DI
    MOV [_objDistance],SI
    CMP SI,[_cullDistances]
    JG short outOfView
    SUB AX,AX
    POP SI
    RET

outOfView:
    MOV AX,1h
    OR AX,AX
    POP SI
    RET
transformAndCullObject endp

; Skip to the level of detail of a model that is for its distance.
;
; In:   ES:SI   the model, after the byte with its size
;       objDistance, extraScaleShift
; Out:  ES:SI   the first byte after the levels of detail, which is in AL as well
; Uses: AX BX CL
selectLod proc near
    MOV AL,[ES:SI]
    TEST AL,LOD_ENTRY
    JZ short lodFound
    AND AX,word ptr 7
    SHL AX,1
    MOV BX,AX
    MOV AX,[_objDistance]
    MOV CL,[_extraScaleShift]
    SAR AX,CL
    CMP AX,[BX+offset DGROUP:_lodDistances]
    JNG short useThisLod
    ADD SI,[ES:SI+1h]
    JMP short selectLod
useThisLod:
    ADD SI,3
    JMP short selectLod
lodFound:
    RET
selectLod endp

; setSpinAngle with modelStreamPtr. Not used.
setSpinAngleThunk:
    LES SI,DWORD PTR [_modelStreamPtr]

; Turn an object by spinAngle.
;
; In:   ES:SI   a byte with the axis: 1 yaw, 2 pitch, 3 roll
; Out:  ES:SI   the byte after it
; Uses: AX BX
setSpinAngle proc near
    LODS BYTE PTR ES:[SI]
    AND AX,word ptr 3
    SHL AX,1
    MOV BX,AX
    MOV AX,[_spinAngle]
    MOV [BX+offset _objTransform],AX
    RET
setSpinAngle endp

; int far transformAndCullObjectFar(int relX, int relY, int relZ)
; 0 if the object can be in view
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

; void far advanceModelPointerLod(void)
; selectLod with modelStreamPtr
advanceModelPointerLod proc far
    PUSH SI
    LES SI,DWORD PTR [_modelStreamPtr]
    CALL selectLod
    MOV [_modelStreamPtr],SI
    POP SI
    RETF
advanceModelPointerLod endp

; queueObject with modelStreamPtr. Not used.
queueObjectThunk proc near
    PUSH BP
    PUSH SI
    PUSH DI
    LES SI,DWORD PTR [_modelStreamPtr]
    CALL queueObject
    POP DI
    POP SI
    POP BP
    RET
queueObjectThunk endp

; void far renderSortedListFar(void)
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

; Add an object to the queue, in the order of depth.
;
; sceneObjects has a record of 32 bytes for each object: its depth to sort by, and
; all that drawSceneObject needs. sortedObjList has pointers to them, from far to
; near, so that only those have to move.
;
; In:   ES:SI   the model, after the levels of detail
;       objRelX, objRelY, objTransform, objCamX, objCamY, objCamDepth
; Uses: AX BX CX DX BP SI DI ES
queueObject proc near
    MOV [_modelStreamPtr],SI
    MOV [_modelStreamPtr+2],ES
    MOV AX,DS
    MOV ES,AX
    MOV AX,[_sortedObjCount]
    CMP AX,word ptr MAX_QUEUED
    JL short nextFreeRecord

; Full: drop the farthest object, and use its record
    MOV BX,[sortedObjList]
    MOV CX,MAX_QUEUED-1
    MOV SI,offset sortedObjList+2
    MOV DI,offset sortedObjList
    REP movsw
    MOV DI,BX
    DEC AX
    MOV [_sortedObjCount],AX
    JMP short getSortDepth
    NOP
nextFreeRecord:
    MOV DI,offset sceneObjects
    MOV CL,5h
    SHL AX,CL
    ADD DI,AX

; DX:AX = the depth in units of level 4. Each mapDetailLevel has units 4 times as
; large as those of the one below it, see scaleCoordToLod.
getSortDepth:
    MOV AX,[_objCamDepthLo]
    MOV DX,[_objCamDepthHi]
    MOV CX,[_mapDetailLevel]
    MOV BX,CX
    SHL CX,1
    NEG CX
    ADD CX,8
    JZ short depthScaled
scaleDepth:
    SAR DX,1
    RCR AX,1
    LOOP short scaleDepth
depthScaled:
    CMP BX,2                    ; objects of size 5 in level 2 count as farther away
    JNZ short storeObject
    CMP WORD PTR [_objSizeClass],5
    JNZ short storeObject
    ADD DX,20h

storeObject:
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
    MOV AX,[_objCamYLo]
    STOSW
    MOV AX,[_objCamYHi]
    STOSW
    MOV AX,[_objCamDepthLo]
    STOSW
    MOV AX,[_objCamDepthHi]
    STOSW
    POP DX
    POP AX

; From the near end of the list, find the first object that is at least as far.
; BX is the offset of its entry, or -2 if there is none.
    MOV BX,[_sortedObjCount]
    SHL BX,1
    MOV CX,BX
compareDepth:
    SUB BX,2
    JS short insertAfter
    MOV DI,[BX+offset sortedObjList]
    CMP DX,[DI+2h]
    JG short compareDepth
    JL short insertAfter
    CMP AX,[DI]
    JA short compareDepth

; Move the entries after that one up, from the end
insertAfter:
    SUB CX,2
    MOV DI,CX
    ADD DI, offset sortedObjList+2
    MOV SI,CX
    ADD SI, offset sortedObjList
    SUB CX,BX
    JNG short storeEntry
    SHR CX,1
    CLI                         ; no interrupts while the direction flag is set
    STD
    REP movsw
    CLD
    STI
storeEntry:
    MOV [DI],BP
    INC WORD PTR [_sortedObjCount]
    RET
queueObject endp

; Draw the objects of the queue, from far to near, and empty it. Uses all registers.
renderSortedList proc near
    CMP WORD PTR [_sortedObjCount],0
    JZ short listDone
    MOV SI,offset sortedObjList-2
nextObject:
    ADD SI,2
    PUSH SI
    MOV SI,[SI]
    ADD SI,4                    ; after the depth it is sorted by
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
    MOV [_objCamYLo],AX
    LODSW
    MOV [_objCamYHi],AX
    LODSW
    MOV [_objCamDepthLo],AX
    LODSW
    MOV [_objCamDepthHi],AX
    LES SI,DWORD PTR [_modelStreamPtr]
    CALL drawSceneObject
    POP SI
    DEC WORD PTR [_sortedObjCount]
    JZ short listDone
    JMP short nextObject
listDone:
    RET
renderSortedList endp

; drawSceneObject with modelStreamPtr. Not used.
drawSceneObjectThunk proc near
    PUSH BP
    PUSH SI
    PUSH DI
    LES SI,DWORD PTR [_modelStreamPtr]
    CALL drawSceneObject
    POP DI
    POP SI
    POP BP
    RET
drawSceneObjectThunk endp

; void far findVisiblePlanesFar(void)
; findVisiblePlanes with modelStreamPtr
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

; Draw an object.
;
; In:   ES:SI   the model, after the levels of detail
;       modelStreamPtr, objRelX, objRelY, objTransform, objCamX, objCamY, objCamDepth
; Uses: all registers
drawSceneObject proc near

; Colors fade with the distance. The palette has 8 shades of the 16 colors, from
; 80h on, so with whole units of depth:
;   objShade = 80h + 10h * min(depth / 512, MAX_SHADE)
    MOV AH,[_dacSupported]
    OR AH,AH
    JZ short setShade
    MOV AL, byte ptr [_objCamDepthHi+1]
    CBW                         ; 0 for a depth below 0
    NOT AH
    AND AL,AH
    SUB AH,AH
    SHR AX,1
    MOV AH,AL
    SUB AH,0h
    JNS short limitShade
    SUB AH,AH
limitShade:
    CMP AH,MAX_SHADE
    JNG short shadeToColor
    MOV AH,MAX_SHADE
shadeToColor:
    SHL AH,1
    SHL AH,1
    SHL AH,1
    SHL AH,1
    ADD AH,80h
setShade:
    MOV [_objShade],AH

    MOV AL,[ES:SI]
    AND AL,MODEL_TYPE
    CMP AL,MODEL_POINT_CLOUD
    JL short setupRotation
    JZ short drawPointCloud
    JMP near ptr drawModelDot
drawPointCloud:
    JMP near ptr drawModelDots

; modelViewMatrix = the rotation of the object * that of the view
setupRotation:
    MOV AX,[_objTransform+2]
    OR AX,[_objTransform+4]
    OR AX,[_objTransform+6]
    OR AL,AH
    MOV byte ptr [_objHasRotation],AL
    JZ short copyViewMatrix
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
    JMP short drawModel
    NOP
copyViewMatrix:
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

; Each of these reads its part of the model, and moves SI to the next
drawModel:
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

; Read the planes of the faces of a model, and find the ones that face the viewer.
;
; In:   ES:SI   the byte with the number of planes. Then for each plane the x, y and
;               z of its normal, and its distance from the middle of the model.
;       BP AX CX  x, y and z of the object from the viewer
;       objRotMatrix, if objHasRotation
; Out:  ES:SI   the byte after the planes
;       visiblePlanesLo, visiblePlanesHi  a bit for each plane, 1 if it is visible
;       modelPlaneCount, modelWidePlaneMasks
;       insideObjectCount is one more if none are, as the viewer is inside then
; Uses: AX BX CX DX BP DI
findVisiblePlanes proc near

; toViewer = the position of the viewer from the object, turned back to how the
; model is stored
    NEG BP
    NEG AX
    NEG CX
    CMP BYTE PTR [_objHasRotation],0h
    JNZ short rotateToModel
    MOV [_toViewerX],BP
    MOV [_toViewerZ],CX
    MOV [_toViewerY],AX
    JMP near ptr readPlanes

; Transposing a rotation matrix makes it turn the other way
rotateToModel:
    MOV [_savedToViewerY],AX
    CALL transposeOrientationMatrix
    PUSH SI
    MOV AX,[_savedToViewerY]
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
    SHL SI,1                    ; round
    ADC DI,0
    MOV [_toViewerX],DI

    MOV AX,[_savedToViewerY]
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
    SHL SI,1                    ; round
    ADC DI,0
    MOV [_toViewerZ],DI

    MOV AX,[_savedToViewerY]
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
    SHL SI,1                    ; round
    ADC DI,0
    MOV [_toViewerY],DI
    POP SI
    CALL transposeOrientationMatrix

readPlanes:
    LODS BYTE PTR ES:[SI]
    AND AX,word ptr PLANE_COUNT
    MOV [_modelPlaneCount],AX
    MOV CX,AX
    SUB AX,AX
    CMP CX,16
    JNG short setMaskSize
    INC AX
setMaskSize:
    MOV byte ptr [_modelWidePlaneMasks],AL
    MOV WORD PTR [_visiblePlanesLo],0FFFFh
    MOV WORD PTR [_visiblePlanesHi],0FFFFh
    OR CX,CX
    JZ short planesDone

; CL is the number of planes left, CH how many are hidden, DI:BX the bit of the
; plane. It is hidden if normal * toViewer < its distance, with BX:BP for the sum.
    MOV BX,1h
    SUB DI,DI
nextPlane:
    PUSH BX
    LODS WORD PTR ES:[SI]
    IMUL WORD PTR [_toViewerX]
    MOV BP,AX
    MOV BX,DX
    LODS WORD PTR ES:[SI]
    IMUL WORD PTR [_toViewerY]
    ADD BP,AX
    ADC BX,DX
    LODS WORD PTR ES:[SI]
    IMUL WORD PTR [_toViewerZ]
    ADD BP,AX
    ADC BX,DX
    LODS WORD PTR ES:[SI]
    CWD
    CMP BX,DX
    POP BX
    JG short planeDone
    JL short hidePlane
    CMP BP,AX
    JNC short planeDone
hidePlane:
    XOR [_visiblePlanesLo],BX
    XOR [_visiblePlanesHi],DI
    INC CH
planeDone:
    SHL BX,1
    RCL DI,1
    DEC CL
    JNZ short nextPlane

; With fewer than 4 planes there is no inside
planesDone:
    MOV AL, byte ptr [_modelPlaneCount]
    CMP AL,4h
    JL short findPlanesDone
    CMP AL,CH
    JNZ short findPlanesDone
    INC WORD PTR [_insideObjectCount]
findPlanesDone:
    RET
findVisiblePlanes endp

    RET                         ; not used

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
_setSpinAngle equ setSpinAngle
_transformAndCullObject equ transformAndCullObject
_transformAndCullObjectFar equ transformAndCullObjectFar

end
