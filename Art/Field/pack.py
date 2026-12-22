"""Rebuild the Dustwake field bank from the numbered stereo masters."""
from pathlib import Path
import sys,struct,wave
folder=Path(__file__).resolve().parent
base=folder.parent/'Dustwake' if (folder.parent/'Dustwake').is_dir() else folder.parents[1]
dest=base/'Content/FieldTakes/Choir.dwpcm'
data=bytearray(struct.pack('<4sII',b'DWC8',48000,160))
for i in range(34,194):
 files=list((folder/'Masters').glob('%03d *.wav'%i))
 if len(files)!=1:raise ValueError(f'Expected one master for index {i}')
 with wave.open(str(files[0]),'rb')as clip:
  n=clip.getnframes()
  if (clip.getframerate(),clip.getnchannels(),clip.getsampwidth())!=(48000,2,2)or n<=0 or n>144000:raise ValueError(files[0].name)
  body=clip.readframes(n)
  if len(body)!=4*n:raise ValueError('Incomplete '+files[0].name)
  data+=struct.pack('<I',n)+body
if '--verify' in sys.argv:
 if dest.read_bytes()!=data:raise ValueError('Repack the edited recordings')
else:
 dest.parent.mkdir(parents=True,exist_ok=True)
 tmp=dest.with_suffix('.new')
 tmp.write_bytes(data)
 tmp.replace(dest)
print('Verified 160 stereo takes',len(data),'bytes')

