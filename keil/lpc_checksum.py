# lpc_checksum.py - write the LPC17xx "valid user code" checksum into a .bin
# The boot ROM only starts the program if the first 8 vector words add up to 0.
# Usage: python lpc_checksum.py GameBox.bin
import struct
import sys

path = sys.argv[1]
data = bytearray(open(path, "rb").read())
words = list(struct.unpack("<8I", bytes(data[:32])))
check = (-sum(words[:7])) & 0xFFFFFFFF
data[28:32] = struct.pack("<I", check)
open(path, "wb").write(data)
print("LPC checksum 0x%08X written to %s" % (check, path))
