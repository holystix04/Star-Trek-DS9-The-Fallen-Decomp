// Delink address ranges of the current program into COFF objects.
//
// Arguments, processed in order (the delinker's DelinkProgram.java takes the
// same shape, but this one prints the exporter's messages and fails loudly):
//   /object <path.obj>          start a new object
//   /range <start>-<end>        add an inclusive address range to it
//   /block <name>               add a whole memory block to it
//   /export                     write the current object
//
//@category STDS9

import java.io.File;
import java.util.ArrayList;
import java.util.List;

import ghidra.app.plugin.core.analysis.AutoAnalysisManager;
import ghidra.app.services.Analyzer;
import ghidra.app.util.Option;
import ghidra.app.util.exporter.Exporter;
import ghidra.app.util.headless.HeadlessScript;
import ghidra.program.model.address.AddressFactory;
import ghidra.program.model.address.AddressSet;
import ghidra.program.model.listing.Program;
import ghidra.program.model.mem.MemoryBlock;
import ghidra.util.classfinder.ClassSearcher;

public class Stds9Delink extends HeadlessScript {
	private static final String EXPORTER = "COFF relocatable object";

	@Override
	public void run() throws Exception {
		String[] args = getScriptArgs();
		AddressFactory af = currentProgram.getAddressFactory();
		AddressSet set = new AddressSet();
		File out = null;
		int failures = 0;

		for (int i = 0; i < args.length; i++) {
			switch (args[i]) {
				case "/object":
					out = new File(args[++i]);
					set = new AddressSet();
					break;
				case "/range": {
					String[] p = args[++i].split("-");
					set.add(af.getAddressSet(af.getAddress(p[0]), af.getAddress(p[1])));
					break;
				}
				case "/block": {
					MemoryBlock b = currentProgram.getMemory().getBlock(args[++i]);
					if (b == null) {
						throw new RuntimeException("no memory block " + args[i]);
					}
					set.add(af.getAddressSet(b.getStart(), b.getEnd()));
					break;
				}
				case "/export":
					if (!export(out, set)) {
						failures++;
					}
					break;
				default:
					throw new RuntimeException("unknown argument " + args[i]);
			}
		}
		if (failures > 0) {
			throw new RuntimeException(failures + " object(s) failed to export");
		}
	}

	private boolean export(File out, AddressSet set) throws Exception {
		AutoAnalysisManager aam = AutoAnalysisManager.getAnalysisManager(currentProgram);
		Analyzer synth = aam.getAnalyzer("Relocation table synthesizer");
		if (synth == null) {
			throw new RuntimeException("the delinker extension is not loaded");
		}
		// A call through an import thunk must stay a call to the thunk's own
		// symbol, which the import library defines; not to Ghidra's external.
		currentProgram.getOptions(Program.ANALYSIS_PROPERTIES)
				.setBoolean(synth.getName() + ".Redirect thunks to targets", false);
		aam.initializeOptions();
		aam.scheduleOneTimeAnalysis(synth, set);
		aam.waitForAnalysis(null, getMonitor());

		Exporter exporter = null;
		for (Exporter e : ClassSearcher.getInstances(Exporter.class)) {
			if (e.getName().equals(EXPORTER)) {
				exporter = e;
			}
		}
		if (exporter == null) {
			throw new RuntimeException("no exporter named " + EXPORTER);
		}
		List<Option> options = new ArrayList<>(exporter.getOptions(() -> currentProgram));
		for (Option o : options) {
			switch (o.getName()) {
				case "Symbol name preference":
					// Names come from Stds9Config.java exactly as the objects
					// must carry them; no guessing at decoration.
					o.setValue(enumValue(o.getValue(), "PRIMARY"));
					break;
				case "Generate .comment section":
					o.setValue(false);
					break;
				case "Give dynamic symbols static visibility":
					// Auto-named functions and data are referenced across objects.
					o.setValue(false);
					break;
				case "Give symbols inside functions static visibility":
					// Labels and switch cases stay local, so they can't collide.
					o.setValue(true);
					break;
			}
		}
		exporter.setOptions(options);

		boolean ok = exporter.export(out, currentProgram, set, getMonitor());
		String messages = exporter.getMessageLog().toString().strip();
		if (!messages.isEmpty()) {
			println("STDS9 " + out.getName() + ": " + messages.replace("\n", "\nSTDS9   "));
		}
		println("STDS9 " + (ok ? "exported " : "FAILED ") + out + " (" + set.getNumAddresses() + " bytes)");
		return ok;
	}

	@SuppressWarnings({ "unchecked", "rawtypes" })
	private static Object enumValue(Object current, String name) {
		if (!(current instanceof Enum)) {
			throw new RuntimeException("expected an enum option, got " + current);
		}
		return Enum.valueOf((Class) ((Enum) current).getDeclaringClass(), name);
	}
}
