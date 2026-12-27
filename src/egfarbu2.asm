; world3dData - 3D region/object data buffer (0xADD4 bytes), starts at offset 0.
; aircraftModels - 15FLT.3D3 aircraft model buffer (0x520C bytes), MUST be contiguous
; right after world3dData in the SAME segment. shapeDataOffset() addresses aircraft
; models as `&aircraftModels[off] - world3dData` (a 16-bit far-offset difference, segment
; ignored) and drawWorldObject() then does `world3dData + that`. That round-trip only
; resolves when both buffers share one segment with aircraftModels at world3dData + 0xADD4
; (the original's offset diff 0xADD4 = -0x522c signed). If aircraftModels is a separate
; far array the diff collapses to ~0 and aircraft models read the region buffer ->
; garbage 3D + rasterizer hang/crash. Total 0xADD4 + 0x520C = 0xFFE0, fits one segment.

FARBUF1_BSS SEGMENT PARA PUBLIC 'FAR_BSS'
    PUBLIC _world3dData
_world3dData DB 0ADD4h DUP (?)
    PUBLIC _aircraftModels
_aircraftModels DB 0520Ch DUP (?)
FARBUF1_BSS ENDS

END
