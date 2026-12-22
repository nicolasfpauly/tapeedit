import struct,wave
with wave.open('kick.wav','wb') as w:
 w.setparams((2,2,44100,0,'NONE',''))
 w.writeframes(b''.join(struct.pack('<hh',i,-i+2000) for i in range(4096)))
def chunk(tag,x):return tag+struct.pack('>I',len(x))+x
d=b'AIFF'+chunk(b'COMM',struct.pack('>hIh',1,4800,24)+bytes.fromhex('400ebb80000000000000'))+chunk(b'SSND',bytes(8)+bytes.fromhex('c00000')*4800)
open('pad.aif','wb').write(chunk(b'FORM',d))
open('trunc.aif','wb').write(chunk(b'FORM',d)[:-32])
open('bad.wav','wb').write(bytes(90))
