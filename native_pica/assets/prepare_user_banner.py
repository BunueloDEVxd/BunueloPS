"""Retain the supplied GLB geometry, UVs, weights, and animation bytes.
Replace JPEG with supplied lossless decoded texture; fit static camera transform.
Dependencies: numpy, scipy, Pillow."""
import struct,json,io,copy
from pathlib import Path
from PIL import Image
import numpy as np
from scipy.spatial.transform import Rotation,Slerp
H=Path(__file__).resolve().parent
src=H/'banner_user_model/BPS_banneranimatedglb.glb'
p=src.read_bytes(); n=struct.unpack_from('<I',p,12)[0]
g=json.loads(p[20:20+n]); b=bytearray(p[n+28:]); orig=bytes(b)
def access(i):
 a=g['accessors'][i];v=g['bufferViews'][a['bufferView']]; c={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4,'MAT4':16}[a['type']]
 return np.frombuffer(orig,dtype={5121:'u1',5123:'<u2',5126:'<f4'}[a['componentType']],count=a['count']*c,offset=v.get('byteOffset',0)+a.get('byteOffset',0)).copy().reshape(-1,c)
mesh=g['meshes'][0]['primitives'][0]; attrs=mesh['attributes']; pos=access(attrs['POSITION']); joints=access(attrs['JOINTS_0']);weights=access(attrs['WEIGHTS_0']);uv=access(attrs['TEXCOORD_0']); ibm=access(g['skins'][0]['inverseBindMatrices']).reshape(-1,4,4).transpose(0,2,1); ids=g['skins'][0]['joints']
assert len(pos)==len(uv)==len(joints) and np.allclose(weights.sum(axis=1),1)
anim=g['animations'][0]; samples={}
for ch in anim['channels']:
 s=anim['samplers'][ch['sampler']]; t=access(s['input']).ravel(); v=access(s['output']); k=(ch['target']['node'],ch['target']['path'])
 samples[k]=(t,v,s.get('interpolation','LINEAR'))
tmax=max(t[-1] for t,v,mode in samples.values())
def eval_sample(key,t,default):
 if key not in samples:return default
 ts,vs,mode=samples[key]
 if t<=ts[0]:return vs[0]
 if t>=ts[-1]:return vs[-1]
 i=np.searchsorted(ts,t)-1
 if mode=='STEP':return vs[i]
 if key[1]=='rotation':return Slerp(ts,Rotation.from_quat(vs))([t]).as_quat()[0]
 f=(t-ts[i])/(ts[i+1]-ts[i]);return vs[i]*(1-f)+vs[i+1]*f
poses=[]
for t in np.linspace(0,tmax,154):
 world={}
 def visit(i,parent):
  nd=g['nodes'][i];mat=np.eye(4)
  mat[:3,:3]=Rotation.from_quat(eval_sample((i,'rotation'),t,nd.get('rotation',[0,0,0,1]))).as_matrix()@np.diag(eval_sample((i,'scale'),t,nd.get('scale',[1,1,1])))
  mat[:3,3]=eval_sample((i,'translation'),t,nd.get('translation',[0,0,0]));world[i]=parent@mat
  for j in nd.get('children',[]):visit(j,world[i])
 for i in g['scenes'][g.get('scene',0)]['nodes']:visit(i,np.eye(4))
 matrices=np.array([world[j]@ibm[k] for k,j in enumerate(ids)])
 hom=np.column_stack((pos,np.ones(len(pos))))
 transformed=np.einsum('vkij,vj->vki',matrices[joints],hom)
 poses.append((transformed*weights[:,:,None]).sum(axis=1)[:,:3])
poses=np.array(poses)
rot=Rotation.from_euler('x',32,degrees=True)
r=rot.apply(poses.reshape(-1,3)).reshape(poses.shape)
# Fit whole animation within the fixed HOME camera frustum.
center=(r.reshape(-1,3).min(axis=0)+r.reshape(-1,3).max(axis=0))/2
r-=center
f=np.tan(np.deg2rad(15))
for scale in np.arange(7.0,0.5,-0.05):
 x,y,z=(r*scale).transpose(2,0,1);depth=44.786-z
 if depth.min()>28 and np.max(np.abs(x/depth/(f*5/3)))<.78 and np.max(np.abs(y/depth/f))<.78:break
else:raise RuntimeError('cannot frame model')
root=g['nodes'][g['scenes'][g.get('scene',0)]['nodes'][0]]
assert not any(k in root for k in ['matrix','rotation','translation','scale'])
root.update(rotation=rot.as_quat().tolist(),scale=[float(scale)]*3,translation=(-center*scale+np.array([0,1,0])).tolist())
# Use the original provided texture, not the lossy embedded JPEG.
image=Image.open(H/'banner_user_model/Box_Texture(1).webp').convert('RGB');assert image.size==(256,256)
png=io.BytesIO();image.save(png,format='PNG')
while len(b)%4:b.append(0)
view={'buffer':0,'byteOffset':len(b),'byteLength':len(png.getvalue())}
g['bufferViews'].append(view);b.extend(png.getvalue());g['images'][0].update(bufferView=len(g['bufferViews'])-1,mimeType='image/png')
while len(b)%4:b.append(0)
g['buffers'][0]['byteLength']=len(b)
assert bytes(b[:len(orig)])==orig
j=json.dumps(g,separators=(',',':')).encode();j+=b' '*(-len(j)%4)
out=struct.pack('<4sII',b'glTF',2,12+8+len(j)+8+len(b))+struct.pack('<I4s',len(j),b'JSON')+j+struct.pack('<I4s',len(b),b'BIN\0')+b
(H/'BPS_banner_exact.glb').write_bytes(out)
print(f'{len(pos)} vertices; {access(mesh["indices"]).size//3} triangles; {len(uv)} UVs; {len(ids)} bones; {len(samples)} channels; {tmax:.3f}s; scale {scale:.2f}; projected max {np.max(abs(x/depth/(f*5/3))):.3f}, {np.max(abs(y/depth/f)):.3f}; minimum depth {depth.min():.2f}')
