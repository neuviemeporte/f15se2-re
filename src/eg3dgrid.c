/* eg3dgrid.c - looking up which terrain tile is in a cell of the map, at each level of detail */
#include "eg3dgrid.h"
#include "egdata.h"

/* lodGridDim: per-LOD grid dimension (cells per side) used as the lookupGridCell
   bounds check, indexed by LOD level (0..4). */
const int16 lodGridDim[5] = {0x400, 0x100, 0x40, 0x10, 8};

int16 lookupGridCell(int16 lod, int16 col, int16 row) {
    if (lod == 4) {
        col += 2;
        row += 2;
    }
    if (col < 0 || row < 0 || col >= lodGridDim[lod] || row >= lodGridDim[lod]) {
        return 0;
    }
    switch (lod) {
    case 4:
        return gridResWorld[col + (row << 3)];
    case 3:
        return gridRes3[col + (row << 4)];
    case 2:
        return gridRes2[(col & 3) + ((row & 3) << 2) + (lookupGridCell(3, col >> 2, row >> 2) << 4)];
    case 1:
        return gridRes1[(col & 3) + ((row & 3) << 2) + (lookupGridCell(2, col >> 2, row >> 2) << 4)];
    case 0:
        return gridRes0[(col & 3) + ((row & 3) << 2) + (lookupGridCell(1, col >> 2, row >> 2) << 4)];
    }
}
