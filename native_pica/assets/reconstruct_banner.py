"""Restore visible rigid panels to the supplied animation-only GLB.
Requires numpy, scipy, Pillow. UV regions and panel depth are reconstructed."""
from pathlib import Path
import json, struct, io
import numpy as np
from scipy.spatial.transform import Rotation
from PIL import Image
H=Path(__file__).resolve().parent
p=(H/'banner_original/BPS_banner.glb').read_bytes()
n=struct.unpack_from('<I',p,12)[0]
g=json.loads(p[20:20+n]); b=bytearray(p[n+28:])
def view(data,target=None):
    while len(b)%4:b.append(0)
    idx=len(g['bufferViews']); v={'buffer':0,'byteOffset':len(b),'byteLength':len(data)}
    if target:v['target']=target
    g['bufferViews'].append(v); b.extend(data);return idx
def acc(array,kind,ctype,target):
    a=np.array(array,dtype='<f4' if ctype==5126 else '<u2')
    d={'bufferView':view(a.tobytes(),target),'componentType':ctype,'count':len(a),'type':kind}
    if kind in ('VEC3','SCALAR'):d.update(min=np.atleast_1d(a.min(axis=0)).tolist(),max=np.atleast_1d(a.max(axis=0)).tolist())
    i=len(g['accessors']);g['accessors'].append(d);return i
im=io.BytesIO();Image.open(H/'banner_original/Box_Texture.webp').convert('RGB').save(im,format='PNG')
g.update(images=[{'name':'Box_Texture','bufferView':view(im.getvalue()),'mimeType':'image/png'}],
    textures=[{'source':0,'sampler':0}],samplers=[{'magFilter':9729,'minFilter':9729,'wrapS':33071,'wrapT':33071}],
    materials=[{'name':'BPS_cardboard','doubleSided':True,'alphaMode':'OPAQUE','pbrMetallicRoughness':{'baseColorFactor':[1,1,1,1],'baseColorTexture':{'index':0},'metallicFactor':0,'roughnessFactor':1}}],meshes=[])
# Four positions in the root reference frame, texture coordinates top-left clockwise.
X=1.39213276; Z0=-.87606335; Z1=.88424969; D=.59; Y=.02273333
def panel(node,points,rect):
    pts=np.array(points,float); nd=g['nodes'][node]
    pts=Rotation.from_quat(nd.get('rotation',[0,0,0,1])).inv().apply(pts-np.array(nd.get('translation',[0,0,0])))/np.array(nd.get('scale',[1,1,1]))
    norm=np.cross(pts[1]-pts[0],pts[2]-pts[0]);norm/=np.linalg.norm(norm)
    x0,y0,x1,y1=rect
    uv=np.array([[x0,y0],[x0,y1],[x1,y1],[x1,y0]])/256
    attrs={'POSITION':acc(pts,'VEC3',5126,34962),'NORMAL':acc([norm]*4,'VEC3',5126,34962),'TEXCOORD_0':acc(uv,'VEC2',5126,34962)}
    nd['mesh']=len(g['meshes']);g['meshes'].append({'name':nd['name'],'primitives':[{'attributes':attrs,'indices':acc([0,1,2,0,2,3],'SCALAR',5123,34963),'material':0,'mode':4}]})
panel(4,[[-X,0,Z0],[-X,0,Z1],[X,0,Z1],[X,0,Z0]],(73,61,138,139))
panel(0,[[-X,D,Z0],[-X,Y,Z0],[X,Y,Z0],[X,D,Z0]],(32,27,69,139))
panel(2,[[-X,Y,Z1],[-X,D,Z1],[X,D,Z1],[X,Y,Z1]],(1,141,80,245))
panel(1,[[X,D,Z0],[X,D,Z1],[X,0,Z1],[X,0,Z0]],(141,59,179,129))
panel(3,[[-X,0,Z0],[-X,0,Z1],[-X,D,Z1],[-X,D,Z0]],(1,26,30,139))
# Camera calibration: put original animated rig in front of HOME camera.
g['nodes'][5]['rotation']=Rotation.from_euler('x',65,degrees=True).as_quat().tolist()
g['nodes'][5]['scale']=[5.4]*3
while len(b)%4:b.append(0)
g['buffers'][0]['byteLength']=len(b)
j=json.dumps(g,separators=(',',':')).encode();j+=b' '*(-len(j)%4)
out=struct.pack('<4sII',b'glTF',2,12+8+len(j)+8+len(b))+struct.pack('<I4s',len(j),b'JSON')+j+struct.pack('<I4s',len(b),b'BIN\0')+b
(H/'BPS_banner_reconstructed.glb').write_bytes(out)
print('Restored',len(g['meshes']),'meshes with',len(g['animations'][0]['channels']),'original channels')
