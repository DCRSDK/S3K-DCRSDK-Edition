"""Verify the actual compiled Windows icon resources against the supplied image."""
from pathlib import Path
from io import BytesIO
import ctypes as C
from ctypes import wintypes as W
import struct
import sys
from PIL import Image

project = Path(__file__).resolve().parents[1]
exe = Path(sys.argv[1]).resolve()
source = Image.open(project / 'platform/win32/dcrsdk-icon.png').convert('RGBA')
kernel, user = C.WinDLL('kernel32', use_last_error=True), C.WinDLL('user32', use_last_error=True)
kernel.LoadLibraryExW.argtypes = [W.LPCWSTR, W.HANDLE, W.DWORD]
kernel.LoadLibraryExW.restype = W.HMODULE
kernel.FindResourceW.argtypes = [W.HMODULE, C.c_void_p, C.c_void_p]
kernel.FindResourceW.restype = C.c_void_p
kernel.SizeofResource.argtypes = [W.HMODULE, C.c_void_p]
kernel.SizeofResource.restype = W.DWORD
kernel.LoadResource.argtypes = [W.HMODULE, C.c_void_p]
kernel.LoadResource.restype = C.c_void_p
kernel.LockResource.argtypes = [C.c_void_p]
kernel.LockResource.restype = C.c_void_p
kernel.FreeLibrary.argtypes = [W.HMODULE]
user.LoadImageW.argtypes = [W.HINSTANCE, C.c_void_p, W.UINT, C.c_int, C.c_int, W.UINT]
user.LoadImageW.restype = W.HANDLE
user.DestroyIcon.argtypes = [W.HANDLE]
module = kernel.LoadLibraryExW(str(exe), None, 2)
assert module, C.get_last_error()
try:
    def resource(identifier, kind):
        found = kernel.FindResourceW(module, identifier, kind)
        assert found, (identifier, kind, C.get_last_error())
        data = kernel.LockResource(kernel.LoadResource(module, found))
        assert data
        return C.string_at(data, kernel.SizeofResource(module, found))
    group = resource(101, 14)
    reserved, kind, count = struct.unpack_from('<HHH', group)
    assert (reserved, kind, count) == (0, 1, 7)
    sizes = []
    for n in range(count):
        width, height, _, _, planes, bits, length, identifier = struct.unpack_from('<BBBBHHIH', group, 6 + 14 * n)
        width, height = width or 256, height or 256
        payload = resource(identifier, 3)
        assert len(payload) == length and planes == 1 and bits == 32
        image = Image.open(BytesIO(payload)).convert('RGBA')
        assert image.size == (width, height)
        assert image.tobytes() == source.resize(image.size, Image.Resampling.NEAREST).tobytes()
        sizes.append(width)
    assert sorted(sizes) == [16, 24, 32, 48, 64, 128, 256]
    for size in (16, 32):
        icon = user.LoadImageW(module, 101, 1, size, size, 0)
        assert icon, (size, C.get_last_error())
        assert user.DestroyIcon(icon)
finally:
    kernel.FreeLibrary(module)
print('PASS: all seven embedded icon sizes exactly match the supplied artwork; Windows loads both small and large icons')
