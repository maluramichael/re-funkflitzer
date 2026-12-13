"""uv run tools/test_compare.py: the corrections must not hide a different constant or a different call."""

from compare import aliases, code_key, constants, same_bound

# push 0xffffff; call outside; mov eax, [0x401000] (the operand at offset 11 is relocated)
CODE = bytes.fromhex("68ffffff00" "e800100000" "a100104000")

assert constants(CODE, 0x1000, {0x1000 + 11}) == {0xFFFFFF}
assert 0xFEFFFF not in constants(CODE, 0x1000, set())  # another number stays an address for reccmp
assert 0x401000 not in constants(CODE, 0x1000, {0x1000 + 11})  # a relocated operand is an address

# the same relative call at another place goes elsewhere
assert code_key(CODE, 0x1000) != code_key(CODE, 0x2000)
ret = code_key(b"\xc3", 0x10)
assert aliases([(0x10, ret, True), (0x20, code_key(b"\xc3", 0x20), False)]) == {0x20: [0x10]}
assert aliases([(0x10, ret, True), (0x20, code_key(b"\x40\xc3", 0x20), False)]) == {}  # other code
assert aliases([(0x10, ret, True), (0x30, ret, True)]) == {}  # matched functions keep their own name

# an array of 16 bytes at 0x500000 there, at 0x10000 here
variables = [(0x500000, 0x10000, 16)]
assert same_bound(0x10010, 0x500010, variables)  # behind the array on both sides
assert not same_bound(0x10014, 0x500010, variables)  # one element further is a different bound
assert not same_bound(0x10004, 0x500008, variables)  # another offset inside the array
print("ok")
