"""Compare raw streams, with no frame dumps on disk. Run from the project root."""
from pathlib import Path
from subprocess import Popen, PIPE
import sys,struct
def compare(frames,scenario):
    args = [str(frames),str(scenario),"raw"]
    with Popen(['build/test',*args], stdout=PIPE) as a, Popen(['ref/test',*args], stdout=PIPE) as b:
        for i in range(frames):
            x,y = a.stdout.read(12), b.stdout.read(12)
            if len(x)!=12 or x!=y:
                raise RuntimeError((scenario,i,'PC, ciclos o longitud de audio',x.hex(),y.hex()))
            pc,cycles,n=struct.unpack('III',x)
            for name,size in [('RAM',2048),('PPU',256*240*2),('PCM',2*n)]:
                x,y = a.stdout.read(size), b.stdout.read(size)
                if len(x)!=size or x!=y:
                    raise RuntimeError((scenario,i,name,hex(pc)))
        if a.wait() or b.wait(): raise RuntimeError("El proceso de prueba falló")
    print(f'{scenario:02d}   {frames:5d}   OK',flush=True)
cases = [(0,5200),(1,5100),(2,2400),(3,1800)]
if '--all' in sys.argv:
    cases += [(i,1150) for i in range(10,42)]
    cases += [(i,1450) for i in range(42,50)]
for scenario,n in cases:
    compare(n,scenario)
print('Total',sum(n for _,n in cases))
