// Import the labels of map/start.map, egame.map or end.map into Ghidra
// (import the unpacked original, bin/*.exe, first)
// Run this from Ghidra's Script Manager (Window > Script Manager > Run)
// Place this file in your ghidra_scripts directory
//
//@category F15SE2
//@description Import function and variable names from map/*.map

import ghidra.app.script.GhidraScript;
import ghidra.program.model.symbol.*;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.mem.*;

import java.io.*;
import java.util.*;
import java.util.regex.*;

public class ghidra_import_map extends GhidraScript {

    // Segment paragraph offsets (relative to load module start)
    private Map<String, Long> segmentOffsets = new HashMap<>();

    @Override
    public void run() throws Exception {
        File mapFile = askFile("Select map/*.map", "Open");
        if (mapFile == null) {
            println("No file selected, aborting");
            return;
        }

        println("Loading map from: " + mapFile.getAbsolutePath());

        // Parse the map file
        List<String[]> routines = new ArrayList<>();  // name, seg, offset, type
        List<String[]> variables = new ArrayList<>(); // name, seg, offset

        BufferedReader reader = new BufferedReader(new FileReader(mapFile));
        String line;
        
        // Patterns
        Pattern segPattern = Pattern.compile("^(\\w+)\\s+(CODE|DATA|STACK)\\s+([0-9a-fA-F]+)(?:\\s+default)?$");
        Pattern entryPattern = Pattern.compile("^(\\w+):\\s+(\\w+)\\s+(NEAR|FAR|VAR)\\s+([0-9a-fA-F]+)");

        while ((line = reader.readLine()) != null) {
            line = line.trim();
            if (line.isEmpty() || line.startsWith("#")) continue;

            Matcher segMatch = segPattern.matcher(line);
            if (segMatch.find()) {
                String name = segMatch.group(1);
                long addr = Long.parseLong(segMatch.group(3), 16);
                segmentOffsets.put(name, addr);
                println("Segment: " + name + " = 0x" + Long.toHexString(addr));
                continue;
            }

            Matcher entryMatch = entryPattern.matcher(line);
            if (entryMatch.find()) {
                String name = entryMatch.group(1);
                String seg = entryMatch.group(2);
                String type = entryMatch.group(3);
                String offsetStr = entryMatch.group(4);
                // Take start of range (e.g., "0010-0146" -> "0010")
                if (offsetStr.contains("-")) {
                    offsetStr = offsetStr.split("-")[0];
                }
                if (type.equals("VAR")) {
                    variables.add(new String[]{name, seg, offsetStr});
                } else {
                    routines.add(new String[]{name, seg, offsetStr, type});
                }
            }
        }
        reader.close();

        println("Found " + routines.size() + " routines, " + variables.size() + " variables");

        // Print Ghidra memory blocks to help user verify
        Memory mem = currentProgram.getMemory();
        MemoryBlock[] blocks = mem.getBlocks();
        println("\nGhidra memory blocks:");
        long imageBaseSeg = -1;
        for (MemoryBlock block : blocks) {
            Address start = block.getStart();
            println("  " + block.getName() + ": " + start + " (size 0x" + Long.toHexString(block.getSize()) + ")");
            if (imageBaseSeg < 0 && block.isInitialized()) {
                // For segmented addresses, get the segment
                if (start.getAddressSpace().getName().contains("segment") || 
                    start.toString().contains(":")) {
                    // Segmented address like 1000:0000
                    imageBaseSeg = start.getOffset() >> 4;
                } else {
                    imageBaseSeg = start.getOffset() >> 4;
                }
            }
        }

        if (imageBaseSeg < 0) {
            println("ERROR: Could not determine image base");
            return;
        }
        println("\nImage base (paragraph): 0x" + Long.toHexString(imageBaseSeg));

        // Apply labels
        SymbolTable symTable = currentProgram.getSymbolTable();
        Listing listing = currentProgram.getListing();
        AddressFactory addrFactory = currentProgram.getAddressFactory();
        AddressSpace defaultSpace = addrFactory.getDefaultAddressSpace();

        int createdFuncs = 0, createdLabels = 0, errors = 0;

        for (String[] r : routines) {
            String name = r[0];
            String seg = r[1];
            long offset = Long.parseLong(r[2], 16);

            Long segPara = segmentOffsets.get(seg);
            if (segPara == null) {
                println("WARNING: unknown segment '" + seg + "' for " + name);
                errors++;
                continue;
            }

            long segAddr = imageBaseSeg + segPara;
            // Build address string like "1000:0010" and let Ghidra parse it
            String addrStr = String.format("%04x:%04x", segAddr, offset);
            Address addr;
            try {
                addr = currentProgram.getAddressFactory().getAddress(addrStr);
            } catch (Exception e) {
                // Fall back to flat address
                addr = defaultSpace.getAddress(segAddr * 16 + offset);
            }
            if (addr == null) {
                println("WARNING: could not resolve address " + addrStr + " for " + name);
                errors++;
                continue;
            }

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
        }

        for (String[] v : variables) {
            String name = v[0];
            String seg = v[1];
            long offset = Long.parseLong(v[2], 16);

            Long segPara = segmentOffsets.get(seg);
            if (segPara == null) continue;

            long segAddr = imageBaseSeg + segPara;
            String addrStr = String.format("%04x:%04x", segAddr, offset);
            Address addr;
            try {
                addr = currentProgram.getAddressFactory().getAddress(addrStr);
            } catch (Exception e) {
                addr = defaultSpace.getAddress(segAddr * 16 + offset);
            }
            if (addr == null) continue;

            try {
                symTable.createLabel(addr, name, SourceType.USER_DEFINED);
                createdLabels++;
            } catch (Exception e) {
                errors++;
            }
        }

        println("\nDone! Created " + createdFuncs + " functions, " + createdLabels + " labels, " + errors + " errors");
    }
}
