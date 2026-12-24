"""Encode independent PCM8 loops; verify each reversible transform and LZ4 block."""
import ctypes
import numpy as np

library = ctypes.CDLL('/opt/homebrew/lib/liblz4.dylib')
library.LZ4_compress_HC.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_int,
                                  ctypes.c_int, ctypes.c_int]
library.LZ4_compress_HC.restype = ctypes.c_int
library.LZ4_decompress_safe.argtypes = [ctypes.c_void_p, ctypes.c_void_p,
                                      ctypes.c_int, ctypes.c_int]
library.LZ4_decompress_safe.restype = ctypes.c_int


def transform(data, period, predictor, layout):
    values = np.frombuffer(data, dtype=np.uint8).astype(np.int64)
    if predictor >= 5:
        values[period:] -= values[:-period].copy()
    order = predictor if predictor < 5 else int(predictor == 6)
    for _ in range(order):
        values[1:] -= values[:-1].copy()
    values = (values & 255).astype(np.uint8)
    if layout == 1:
        signed = values.view(np.int8).astype(np.int16)
        values = ((signed << 1) ^ (signed >> 7)).astype(np.uint8)
    if layout == 2:
        bits = ((values[:, None] >> np.arange(8)) & 1).T
        return np.packbits(bits, axis=1, bitorder='little').tobytes()
    return values.tobytes()


def inverse(data, period, predictor, layout):
    if layout == 2:
        planes = np.frombuffer(data, dtype=np.uint8).reshape(8, -1)
        bits = np.unpackbits(planes, axis=1, bitorder='little')
        values = np.sum(bits.T.astype(np.uint16) << np.arange(8), axis=1).astype(np.int64)
    else:
        values = np.frombuffer(data, dtype=np.uint8).astype(np.int64)
    if layout == 1:
        values = (values >> 1) ^ -(values & 1)
    order = predictor if predictor < 5 else int(predictor == 6)
    for _ in range(order):
        values = np.cumsum(values) & 255
    if predictor >= 5:
        for start in range(period, len(values), period):
            values[start:start + period] += values[start - period:start].copy()
    return (values & 255).astype(np.uint8).tobytes()


def encode_loop(data, period):
    # Bit 7 marks raw PCM8. Other records are independent raw LZ4 blocks.
    best = (data, 0, 128)
    compressed = ctypes.create_string_buffer(2048)
    decoded = ctypes.create_string_buffer(1024)
    for predictor in range(7):
        for layout in range(3):
            transformed = transform(data, period, predictor, layout)
            count = library.LZ4_compress_HC(transformed, compressed, len(data), 2048, 12)
            assert count > 0
            encoded = compressed.raw[:count]
            restored = library.LZ4_decompress_safe(encoded, decoded, count, len(data))
            assert restored == len(data)
            assert inverse(decoded.raw[:restored], period, predictor, layout) == data
            if count < len(best[0]):
                best = (encoded, predictor, layout)
    return best
