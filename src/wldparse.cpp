#include <iostream>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <vector>

#include "struct.h"
#include "const.h"

using namespace std;

static_assert(sizeof(MapTarget) == MAPTARGET_SIZE, "Invalid MapTarget size");
static_assert(sizeof(Aircraft) == AIRCRAFT_SIZE, "Invalid Aircraft size");

template <typename T>
string hexStr(const T &value) {
    ostringstream str;
    str << "0x" << hex << value << "/" << dec << value;
    return str.str();
}

void hexDump(const unsigned char *buf, const size_t size, const size_t off = 0, const bool header = true) {
    if (header) cout << std::hex << std::setfill('0') << "buf[0x" << size
                     << "] @ 0x" << reinterpret_cast<size_t>(buf)
                     << " + 0x" << off << ": " << endl;
    if (!buf || !size || off >= size) return;
    const size_t bpl = 16; // display bytes per line
    const size_t limit = 50 * bpl;
    if (size - off > 2 * limit) {
        hexDump(buf, limit, 0, false);
        cout << "[...]" << endl;
        hexDump(buf, size, size - limit, false);
        return;
    }
    for (size_t i = 0; i + off < size; ++i) {
        const size_t pos = i % bpl;
        if (pos == 0) { // header at line start
            cout << "0x" << std::setw(8) << std::setfill('0') << i + off << ": ";
        }
        // hex byte
        cout << hex << std::setw(2) << static_cast<int>(buf[i + off]) << " ";
        if (pos + 1 == bpl || i + 1 == size) { // ascii dump at line or buffer end
            for (size_t j = 1; j <= bpl; ++j) {
                if (pos + j < bpl) {
                    cout << "   ";
                    continue;
                }
                const unsigned char c = buf[i + off - bpl + j];
                if (c >= 0x20 && c <= 0x7e)
                    cout << c;
                else
                    cout << ".";
            }
            cout << endl;
        }
    }
}

template <typename T>
void readField(ifstream &ifs, const char *name, T &value) {
    ifs.read(reinterpret_cast<char *>(&value), sizeof(value));
    cout << "--- " << name << " = " << hexStr(value) << endl;
}

void readBytes(ifstream &ifs, const char *name, const size_t size) {
    vector<char> data(size);
    ifs.read(data.data(), size);
    cout << "--- " << name << ":" << endl;
    hexDump(reinterpret_cast<uint8 *>(data.data()), ifs.gcount());
}

// The names and the order are those of loadWorldFile() in stgen.c
void parseWorld(ifstream &ifs) {
    uint16 mapFormatNumber, mapObjTotal, threatObjCount, firstBaseIndex, mapPlanesNumber;
    readField(ifs, "mapFormatNumber", mapFormatNumber);
    readField(ifs, "mapObjTotal", mapObjTotal);
    readField(ifs, "threatObjCount", threatObjCount);
    readField(ifs, "firstBaseIndex", firstBaseIndex);
    for (uint16 i = 0; i < mapObjTotal; ++i) {
        MapTarget item;
        if (!ifs.read(reinterpret_cast<char *>(&item), sizeof(item))) return;
        cout << "--- targetObjectTable " << dec << i << ":" << endl
             << "placeIdx = " << hexStr(item.placeIdx) << endl
             << "mapX = " << hexStr(item.mapX) << endl
             << "mapY = " << hexStr(item.mapY) << endl
             << "threatType = " << hexStr(item.threatType) << endl
             << "flags = " << hexStr(item.flags) << endl
             << "objectIdx = " << hexStr(item.objectIdx) << endl;
    }
    readField(ifs, "mapPlanesNumber", mapPlanesNumber);
    for (uint16 i = 0; i < mapPlanesNumber; ++i) {
        Aircraft item;
        if (!ifs.read(reinterpret_cast<char *>(&item), sizeof(item))) return;
        cout << "--- mapPlaneList " << dec << i << ":" << endl
             << "destIdx = " << hexStr(item.destIdx) << endl
             << "mapX = " << hexStr(item.mapX) << endl
             << "mapY = " << hexStr(item.mapY) << endl
             << "alt = " << hexStr(item.alt) << endl
             << "spec = " << hexStr(item.spec) << endl
             << "flags = " << hexStr(item.flags) << endl
             << "weaponType = " << hexStr(item.weaponType) << endl;
    }
    readBytes(ifs, "unitSideTable", OBJECT_KIND_COUNT);
    readBytes(ifs, "worldUnitFlags", OBJECT_KIND_COUNT);
    readBytes(ifs, "objTargetKind", OBJECT_KIND_COUNT);
    readBytes(ifs, "mapCellSides", MAP_CELL_COUNT);
    readBytes(ifs, "worldStrBuf", WORLD_BUFSZ);
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        cout << "Syntax: wldparse path/to/file.wld" << endl;
        exit(1);
    }
    string path(argv[1]);
    ifstream ifs(path, ios::binary);
    if (!ifs) {
        cout << "Unable to open file: " << path << endl;
        exit(1);
    }
    parseWorld(ifs);
    return 0;
}