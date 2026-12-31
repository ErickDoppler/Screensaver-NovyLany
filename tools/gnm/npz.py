"""Read an .npz with the standard library only (no pickled objects are ever loaded)."""
import array
import ast
import struct
import zipfile


def load(path, key):
    """(shape, flat sequence)"""
    with zipfile.ZipFile(path) as z, z.open(key + '.npy') as f:
        assert f.read(6) == b'\x93NUMPY'
        major = f.read(2)[0]
        n = struct.unpack('<H' if major == 1 else '<I', f.read(2 if major == 1 else 4))[0]
        h = ast.literal_eval(f.read(n).decode('latin1'))
        d, shape = h['descr'], h['shape']
        assert not h['fortran_order']
        raw = f.read()
    if d[1] == 'U':
        w = int(d[2:]) * 4
        return shape, [raw[i:i + w].decode('utf-32-le').rstrip('\0') for i in range(0, len(raw), w)]
    a = array.array({'f4': 'f', 'f8': 'd', 'i4': 'i', 'i8': 'q'}[d[1:]])
    a.frombytes(raw)
    return shape, a
