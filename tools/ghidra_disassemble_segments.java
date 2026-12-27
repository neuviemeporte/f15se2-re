// Disassemble seg001/seg002/seg003 code regions in Ghidra
// Run this from Ghidra's Script Manager after importing egame.exe
// This forces disassembly at known routine entry points that Ghidra missed.
//
//@category F15SE2
//@description Disassemble seg001/seg002/seg003 routines from egame.map

import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.mem.*;
import ghidra.app.cmd.disassemble.DisassembleCommand;

import java.io.*;
import java.util.*;
import java.util.regex.*;

public class ghidra_disassemble_segments extends GhidraScript {

    @Override
    public void run() throws Exception {
        File mapFile = askFile("Select egame.map", "Open");
        if (mapFile == null) {
            println("No file selected, aborting");
            return;
        }

        println("Loading map from: " + mapFile.getAbsolutePath());

        // Parse segment definitions and routines from map file
        Map<String, Long> segmentOffsets = new HashMap<>();
        List<String[]> routines = new ArrayList<>(); // name, seg, startOffset, endOffset

        Pattern segPattern = Pattern.compile("^(\\w+)\\s+(CODE|DATA|STACK)\\s+([0-9a-fA-F]+)(?:\\s+default)?$");
        Pattern entryPattern = Pattern.compile("^(\\w+):\\s+(\\w+)\\s+(NEAR|FAR)\\s+([0-9a-fA-F]+)-([0-9a-fA-F]+)");

        BufferedReader reader = new BufferedReader(new FileReader(mapFile));
        String line;
        while ((line = reader.readLine()) != null) {
            line = line.trim();
            if (line.isEmpty() || line.startsWith("#")) continue;

            Matcher segMatch = segPattern.matcher(line);
            if (segMatch.find()) {
                segmentOffsets.put(segMatch.group(1), Long.parseLong(segMatch.group(3), 16));
                continue;
            }

            Matcher entryMatch = entryPattern.matcher(line);
            if (entryMatch.find()) {
                String name = entryMatch.group(1);
                String seg = entryMatch.group(2);
                String startOff = entryMatch.group(4);
                String endOff = entryMatch.group(5);
                // Only process seg001, seg002, seg003
                if (seg.equals("seg001") || seg.equals("seg002") || seg.equals("seg003")) {
                    routines.add(new String[]{name, seg, startOff, endOff});
                }
            }
        }
        reader.close();

        println("Found " + routines.size() + " routines in seg001/seg002/seg003");
        println("Segment offsets: " + segmentOffsets);

        // Determine image base from first memory block
        Memory mem = currentProgram.getMemory();
        MemoryBlock[] blocks = mem.getBlocks();
        long imageBaseSeg = -1;
        for (MemoryBlock block : blocks) {
            if (block.isInitialized()) {
                Address start = block.getStart();
                String addrStr = start.toString();
                if (addrStr.contains(":")) {
                    String segPart = addrStr.split(":")[0];
                    imageBaseSeg = Long.parseLong(segPart, 16);
                } else {
                    imageBaseSeg = start.getOffset() >> 4;
                }
                break;
            }
        }

        if (imageBaseSeg < 0) {
            println("ERROR: Could not determine image base");
            return;
        }
        println("Image base (paragraph): 0x" + Long.toHexString(imageBaseSeg));

        AddressFactory addrFactory = currentProgram.getAddressFactory();
        Listing listing = currentProgram.getListing();

        int disassembled = 0;
        int alreadyDone = 0;
        int errors = 0;

        for (String[] r : routines) {
            String name = r[0];
            String seg = r[1];
            long startOff = Long.parseLong(r[2], 16);
            long endOff = Long.parseLong(r[3], 16);

            Long segPara = segmentOffsets.get(seg);
            if (segPara == null) {
                println("WARNING: unknown segment '" + seg + "' for " + name);
                errors++;
                continue;
            }

            long segAddr = imageBaseSeg + segPara;
            String startAddrStr = String.format("%04x:%04x", segAddr, startOff);
            String endAddrStr = String.format("%04x:%04x", segAddr, endOff);

            Address startAddr;
            Address endAddr;
            try {
                startAddr = addrFactory.getAddress(startAddrStr);
                endAddr = addrFactory.getAddress(endAddrStr);
            } catch (Exception e) {
                println("WARNING: could not resolve address for " + name + " (" + startAddrStr + "): " + e.getMessage());
                errors++;
                continue;
            }

            if (startAddr == null || endAddr == null) {
                println("WARNING: null address for " + name);
                errors++;
                continue;
            }

            // Check if already disassembled
            Instruction instr = listing.getInstructionAt(startAddr);
            if (instr != null) {
                alreadyDone++;
                continue;
            }

            // Disassemble the range
            AddressSet addrSet = new AddressSet(startAddr, endAddr);
            DisassembleCommand cmd = new DisassembleCommand(startAddr, addrSet, true);
            boolean success = cmd.applyTo(currentProgram, monitor);

            if (success) {
                disassembled++;
                println("Disassembled: " + name + " at " + startAddrStr + " (" + (endOff - startOff + 1) + " bytes)");
            } else {
                println("FAILED: " + name + " at " + startAddrStr + ": " + cmd.getStatusMsg());
                errors++;
            }
        }

        println("\nDone!");
        println("  Newly disassembled: " + disassembled);
        println("  Already disassembled: " + alreadyDone);
        println("  Errors: " + errors);
        println("\nNow re-export the listing to update ghidra/egame.exe.txt");
    }
}
