"""Round-trip the 34 stereo recordings used by Dustwake's local Wren sampler.
Use python "Pack Wren.py" after editing WAVs. Run from a copy of the source project.
"""
from pathlib import Path
import sys,struct,wave,io
base=Path(__file__).resolve().parent
bank=base.parents[1]/'Content'/'Performances'/'Wren.dwpcm'
labels=['Open']*5+['Cycle']*20+['Release','Street','Kiln']+['Catch']*4+['Reload']*2
def clip(i):return base/f'{i:02d} {labels[i]}.wav'
def pack():
 data=io.BytesIO()
 data.write(struct.pack('<4sII',b'DWC6',48000,len(labels)))
 for i in range(len(labels)):
  with wave.open(str(clip(i)),'rb') as f:
   assert (f.getframerate(),f.getnchannels(),f.getsampwidth())==(48000,2,2),clip(i)
   frames=f.getnframes()
   assert 0<frames<=96000,clip(i)
   pcm=f.readframes(frames)
   assert len(pcm)==4*frames
   data.write(struct.pack('<I',frames));data.write(pcm)
 return data.getvalue()
def unpack():
 source=io.BytesIO(bank.read_bytes())
 assert struct.unpack('<4sII',source.read(12))==(b'DWC6',48000,len(labels))
 for i in range(len(labels)):
  frames,=struct.unpack('<I',source.read(4))
  with wave.open(str(clip(i)),'wb') as f:
   f.setparams((2,2,48000,0,'NONE','NONE'));f.writeframes(source.read(frames*4))
 assert bank.read_bytes()==pack()
if __name__=='__main__':
 if '--extract' in sys.argv:
  if any(clip(i).exists() for i in range(len(labels))):sys.exit('Extract into an empty clip folder to preserve your edits.')
  unpack()
 elif '--verify' in sys.argv:assert bank.read_bytes()==pack()
 else:
  data=pack()
  temp=bank.with_suffix('.new')
  temp.write_bytes(data)
  temp.replace(bank)
 print('Verified 34 stereo recordings',bank)

