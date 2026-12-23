"""Peak level of the sound a process sends to the default output device (Core Audio, by hand through ctypes)."""
import ctypes, uuid
from ctypes import wintypes as w
ole = ctypes.WinDLL('ole32')


def guid(s): return (ctypes.c_byte * 16).from_buffer_copy(uuid.UUID(s).bytes_le)
def call(o, slot, *a, types=()):
    """method `slot` of a COM object; raises on failure"""
    table = ctypes.cast(ctypes.cast(o, ctypes.POINTER(ctypes.c_void_p))[0], ctypes.POINTER(ctypes.c_void_p)); hr = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, *types)(table[slot])(o, *a)
    if hr < 0: raise OSError(f'COM {hr & 0xffffffff:#x}')
    return hr
P, G = ctypes.c_void_p, ctypes.c_void_p


class Meter:
    def __init__(s):
        ole.CoInitializeEx(None, 0); e, d, m = P(), P(), P()
        if ole.CoCreateInstance(guid('BCDE0395-E52F-467C-8E3D-C4579291692E'), None, 23, guid('A95664D2-9614-4F35-A746-DE8DB63617E6'), ctypes.byref(e)) < 0: raise OSError('no device enumerator')
        call(e, 4, 0, 0, ctypes.byref(d), types=(ctypes.c_int, ctypes.c_int, P))                                                        # GetDefaultAudioEndpoint
        call(d, 3, guid('77AA99A0-1BD6-484F-8BC7-2C654C9A9B6F'), 23, None, ctypes.byref(m), types=(G, w.DWORD, P, P)); s.m = m          # Activate(IAudioSessionManager2)
    def peak(s, pid):
        """0..1, or None when the process has no sound session"""
        e, n, best = P(), ctypes.c_int(), None; call(s.m, 5, ctypes.byref(e), types=(P,)); call(e, 3, ctypes.byref(n), types=(P,))
        for i in range(n.value):
            c, c2, q, p, v = P(), P(), P(), w.DWORD(), ctypes.c_float(); call(e, 4, i, ctypes.byref(c), types=(ctypes.c_int, P)); call(c, 0, guid('bfb7ff88-7239-4fc9-8fa2-07c950be9c6d'), ctypes.byref(c2), types=(G, P))
            call(c2, 14, ctypes.byref(p), types=(P,))
            if p.value == pid: call(c, 0, guid('C02216F6-8C67-4B5B-9D00-D008E73E0064'), ctypes.byref(q), types=(G, P)); call(q, 3, ctypes.byref(v), types=(P,)); best = max(best or 0.0, v.value); call(q, 2)
            call(c2, 2); call(c, 2)
        call(e, 2); return best
