// Import labels from a Microsoft LINK .map (build/egame.map) into Ghidra
// Run this from Ghidra's Script Manager (Window > Script Manager > Run)
// Place this file in your ghidra_scripts directory
//
// This is the BUILD-format variant of ghidra_import_map.java. The hand-maintained
// map/egame.map uses "Name CODE/DATA para" + "name: seg TYPE off" lines; the
// compiler/linker emits a different format in build/*.map:
//   - a segment table:   Start  Stop   Length Name   Class
//   - public symbols:    seg:off  [Abs]  name   (under "Publics by Name")
// Publics carry no NEAR/FAR/VAR tag, so we classify a symbol as a function vs a
// data label by which segment Class (CODE/ENDCODE vs DATA/BSS/...) its address
// falls into. Load build/egame.exe in Ghidra, then run this against build/egame.map.
//
//@category F15SE2
//@description Import F15 SE2 build/*.map (MS LINK format) function and variable names

import ghidra.app.script.GhidraScript;
import ghidra.program.model.symbol.*;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.mem.*;

import java.io.*;
import java.util.*;
import java.util.regex.*;

public class ghidra_import_buildmap extends GhidraScript {

    // A segment from the LINK map's segment table, with linear extents and class.
    private static class Seg {
        long start, stop;
        String name, klass;
        Seg(long start, long stop, String name, String klass) {
            this.start = start; this.stop = stop; this.name = name; this.klass = klass;
        }
        boolean isCode() { return klass.equals("CODE") || klass.equals("ENDCODE"); }
    }

    @Override
    public void run() throws Exception {
        File mapFile = askFile("Select build/*.map (MS LINK format)", "Open");
        if (mapFile == null) {
            println("No file selected, aborting");
            return;
        }

        println("Loading LINK map from: " + mapFile.getAbsolutePath());

        // Segment table row: " 00000H 0F6CAH 0F6CBH _TEXT  CODE"
        Pattern segPattern = Pattern.compile(
            "^([0-9a-fA-F]+)H\\s+([0-9a-fA-F]+)H\\s+([0-9a-fA-F]+)H\\s+(\\S+)\\s+(\\S+)$");
        // Public symbol: " 226F:5947  aColon"  or  " 0000:0000  Abs  _updateObjects"
        Pattern pubPattern = Pattern.compile(
            "^([0-9a-fA-F]+):([0-9a-fA-F]+)\\s+(Abs\\s+)?(\\S+)$");

        List<Seg> segs = new ArrayList<>();
        List<String[]> publics = new ArrayList<>(); // name, segHex, offHex

        boolean inPublicsByName = false;
        BufferedReader reader = new BufferedReader(new FileReader(mapFile));
        String line;
        while ((line = reader.readLine()) != null) {
            String t = line.trim();
            if (t.isEmpty()) continue;

            // Section tracking: collect publics only from "Publics by Name"
            // so we don't process the value-sorted duplicate list as well.
            if (t.contains("Publics by Name")) { inPublicsByName = true; continue; }
            if (t.contains("Publics by Value")) { inPublicsByName = false; continue; }

            Matcher sm = segPattern.matcher(t);
            if (sm.matches()) {
                long start = Long.parseLong(sm.group(1), 16);
                long stop  = Long.parseLong(sm.group(2), 16);
                String name = sm.group(4);
                String klass = sm.group(5);
                segs.add(new Seg(start, stop, name, klass));
                continue;
            }

            if (inPublicsByName) {
                Matcher pm = pubPattern.matcher(t);
                if (pm.matches()) {
                    boolean isAbs = pm.group(3) != null;
                    if (isAbs) continue; // skip unresolved absolute symbols (0000:0000)
                    String segHex = pm.group(1);
                    String offHex = pm.group(2);
                    String name = pm.group(4);
                    publics.add(new String[]{name, segHex, offHex});
                }
            }
        }
        reader.close();

        println("Parsed " + segs.size() + " segments, " + publics.size() + " publics");
        for (Seg s : segs) {
            if (s.stop > s.start) {
                println(String.format("  seg %-14s %s  0x%05X-0x%05X",
                        s.name, s.klass, s.start, s.stop));
            }
        }

        // Determine Ghidra image base paragraph from the first initialized block.
        Memory mem = currentProgram.getMemory();
        long imageBaseSeg = -1;
        for (MemoryBlock block : mem.getBlocks()) {
            if (!block.isInitialized()) continue;
            Address start = block.getStart();
            String s = start.toString();
            if (s.contains(":")) {
                imageBaseSeg = Long.parseLong(s.split(":")[0], 16);
            } else {
                imageBaseSeg = start.getOffset() >> 4;
            }
            break;
        }
        if (imageBaseSeg < 0) {
            println("ERROR: Could not determine image base");
            return;
        }
        println("Image base (paragraph): 0x" + Long.toHexString(imageBaseSeg));

        SymbolTable symTable = currentProgram.getSymbolTable();
        Listing listing = currentProgram.getListing();
        AddressSpace defaultSpace = currentProgram.getAddressFactory().getDefaultAddressSpace();

        int createdFuncs = 0, createdLabels = 0, skipped = 0, errors = 0;

        for (String[] p : publics) {
            String name = p[0];
            long segPara = Long.parseLong(p[1], 16);
            long offset  = Long.parseLong(p[2], 16);
            long linear  = segPara * 16 + offset;

            // Classify by the segment Class that contains this linear address.
            Seg owner = null;
            for (Seg s : segs) {
                if (linear >= s.start && linear <= s.stop) { owner = s; break; }
            }
            if (owner == null) {
                // No containing segment (e.g. zero-length boundary symbol); treat as label.
                println("NOTE: " + name + " @ 0x" + Long.toHexString(linear)
                        + " not in any segment range; importing as label");
            }
            boolean isCode = owner != null && owner.isCode();

            long ghidraSeg = imageBaseSeg + segPara;
            String addrStr = String.format("%04x:%04x", ghidraSeg, offset);
            Address addr;
            try {
                addr = currentProgram.getAddressFactory().getAddress(addrStr);
            } catch (Exception e) {
                addr = defaultSpace.getAddress(ghidraSeg * 16 + offset);
            }
            if (addr == null) {
                println("WARNING: could not resolve address " + addrStr + " for " + name);
                errors++;
                continue;
            }

            if (isCode) {
                try {
                    Function func = listing.getFunctionAt(addr);
                    if (func != null) {
                        func.setName(name, SourceType.USER_DEFINED);
                    } else {
                        func = createFunction(addr, name);
                        if (func == null) {
                            symTable.createLabel(addr, name, SourceType.USER_DEFINED);
                            createdLabels++;
                            continue;
                        }
                    }
                    createdFuncs++;
                } catch (Exception e) {
                    try {
                        symTable.createLabel(addr, name, SourceType.USER_DEFINED);
                        createdLabels++;
                    } catch (Exception e2) {
                        println("ERROR: " + name + " at " + addrStr + ": " + e.getMessage());
                        errors++;
                    }
                }
            } else {
                try {
                    symTable.createLabel(addr, name, SourceType.USER_DEFINED);
                    createdLabels++;
                } catch (Exception e) {
                    errors++;
                }
            }
        }

        println("\nDone! Created " + createdFuncs + " functions, " + createdLabels
                + " labels, skipped " + skipped + " (Abs), " + errors + " errors");
    }
}
