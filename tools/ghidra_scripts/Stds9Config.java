// Apply a module's generated Ghidra input (written by tools/delink from the
// committed config and the binary's own tables) to the current program.
//
// Arguments: <input.json> <phase>
//   phase "pre"  (as -preScript, before auto-analysis):
//                split memory blocks into the linker's section groups (made
//                executable where code runs from data), and disassemble the
//                code seeds so analysis starts from them.
//   phase "post" (as -postScript, after auto-analysis):
//                make every orphaned run of instructions in the objects a
//                function (the delinker only relocates inside functions),
//                make every .reloc site an address: in an instruction, a
//                reference on the operand that encodes it; elsewhere, a
//                pointer (the delinker only relocates what Ghidra knows is
//                an address); then set every symbol name the objects carry.
//
// Input:
//   { "blocks":   [ { "at": "0x…", "name": ".text$x", "execute": false }, … ],
//     "code_ranges": [ [ "0x…", "0x…" ], … ],   (inclusive)
//     "code":     [ "0x…", … ],
//     "relocs":   [ "0x…", … ],
//     "symbols":  [ { "at": "0x…", "name": "…" }, … ] }
//
//@category STDS9

import java.io.FileReader;
import java.io.Reader;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.HashSet;
import java.util.List;
import java.util.Map;
import java.util.Set;

import com.google.gson.JsonArray;
import com.google.gson.JsonElement;
import com.google.gson.JsonObject;
import com.google.gson.JsonParser;

import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.app.util.headless.HeadlessScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressSet;
import ghidra.program.model.data.PointerDataType;
import ghidra.program.model.listing.CodeUnit;
import ghidra.program.model.listing.Data;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.listing.Listing;
import ghidra.program.model.listing.Function;
import ghidra.program.model.mem.Memory;
import ghidra.program.model.mem.MemoryBlock;
import ghidra.program.model.scalar.Scalar;
import ghidra.program.model.symbol.Namespace;
import ghidra.program.model.symbol.RefType;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.ReferenceManager;
import ghidra.program.model.symbol.SourceType;
import ghidra.program.model.symbol.Symbol;
import ghidra.program.model.symbol.SymbolTable;
import ghidra.program.model.symbol.SymbolType;

public class Stds9Config extends HeadlessScript {

	@Override
	public void run() throws Exception {
		String[] args = getScriptArgs();
		if (args.length != 2) {
			throw new IllegalArgumentException("usage: Stds9Config.java <input.json> <pre|post>");
		}
		JsonObject in;
		try (Reader r = new FileReader(args[0])) {
			in = JsonParser.parseReader(r).getAsJsonObject();
		}
		switch (args[1]) {
			case "pre":
				splitBlocks(in.getAsJsonArray("blocks"));
				seedCode(in.getAsJsonArray("code"));
				break;
			case "post":
				adoptOrphans(in.getAsJsonArray("code_ranges"));
				markRelocations(in.getAsJsonArray("relocs"));
				nameSymbols(in.getAsJsonArray("symbols"));
				break;
			default:
				throw new IllegalArgumentException("unknown phase " + args[1]);
		}
	}

	private Address addr(JsonElement e) {
		return toAddr(Long.decode(e.getAsString()));
	}

	private void splitBlocks(JsonArray blocks) throws Exception {
		Memory mem = currentProgram.getMemory();
		for (JsonElement e : blocks) {
			JsonObject b = e.getAsJsonObject();
			Address at = addr(b.get("at"));
			String name = b.get("name").getAsString();
			MemoryBlock block = mem.getBlock(at);
			if (block == null) {
				throw new RuntimeException("no memory block at " + at);
			}
			if (!block.getStart().equals(at)) {
				mem.split(block, at);
				block = mem.getBlock(at);
			}
			block.setName(name);
			if (b.get("execute").getAsBoolean()) {
				block.setExecute(true);
			}
		}
		for (MemoryBlock b : mem.getBlocks()) {
			println("STDS9 block " + b.getName() + " " + b.getStart() + "-" + b.getEnd() +
				(b.isInitialized() ? "" : " (uninitialized)"));
		}
	}

	private void seedCode(JsonArray code) {
		AddressSet set = new AddressSet();
		for (JsonElement e : code) {
			set.add(addr(e));
		}
		DisassembleCommand cmd = new DisassembleCommand(set, null, true);
		cmd.applyTo(currentProgram, monitor);
		int made = 0;
		for (JsonElement e : code) {
			Address a = addr(e);
			if (getFunctionAt(a) == null && getInstructionAt(a) != null && createFunction(a, null) != null) {
				made++;
			}
		}
		println("STDS9 seeded " + code.size() + " code addresses, " + made + " new functions");
	}

	private void adoptOrphans(JsonArray ranges) {
		AddressSet set = new AddressSet();
		for (JsonElement e : ranges) {
			JsonArray r = e.getAsJsonArray();
			set.add(addr(r.get(0)), addr(r.get(1)));
		}
		int made = 0;
		for (Instruction ins : currentProgram.getListing().getInstructions(set, true)) {
			if (getFunctionContaining(ins.getAddress()) == null && createFunction(ins.getAddress(), null) != null) {
				made++;
			}
		}
		println("STDS9 " + made + " functions made from orphaned instructions");
	}

	private void markRelocations(JsonArray relocs) throws Exception {
		Listing listing = currentProgram.getListing();
		Memory mem = currentProgram.getMemory();
		int refs = 0, ptrs = 0, labels = 0;
		for (JsonElement e : relocs) {
			Address a = addr(e);
			long target = mem.getInt(a) & 0xFFFFFFFFL;
			if (labelTarget(target)) {
				labels++;
			}
			Instruction ins = listing.getInstructionContaining(a);
			if (ins != null) {
				if (addOperandReference(ins, target)) {
					refs++;
				}
				continue;
			}
			Data d = listing.getDataContaining(a);
			if (d != null && d.isDefined()) {
				Data c = d.getPrimitiveAt((int) a.subtract(d.getAddress()));
				if (c != null && c.isPointer() && c.getAddress().equals(a)) {
					continue;
				}
			}
			clearListing(a, a.add(3));
			createData(a, PointerDataType.dataType);
			ptrs++;
		}
		println("STDS9 " + relocs.size() + " .reloc sites: " + refs + " operand references made primary, " +
			ptrs + " pointers typed, " + labels + " targets labelled");
	}

	/**
	 * The delinker expresses a target as (symbol at the start of the code
	 * unit holding it) + offset, and drops the relocation when that start has
	 * no symbol: e.g. a pointer one byte into a string, or self-modifying
	 * code patching an operand inside an instruction. Label such starts.
	 */
	private boolean labelTarget(long target) throws Exception {
		Address t = toAddr(target);
		if (!currentProgram.getMemory().contains(t)) {
			return false;
		}
		CodeUnit cu = currentProgram.getListing().getCodeUnitContaining(t);
		Address start = cu == null ? t : cu.getMinAddress();
		SymbolTable st = currentProgram.getSymbolTable();
		if (st.getPrimarySymbol(start) != null) {
			return false;
		}
		String prefix = cu instanceof Instruction ? "loc_" : "dat_";
		st.createLabel(start, prefix + start.toString(false), SourceType.USER_DEFINED);
		return true;
	}

	/**
	 * Make the operand of ins whose encoding holds target refer to it, as its
	 * primary reference. Analysis often gives such an operand a computed
	 * reference instead (e.g. [ECX + table] to the element ECX selects), and
	 * the delinker only relocates the operand's primary reference.
	 */
	private boolean addOperandReference(Instruction ins, long target) {
		ReferenceManager rm = currentProgram.getReferenceManager();
		for (Reference r : ins.getReferencesFrom()) {
			if (r.getToAddress().getOffset() == target) {
				if (r.isPrimary()) {
					return false;
				}
				rm.setPrimary(r, true);
				return true;
			}
		}
		for (int i = 0; i < ins.getNumOperands(); i++) {
			for (Object o : ins.getOpObjects(i)) {
				if (o instanceof Scalar && ((Scalar) o).getUnsignedValue() == target) {
					Reference r = rm.addMemoryReference(ins.getAddress(), toAddr(target), RefType.DATA,
						SourceType.USER_DEFINED, i);
					rm.setPrimary(r, true);
					return true;
				}
			}
		}
		println("STDS9 no operand of " + ins + " at " + ins.getAddress() + " encodes " + Long.toHexString(target));
		return false;
	}

	private void nameSymbols(JsonArray symbols) throws Exception {
		SymbolTable st = currentProgram.getSymbolTable();
		Namespace global = currentProgram.getGlobalNamespace();
		for (JsonElement e : symbols) {
			JsonObject s = e.getAsJsonObject();
			Address at = addr(s.get("at"));
			String name = s.get("name").getAsString();
			Function f = getFunctionAt(at);
			Symbol same = null;
			for (Symbol x : st.getSymbols(at)) {
				if (x.getName().equals(name) && (f == null || !x.equals(f.getSymbol()))) {
					same = x;
				}
			}
			if (f != null) {
				if (same != null) {
					same.delete();  // the function's own symbol takes the name
				}
				if (f.isThunk()) {
					f.setThunkedFunction(null);
				}
				f.setParentNamespace(global);
				f.setName(name, SourceType.USER_DEFINED);
			}
			else {
				Symbol sym = same;
				if (sym == null) {
					sym = st.createLabel(at, name, global, SourceType.USER_DEFINED);
				}
				else {
					sym.setNamespace(global);
				}
				sym.setPrimary();
			}
		}
		// Ghidra may have put a name on more than one address (one of ours,
		// or copies of an inline function it named itself); the delinker
		// needs each name once.
		Set<String> assigned = new HashSet<>();
		Map<String, Address> owner = new HashMap<>();
		for (JsonElement e : symbols) {
			JsonObject s = e.getAsJsonObject();
			assigned.add(s.get("name").getAsString());
			owner.put(s.get("name").getAsString(), addr(s.get("at")));
		}
		int renamed = 0;
		List<Symbol> clash = new ArrayList<>();
		Map<String, Address> first = new HashMap<>(owner);
		for (Symbol sym : st.getAllSymbols(false)) {
			if (sym.isDynamic() || !sym.getAddress().isMemoryAddress() || sym.getSymbolType() == SymbolType.NAMESPACE
					|| sym.getSymbolType() == SymbolType.CLASS
					|| sym.getSymbolType() == SymbolType.LIBRARY) {
				continue;
			}
			Address had = first.putIfAbsent(sym.getName(), sym.getAddress());
			if (had != null && !had.equals(sym.getAddress())) {
				clash.add(sym);
			}
		}
		for (Symbol sym : clash) {
			sym.setName(sym.getName() + "$" + sym.getAddress().toString(false), SourceType.USER_DEFINED);
			renamed++;
		}
		println("STDS9 named " + symbols.size() + " symbols, renamed " + renamed + " clashing ones");
	}
}
