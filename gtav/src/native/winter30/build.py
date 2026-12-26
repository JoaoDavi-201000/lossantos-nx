"""Optional offline rebuild: python3 build.py path/to/shaders.pack
Run tools/native_shaders.py to create the local header. No compiler on console.
"""
from pathlib import Path
import tempfile, os, subprocess, sys, struct, re
root=Path(__file__).resolve().parent
src=Path(sys.argv[1]).read_bytes()
assert src[:4]==b'GDKP'
names=['blit','fsr_bilinear','fsr_easu','fsr_easu_rgb_center','fsr_rcas','fsr_rcas_safe']
originals={'mako':(root.parent/'filters11/mako.frag').read_bytes()}
for i in range(struct.unpack_from('<I',src,4)[0]):
 name,at,n=struct.unpack_from('<44sII',src,8+52*i)
 name=name.split(b'\0')[0].decode()
 if not name.startswith('native_') or not name.endswith('_ps.spv'):continue
 k=name[7:-7]
 if k not in names:continue
 m,kind,size,d=struct.unpack_from('<IIII',src,at)
 assert m==0x334b4442 and kind==4 and size+d+16==n
 originals[k]=src[at+16:at+16+size]
assert len(originals)==7
out=['// Offline winter variants. See build.py and curve.glsl.','#pragma once','namespace gtav::winter::shaders {']
with tempfile.TemporaryDirectory() as tmp:
 for name in names+['mako']:
  glsl=originals[name].decode()
  target,=re.findall(r'layout\s*\(\s*location\s*=\s*0\s*\)\s*out vec4 (\w+);',glsl)
  assert glsl.count('void main()')==1 and 'banjo-dk' in glsl
  glsl=glsl.replace('void main()', 'void baseFilter()')+'\n'+(root/'curve.glsl').read_text().replace('OUT_PIXEL',target)
  f=Path(tmp)/(name+'.frag'); f.write_text(glsl)
  shader=f.with_suffix('.dksh')
  subprocess.run([os.getenv('UAM','/opt/devkitpro/tools/bin/uam'),'-s','frag','-o',str(shader),str(f)],check=True)
  data=shader.read_bytes(); text=f.read_bytes()
  assert data[:4]==b'DKSH'
  blob=struct.pack('<4I',0x334b4442,4,len(text),len(data))+text+data
  out+=['alignas(16) inline constexpr unsigned char '+name+'[]={']
  out+=[','.join(map(str,blob[i:i+32]))+',' for i in range(0,len(blob),32)]
  out+=['};']
  print(name,len(data))
out+=['}']
(root/'generated.h').write_text('\n'.join(out)+'\n')
