"""reccmp with two measurement artefacts removed. The installed package is not changed.

1. Constants such as 0xffffff or 0xcc0020 that reccmp reads as addresses in the original: a value that
   our EXE (linked with relocations) holds in the same function without a relocation is a constant.
   It is then shown as a number on both sides, so a different number is still a difference.
2. Functions the original linker folded into one (empty functions at 0x4033d0): a call to another of our
   functions counts as the annotated one only if both have identical code, call targets included.
3. Loop bounds: "cmp reg, address in or behind an array" is named after whatever the linker put there. It is the
   same if both addresses lie at the same offset behind the same variable.
"""

import difflib
import re

from capstone import CS_ARCH_X86, CS_MODE_32, Cs
from capstone.x86 import X86_GRP_BRANCH_RELATIVE

from reccmp.compare import Compare
from reccmp.types import EntityType, ImageId


def disasm(raw, address):
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    md.detail = True
    return md.disasm(raw, address)


def constants(raw, address, relocations):
    """32-bit operands of this code that carry no relocation, minus values that also appear relocated."""
    plain, relocated = set(), set()
    for ins in disasm(raw, address):
        if ins.group(X86_GRP_BRANCH_RELATIVE):
            continue
        for offset, size in ((ins.imm_offset, ins.imm_size), (ins.disp_offset, ins.disp_size)):
            if size == 4:
                value = int.from_bytes(ins.bytes[offset : offset + 4], "little")
                (relocated if ins.address + offset in relocations else plain).add(value)
    return plain - relocated


def code_key(raw, address):
    """Equal for two functions only if they do the same: jumps inside are relative, everything else absolute."""
    key = []
    for ins in disasm(raw, address):
        operands = ins.op_str
        if ins.group(X86_GRP_BRANCH_RELATIVE):
            target = int(operands, 16)
            if address <= target < address + len(raw):
                operands = f"+{target - address:#x}"
        key.append((ins.mnemonic, operands))
    return tuple(key)


def aliases(functions):
    """{address of an unmatched function: addresses of the matched functions with the same code}.

    functions is (address, code, matched); code is None where it is unknown."""
    matched = {}
    for address, code, is_matched in functions:
        if is_matched and code:
            matched.setdefault(code, []).append(address)
    return {address: matched[code] for address, code, is_matched in functions if not is_matched and code in matched}


def same_bound(ours, theirs, variables):
    """variables is (original address, our address, size)."""
    return any(theirs - orig == ours - new and 0 <= ours - new <= size + 0x400 for orig, new, size in variables)


def bounds(orig_asm, recomp_asm, values, variables):
    """Give our loop bound the original's text where both mean the same place. values maps
    (side, instruction address) to the immediate of a cmp."""
    mask = lambda asm: [re.sub(r"^(cmp \w+, ).*", r"\1?", text) for _, text in asm]
    out = list(recomp_asm)
    for i, j, length in difflib.SequenceMatcher(None, mask(orig_asm), mask(recomp_asm), autojunk=False).get_matching_blocks():
        for k in range(length):
            (orig_address, text), (address, ours) = orig_asm[i + k], recomp_asm[j + k]
            if text != ours and (0, orig_address) in values and (1, address) in values:
                if same_bound(values[1, address], values[0, orig_address], variables):
                    out[j + k] = (address, text)
    return out


def operands(raw, address):
    """(instruction, 32-bit value) of every immediate, branch targets included."""
    for ins in disasm(raw, address):
        if ins.group(X86_GRP_BRANCH_RELATIVE):
            yield ins, int(ins.op_str, 16)
        elif ins.imm_size == 4:
            yield ins, int.from_bytes(ins.bytes[ins.imm_offset : ins.imm_offset + 4], "little")


def load(target):
    """A reccmp Compare of the target with the corrections in place."""
    compare = Compare.from_target(target)
    orig, recomp = compare.orig_bin, compare.recomp_bin
    comparator = compare.function_comparator
    functions, origin = [], {}
    for entity in compare.get_all():
        if entity.entity_type == EntityType.FUNCTION and entity.recomp_addr is not None:
            size = entity.size(ImageId.RECOMP)
            code = code_key(recomp.read(entity.recomp_addr, size), entity.recomp_addr) if size else None
            matched = entity.orig_addr is not None and not entity.get("stub")
            functions.append((entity.recomp_addr, code, matched))
            if matched:
                origin[entity.recomp_addr] = entity.orig_addr
    folded = aliases(functions)
    variables = [
        (v.orig_addr, v.recomp_addr, v.any_size(ImageId.RECOMP))
        for v in compare.get_variables()
        if v.any_size(ImageId.RECOMP)
    ]

    current, stand_in, cmps = set(), {}, {}  # of the function being compared
    for side in (comparator.orig_sanitize, comparator.recomp_sanitize):
        side.addr_test = lambda value, operand, test=side.addr_test: value not in current and test(value, operand)
        side.name_lookup = lambda value, test=side.name_lookup, **kw: None if value in current else test(value, **kw)
    lookup = comparator.recomp_sanitize.name_lookup
    comparator.recomp_sanitize.name_lookup = lambda value, **kw: lookup(stand_in.get(value, value), **kw)

    original, assembly = comparator.compare_function, comparator._compare_function_assembly

    def compare_function(match):
        current.clear()
        stand_in.clear()
        cmps.clear()
        size = match.size(ImageId.RECOMP) or match.size(ImageId.ORIG)
        raw = recomp.read(match.recomp_addr, size)
        current.update(constants(raw, match.recomp_addr, recomp.relocations))
        theirs = orig.read(match.orig_addr, match.size(ImageId.ORIG) or size)
        called = set()
        for side, (code, address) in enumerate(((theirs, match.orig_addr), (raw, match.recomp_addr))):
            for ins, value in operands(code, address):
                if side == 0:
                    called.add(value)
                if ins.mnemonic == "cmp":
                    cmps[side, ins.address] = value
        for duplicate, candidates in folded.items():
            for candidate in candidates:
                if origin[candidate] in called:
                    stand_in[duplicate] = candidate
        return original(match)

    comparator.compare_function = compare_function
    comparator._compare_function_assembly = lambda a, b, split: assembly(a, bounds(a, b, cmps, variables), split)
    return compare
