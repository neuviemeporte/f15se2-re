// Disassemble SEG001/SEG002/SEG003 code regions in Ghidra from a build/*.map
// (Microsoft LINK format). Run from Ghidra's Script Manager after importing
// build/egame.exe. Forces disassembly at routine entry points Ghidra missed.
//
// This is the BUILD-format variant of ghidra_disassemble_segments.java. The LINK
// map lists only a START address per public symbol (no end), so for each code
// routine we derive its end from the next public in the same segment (and the
// segment's Stop for the last routine), then disassemble that range.
//
//@category F15SE2
//@description Disassemble SEG001/SEG002/SEG003 routines from build/*.map (MS LINK format)

import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.mem.*;
import ghidra.app.cmd.disassemble.DisassembleCommand;

import java.io.*;
import java.util.*;
import java.util.regex.*;

public class ghidra_disassemble_buildmap extends GhidraScript {

    private static class Seg {
        long start, stop;     // linear extents from the segment table
        long framePara;       // paragraph frame used by publics (start >> 4)
        String name, klass;
        Seg(long start, long stop, String name, String klass) {
            this.start = start; this.stop = stop; this.name = name; this.klass = klass;
            this.framePara = start >> 4;
        }
    }

    private static class Pub {
        String name;
        long off;             // offset relative to the owning segment's frame
        Pub(String name, long off) { this.name = name; this.off = off; }
    }

    @Override
    public void run() throws Exception {
        File mapFile = askFile("Select build/*.map (MS LINK format)", "Open");
        if (mapFile == null) {
            println("No file selected, aborting");
            return;
        }

        println("Loading LINK map from: " + mapFile.getAbsolutePath());

        Pattern segPattern = Pattern.compile(
            "^([0-9a-fA-F]+)H\\s+([0-9a-fA-F]+)H\\s+([0-9a-fA-F]+)H\\s+(\\S+)\\s+(\\S+)$");
        Pattern pubPattern = Pattern.compile(
            "^([0-9a-fA-F]+):([0-9a-fA-F]+)\\s+(Abs\\s+)?(\\S+)$");

        // Only these named code segments (the ones Ghidra commonly fails to auto-analyze).
        Set<String> wanted = new HashSet<>(Arrays.asList("SEG001", "SEG002", "SEG003"));

        List<Seg> segs = new ArrayList<>();
        // framePara -> list of publics in that frame
        Map<Long, List<Pub>> bySeg = new HashMap<>();

        boolean inPublicsByName = false;
        BufferedReader reader = new BufferedReader(new FileReader(mapFile));
        String line;
        while ((line = reader.readLine()) != null) {
            String t = line.trim();
            if (t.isEmpty()) continue;

            if (t.contains("Publics by Name")) { inPublicsByName = true; continue; }
            if (t.contains("Publics by Value")) { inPublicsByName = false; continue; }

            Matcher sm = segPattern.matcher(t);
            if (sm.matches()) {
                segs.add(new Seg(Long.parseLong(sm.group(1), 16),
                                 Long.parseLong(sm.group(2), 16),
                                 sm.group(4), sm.group(5)));
                continue;
            }

            if (inPublicsByName) {
                Matcher pm = pubPattern.matcher(t);
                if (pm.matches() && pm.group(3) == null) { // skip Abs
                    long segPara = Long.parseLong(pm.group(1), 16);
                    long off = Long.parseLong(pm.group(2), 16);
                    bySeg.computeIfAbsent(segPara, k -> new ArrayList<>())
                         .add(new Pub(pm.group(4), off));
                }
            }
        }
        reader.close();

        // Keep only the wanted code segments.
        List<Seg> codeSegs = new ArrayList<>();
        for (Seg s : segs) if (wanted.contains(s.name)) codeSegs.add(s);

        int total = 0;
        for (Seg s : codeSegs) total += bySeg.getOrDefault(s.framePara, Collections.emptyList()).size();
        println("Found " + codeSegs.size() + " target code segments, " + total + " routines");

        // Determine Ghidra image base paragraph.
        Memory mem = currentProgram.getMemory();
        long imageBaseSeg = -1;
        for (MemoryBlock block : mem.getBlocks()) {
            if (!block.isInitialized()) continue;
            Address start = block.getStart();
            String s = start.toString();
            imageBaseSeg = s.contains(":") ? Long.parseLong(s.split(":")[0], 16)
                                           : (start.getOffset() >> 4);
            break;
        }
        if (imageBaseSeg < 0) {
            println("ERROR: Could not determine image base");
            return;
        }
        println("Image base (paragraph): 0x" + Long.toHexString(imageBaseSeg));

        AddressFactory addrFactory = currentProgram.getAddressFactory();
        Listing listing = currentProgram.getListing();

        int disassembled = 0, alreadyDone = 0, errors = 0;

        for (Seg seg : codeSegs) {
            List<Pub> pubs = bySeg.getOrDefault(seg.framePara, new ArrayList<>());
            if (pubs.isEmpty()) continue;
            pubs.sort(Comparator.comparingLong(p -> p.off));

            // Segment's last valid offset relative to its frame.
            long segStopOff = seg.stop - seg.framePara * 16;
            long ghidraSeg = imageBaseSeg + seg.framePara;

            for (int i = 0; i < pubs.size(); i++) {
                Pub p = pubs.get(i);
                long startOff = p.off;
                long endOff = (i + 1 < pubs.size()) ? pubs.get(i + 1).off - 1 : segStopOff;
                if (endOff < startOff) endOff = startOff; // single-instruction guard

                String startAddrStr = String.format("%04x:%04x", ghidraSeg, startOff);
                String endAddrStr   = String.format("%04x:%04x", ghidraSeg, endOff);

                Address startAddr, endAddr;
                try {
                    startAddr = addrFactory.getAddress(startAddrStr);
                    endAddr   = addrFactory.getAddress(endAddrStr);
                } catch (Exception e) {
                    println("WARNING: could not resolve " + p.name + " (" + startAddrStr + "): " + e.getMessage());
                    errors++;
                    continue;
                }
                if (startAddr == null || endAddr == null) {
                    println("WARNING: null address for " + p.name);
                    errors++;
                    continue;
                }

                if (listing.getInstructionAt(startAddr) != null) { alreadyDone++; continue; }

                AddressSet addrSet = new AddressSet(startAddr, endAddr);
                DisassembleCommand cmd = new DisassembleCommand(startAddr, addrSet, true);
                if (cmd.applyTo(currentProgram, monitor)) {
                    disassembled++;
                    println("Disassembled: " + p.name + " at " + startAddrStr
                            + " (" + (endOff - startOff + 1) + " bytes)");
                } else {
                    println("FAILED: " + p.name + " at " + startAddrStr + ": " + cmd.getStatusMsg());
                    errors++;
                }
            }
        }

        println("\nDone!");
        println("  Newly disassembled: " + disassembled);
        println("  Already disassembled: " + alreadyDone);
        println("  Errors: " + errors);
        println("\nNow re-export the listing if you keep a build/egame.exe.txt.");
    }
}
