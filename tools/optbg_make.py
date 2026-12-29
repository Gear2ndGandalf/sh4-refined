"""v3.103.0 OPTBG: a finished 32:9 picture -> options_door.dds (DXT1, full size and two half sizes).   optbg_make.py picture.png options_door.dds [work folder]
Builds tools\\optbg_dxt.c when its exe is not in the work folder. Prints the size, the error and what a zip makes of it."""
import sys, os, struct, subprocess, zlib
sys.dont_write_bytecode = True
import numpy as np
from PIL import Image
Image.MAX_IMAGE_PIXELS = None
H = os.path.dirname(os.path.abspath(__file__))
def encoder(work):
    exe = os.path.join(work, 'optbg_dxt.exe')
    if not os.path.exists(exe):
        bat = os.path.join(work, 'optbg_dxt.cmd')
        open(bat, 'w').write('@call "C:\\Program Files\\Microsoft Visual Studio\\2022\\Community\\VC\\Auxiliary\\Build\\vcvars64.bat" >nul 2>nul\n@cd /d "%~dp0"\n@cl /nologo /O2 /openmp /D_CRT_SECURE_NO_WARNINGS "' + os.path.join(H, 'optbg_dxt.c') + '" /Fooptbg_dxt.obj /Feoptbg_dxt.exe\n')
        subprocess.run(['cmd', '/c', bat], check=True)
    return exe
def main(src, out, work):
    a = np.asarray(Image.open(src).convert('RGB')).astype(np.float32) / 255; h, w = a.shape[:2]; exe = encoder(work); data = []
    assert w % 16 == 0 and h % 16 == 0 and abs(w / h - 32 / 9) < .01, (w, h)
    for l in range(3):
        if l: a = a.reshape(a.shape[0] // 2, 2, a.shape[1] // 2, 2, 3).mean((1, 3))
        f = [os.path.join(work, 'mk.' + x) for x in ('f32', 'dxt', 'dec')]; a.astype(np.float32).tofile(f[0])
        subprocess.run([exe, f[0], str(a.shape[1]), str(a.shape[0]), f[1], f[2]], check=True, creationflags=0x4000, env=dict(os.environ, OMP_NUM_THREADS='12'))
        e = (np.fromfile(f[2], np.float32).reshape(a.shape) - a) * 255; k = 16
        m = e[:a.shape[0] // k * k, :a.shape[1] // k * k].reshape(a.shape[0] // k, k, a.shape[1] // k, k, 3).mean((1, 3))
        print('%5d x %4d: error of a pixel %.2f, of a 16 x 16 patch %.3f (most %.2f) of 255' % (a.shape[1], a.shape[0], np.sqrt((e ** 2).mean()), np.sqrt((m ** 2).mean()), np.abs(m).max()))
        data.append(open(f[1], 'rb').read()); [os.remove(x) for x in f]
    hd = [0x20534444, 124, 0x000A1007, h, w, len(data[0]), 0, 3] + [0] * 11 + [32, 4, 0x31545844, 0, 0, 0, 0, 0, 0x401008, 0, 0, 0, 0]
    blob = struct.pack('<32I', *hd) + b''.join(data); open(out, 'wb').write(blob)
    print(out, '%.2f MB, zipped %.2f MB' % (len(blob) / 1048576, len(zlib.compress(blob, 9)) / 1048576))
if __name__ == '__main__': main(sys.argv[1], sys.argv[2], sys.argv[3] if len(sys.argv) > 3 else os.path.dirname(os.path.abspath(sys.argv[2])))
