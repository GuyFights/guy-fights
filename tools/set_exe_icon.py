"""Puts the game's icon (icon.ico, the C++ game's own) into an exported GuyFights.exe, so Explorer, the taskbar and shortcuts show it.

    python tools/set_exe_icon.py build/export/windows-menus-7/GuyFights.exe

Godot would do this with rcedit; this does the same with the Windows API alone (no download). Run it after each Windows export.
"""
import ctypes
import pathlib
import struct
import sys

RT_ICON, RT_GROUP_ICON = 3, 14
ROOT = pathlib.Path(__file__).resolve().parent.parent


def main() -> int:
    if len(sys.argv) != 2:
        print(__doc__)
        return 2
    exe = pathlib.Path(sys.argv[1]).resolve()
    data = (ROOT / "icon.ico").read_bytes()
    count = struct.unpack("<H", data[4:6])[0]
    kernel = ctypes.windll.kernel32
    kernel.BeginUpdateResourceW.restype = ctypes.c_void_p
    kernel.BeginUpdateResourceW.argtypes = [ctypes.c_wchar_p, ctypes.c_bool]
    kernel.UpdateResourceW.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_ushort, ctypes.c_void_p, ctypes.c_ulong]
    kernel.EndUpdateResourceW.argtypes = [ctypes.c_void_p, ctypes.c_bool]
    handle = kernel.BeginUpdateResourceW(str(exe), False)
    if not handle:
        print("could not open", exe)
        return 1
    group = struct.pack("<HHH", 0, 1, count)
    for i in range(count):
        w, h, colors, reserved, planes, bits, size, offset = struct.unpack("<BBBBHHII", data[6 + i * 16:22 + i * 16])
        image = data[offset:offset + size]
        buffer = ctypes.create_string_buffer(image, len(image))
        if not kernel.UpdateResourceW(handle, RT_ICON, i + 1, 1033, buffer, len(image)):
            kernel.EndUpdateResourceW(handle, True)
            print("could not write picture", i)
            return 1
        group += struct.pack("<BBBBHHIH", w, h, colors, reserved, planes, bits, size, i + 1)
    buffer = ctypes.create_string_buffer(group, len(group))
    # the group is named 1, as in the C++ game's resource file; an icon the template already had is replaced
    if not kernel.UpdateResourceW(handle, RT_GROUP_ICON, 1, 1033, buffer, len(group)) or not kernel.EndUpdateResourceW(handle, False):
        print("could not finish")
        return 1
    print("icon set:", exe)
    return 0


if __name__ == "__main__":
    sys.exit(main())
