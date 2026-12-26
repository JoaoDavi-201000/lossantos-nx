from pathlib import Path as P
import subprocess as sp,struct,tempfile,os
root=P(__file__).resolve().parent
def compile_filters():
 out=['// Generated locally by compile.py. Source shaders in filters11.','#pragma once','namespace gtav::video::shaders {']
 with tempfile.TemporaryDirectory() as t:
  for p in sorted(root.glob('*.frag'))+[root/'overlay.comp']:
   f=P(t)/(p.stem+'.dksh')
   sp.run([os.environ.get('UAM','/opt/devkitpro/tools/bin/uam'),'-s',p.suffix[1:],'-o',str(f),str(p)],check=True)
   data=f.read_bytes();glsl=p.read_bytes()
   assert data.startswith(b'DKSH') and (p.suffix=='.comp' or b'banjo-dk' in glsl)
   blob=struct.pack('<4I',0x334b4442,4,len(glsl),len(data))+glsl+data
   if p.suffix=='.comp':blob=data
   out+=['alignas(16) inline constexpr unsigned char '+p.stem+'[]={']
   out+=[','.join(map(str,blob[i:i+32]))+',' for i in range(0,len(blob),32)]
   out+=['};']
   print(p.name,len(data))
 out+=['}']
 header=root/'generated.h'
 text='\n'.join(out)+'\n'
 if not header.exists() or header.read_text()!=text:header.write_text(text)
if __name__=='__main__':compile_filters()
