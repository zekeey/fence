"""Pack two locally compiled 64-bit Mach-O slices without an Apple SDK."""
import sys, struct, pathlib
data = bytearray(16384)
struct.pack_into(">II",data,0,0xcafebabe,2)
for i,filename in enumerate(sys.argv[1:3]):
    blob=pathlib.Path(filename).read_bytes()
    magic,cpu,subtype,typ=struct.unpack_from("<IIII",blob)
    assert magic==0xfeedfacf and typ==6 and cpu==[0x1000007,0x100000c][i]
    data.extend(bytes((-len(data))%16384))
    struct.pack_into(">IIIII",data,8+i*20,cpu,subtype,len(data),len(blob),14)
    data.extend(blob)
pathlib.Path(sys.argv[3]).write_bytes(data)
