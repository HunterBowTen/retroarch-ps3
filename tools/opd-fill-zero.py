import struct
import sys

SHT_PROGBITS = 1
COMPACT_DESCRIPTOR_SIZE = 8
TRAP_INSTRUCTION = 0x7FE00008


def read_sections(data):
    if data[:4] != b"\x7fELF" or data[4] != 2 or data[5] != 2:
        raise ValueError("not a big-endian ELF64 file")
    shoff = struct.unpack_from(">Q", data, 0x28)[0]
    shentsize, shnum, shstrndx = struct.unpack_from(">HHH", data, 0x3A)
    headers = []
    for index in range(shnum):
        base = shoff + index * shentsize
        name, kind, flags, addr, offset, size, link, info, align, entsize = struct.unpack_from(
            ">IIQQQQIIQQ", data, base)
        headers.append({"name": name, "type": kind, "addr": addr, "offset": offset, "size": size, "align": align})
    names = headers[shstrndx]
    for header in headers:
        start = names["offset"] + header["name"]
        header["name"] = data[start:data.index(b"\0", start)].decode()
    return headers


CODE_SECTIONS = (".init", ".text", ".fini", ".sceStub.text")


def executable_range(sections):
    code = [s for s in sections if s["name"] in CODE_SECTIONS and s["size"]]
    return min(s["addr"] for s in code), max(s["addr"] + s["size"] for s in code)


def find_trap(data, sections):
    text = next((s for s in sections if s["name"] == ".text" and s["size"]), None)
    if text is None:
        return None
    for offset in range(text["offset"], text["offset"] + text["size"] - 3, 4):
        if struct.unpack_from(">I", data, offset)[0] == TRAP_INSTRUCTION:
            return text["addr"] + offset - text["offset"]
    return None


def fill_zero_descriptors(path):
    data = bytearray(open(path, "rb").read())
    sections = read_sections(data)
    opd = next((s for s in sections if s["name"] == ".opd" and s["type"] == SHT_PROGBITS), None)
    if opd is None or opd["size"] == 0:
        return "no .opd"
    if opd["align"] >= 8 or opd["size"] % COMPACT_DESCRIPTOR_SIZE:
        return "not compact .opd, left unchanged"
    code_start, code_end = executable_range(sections)
    slots = range(opd["offset"], opd["offset"] + opd["size"], COMPACT_DESCRIPTOR_SIZE)
    entries = [(slot, struct.unpack_from(">II", data, slot)) for slot in slots]
    valid = [entry for _, entry in entries if code_start <= entry[0] < code_end and entry[0] % 4 == 0]
    if not valid:
        raise ValueError(".opd has no descriptor inside the code range")
    trap = find_trap(data, sections)
    replacement = (trap, valid[0][1]) if trap is not None else valid[0]
    target = "a trap instruction" if trap is not None else "the first valid function"
    filled = 0
    for slot, (address, toc) in entries:
        if address == 0:
            struct.pack_into(">II", data, slot, replacement[0], replacement[1])
            filled += 1
    outside = sum(1 for _, (a, _) in entries if a and not (code_start <= a < code_end))
    if filled:
        open(path, "wb").write(data)
    return (f"{filled} of {len(entries)} zero descriptors filled with 0x{replacement[0]:x} ({target}), "
            f"{outside} outside the code range")


def main():
    if len(sys.argv) != 2:
        print("usage: opd-fill-zero.py ELF", file=sys.stderr)
        return 2
    try:
        print(f"opd-fill-zero: {sys.argv[1]}: {fill_zero_descriptors(sys.argv[1])}")
    except (OSError, ValueError, struct.error) as error:
        print(f"opd-fill-zero: {sys.argv[1]}: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
