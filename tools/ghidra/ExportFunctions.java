// Headless post script: name library functions from libmatch.csv, then export
// functions.tsv and one decompiled file per function below the CRT.
// Args: <libmatch.csv> <out dir> <first CRT address> [funktionen.csv, to create what Ghidra missed]
// The program is in the repository re-funkflitzer-ghidra next to this one (docs/original.md). From this folder,
// after "uv run tools/ghidra.py sync" there:
//   analyzeHeadless ../re-funkflitzer-ghidra/project re-funkflitzer-ghidra -process rcracers.exe -noanalysis -readOnly
//     -scriptPath tools/ghidra -postScript ExportFunctions.java .local/analysis/libmatch.csv .local/analysis
//     0x4549a0 docs/funktionen.csv
//@category FunkFlitzer
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Data;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.SourceType;

import java.io.File;
import java.io.PrintWriter;
import java.nio.file.Files;
import java.util.ArrayList;
import java.util.LinkedHashSet;
import java.util.List;
import java.util.Set;

public class ExportFunctions extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        File out = new File(args[1]);
        long crtStart = Long.decode(args[2]);
        new File(out, "decomp").mkdirs();

        int named = 0;
        List<String> lines = Files.readAllLines(new File(args[0]).toPath());
        for (String line : lines.subList(1, lines.size())) {
            String[] c = line.split(",");
            if (!c[c.length - 1].equals("1")) {
                continue;
            }
            Address a = toAddr(Long.decode(c[0]));
            Function f = getFunctionAt(a);
            if (f == null && getFunctionContaining(a) == null) {
                disassemble(a);
                f = createFunction(a, null);
            }
            if (f != null) {
                String name = String.join(",", java.util.Arrays.copyOfRange(c, 2, c.length - 3));
                f.setName(name.replace(' ', '_'), SourceType.IMPORTED);
                named++;
            }
        }
        println("library names applied: " + named);

        if (args.length > 3) {
            for (String line : Files.readAllLines(new File(args[3]).toPath())) {
                String[] c = line.split(",");
                if (c.length > 3 && c[3].equals("spiel") && getFunctionAt(toAddr(Long.decode(c[0]))) == null) {
                    disassemble(toAddr(Long.decode(c[0])));
                    createFunction(toAddr(Long.decode(c[0])), null);
                }
            }
        }

        DecompInterface decompiler = new DecompInterface();
        decompiler.openProgram(currentProgram);
        try (PrintWriter tsv = new PrintWriter(new File(out, "functions.tsv"), "UTF-8")) {
            tsv.println("address\tsize\tname\tthunk\tcallers\tcallees\tstrings");
            for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
                monitor.checkCancelled();
                long entry = f.getEntryPoint().getOffset();
                Set<String> strings = new LinkedHashSet<>();
                for (Instruction i : currentProgram.getListing().getInstructions(f.getBody(), true)) {
                    for (Reference r : i.getReferencesFrom()) {
                        Data d = getDataAt(r.getToAddress());
                        if (d != null && d.hasStringValue()) {
                            String s = d.getDefaultValueRepresentation();
                            strings.add(s.length() > 80 ? s.substring(0, 80) : s);
                        }
                    }
                }
                tsv.println(String.format("0x%08x\t%d\t%s\t%b\t%d\t%d\t%s", entry,
                        f.getBody().getNumAddresses(), f.getName(true), f.isThunk(),
                        f.getCallingFunctions(monitor).size(), f.getCalledFunctions(monitor).size(),
                        String.join(" | ", strings).replace('\t', ' ')));
                if (entry < crtStart) {
                    var result = decompiler.decompileFunction(f, 30, monitor);
                    if (result.decompileCompleted()) {
                        try (PrintWriter c = new PrintWriter(
                                new File(out, String.format("decomp/%08x.c", entry)), "UTF-8")) {
                            c.print(result.getDecompiledFunction().getC());
                        }
                    }
                }
            }
        } finally {
            decompiler.dispose();
        }
    }
}
