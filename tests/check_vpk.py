"""Verify the structure of a built VPK. This does not replace a device test."""
import hashlib
import struct
import sys
import zipfile


def read_sfo(data):
    magic, _, keys, values, count = struct.unpack_from("<4sIIII", data)
    assert magic == b"\0PSF", "param.sfo has a bad header"
    result = {}
    for i in range(count):
        key, fmt, length, _, value = struct.unpack_from("<HHIII", data, 20 + 16 * i)
        start = keys + key
        name = data[start:data.index(b"\0", start)].decode()
        raw = data[values + value:values + value + length]
        result[name] = (struct.unpack("<I", raw)[0] if fmt == 0x0404
                        else raw.rstrip(b"\0").decode())
    return result


path = sys.argv[1]
with open(path, "rb") as f:
    print("sha256", hashlib.sha256(f.read()).hexdigest())
with zipfile.ZipFile(path) as vpk:
    assert vpk.testzip() is None, "archive has a corrupt entry"
    for info in vpk.infolist():
        print(f"{info.file_size:>9}  {info.filename}")
    sfo = read_sfo(vpk.read("sce_sys/param.sfo"))
    eboot = vpk.read("eboot.bin")
for key, value in sorted(sfo.items()):
    print(f"{key} = {value}")
assert sfo["TITLE_ID"] == "VSHL00001", "unexpected title ID"
assert sfo["CATEGORY"].startswith("gd"), "not an application package"
assert eboot[:4] == b"SCE\0", "eboot.bin is not a SELF"
print("VPK structure OK")
