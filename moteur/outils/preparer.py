# Fabrique les scènes du moteur Windows à partir de la maquette : mêmes images, mêmes zones, même programme graphique
import re,subprocess,os,json,sys,glob,shutil
from PIL import Image
Image.MAX_IMAGE_PIXELS=None
D=os.path.dirname(os.path.abspath(__file__))+'/../../'; V=open(D+'bureau/index.html',encoding='utf-8').read(); M=D+'bureau/vie/'; G=D+'bureau/fonds/'; O=D+'moteur/scenes/'
bout=lambda n:re.search(r'const '+n+r'=`(.*?)`;',V,re.S).group(1)
AIDE,FS,VP,FP=map(bout,('AIDE','FS','VP','FP')); bloc=re.search(r'const VIE=(\{.*?\n?\});\nconst AUTRES=(\{.*?\});',V,re.S)
js="const VIE=%s;const fl=x=>Number.isInteger(x)?x+'.':String(x);%sconst o={};for(const k in VIE){const v=VIE[k],p=v.p;o[k]={d:['MASQUE',...v.d],g:p?[...TYPE[p[0]](p[4]),'PN '+fl(p[1]),'PD '+fl(p[2])]:null,c:v.c||null,k:p?p[3]:null,t:p?p[0]:null,n:p?p[1]:0}}console.log(JSON.stringify(o))"%(bloc.group(1),re.search(r'(const TYPE=\{.*?\};)\n',V,re.S).group(1))
SC=json.loads(subprocess.run(['node','-e',js],capture_output=True,text=True,check=True).stdout); INFO={a:(b,c) for a,b,c in re.findall(r"(\w+):\['([^']+)','([\d.]+% [\d.]+%)'",V)}
TETE='''#version 450
layout(std140,binding=0) uniform U{vec4 C;vec4 Q;vec4 Kq;vec2 R;float T;float V;float AS;float p0;float p1;float p2;};
#define K Kq.rgb
'''
TEX='layout(binding=1) uniform sampler2D I;layout(binding=2) uniform sampler2D P;layout(binding=3) uniform sampler2D M;\n'
def nettoyer(t):
    t=t.replace('mod(x,256.)','((x)-256.*floor((x)/256.))').replace('mod(n,2.)','(n-2.*floor(n/2.))'); assert not re.search(r'\bmod\(',t)
    for a in('uniform sampler2D I,P,M;','uniform vec4 C,Q;','uniform vec2 R;','uniform float T,V,AS;','uniform vec4 C;','uniform float T,AS;','uniform vec3 K;','precision highp float;'): t=t.replace(a,'')
    for a,b in(('flat out vec2 a;','layout(location=2) flat out vec2 a;'),('out vec4 b;','layout(location=0) out vec4 b;'),('out float y;','layout(location=1) out float y;'),('flat in vec2 a;','layout(location=2) flat in vec2 a;'),('in vec4 b;','layout(location=0) in vec4 b;'),('in float y;','layout(location=1) in float y;'),('out vec4 o;','layout(location=0) out vec4 o;'),('gl_VertexID','gl_VertexIndex'),('gl_InstanceID','gl_InstanceIndex')): t=t.replace(a,b)
    assert 'uniform' not in t,t[:200]; return t
def hlsl(nom,ext,defs,corps,tex=''):
    g=f'/tmp/{nom}.{ext}'; open(g,'w').write(TETE+tex+''.join('#define '+x+'\n' for x in defs)+nettoyer(corps)); subprocess.run(['glslangValidator','-V','--quiet',g,'-o',g+'.spv'],check=True)
    return subprocess.run(['spirv-cross',g+'.spv','--hlsl','--shader-model','50'],capture_output=True,text=True,check=True).stdout
for n,s in SC.items():
    d=O+n; shutil.rmtree(d,ignore_errors=True); os.makedirs(d)
    open(d+'/image.hlsl','w').write(hlsl(n,'frag',s['d'],AIDE+FS.replace('v.y=1.-v.y;',''),TEX))
    if s['g']: open(d+'/grains_vs.hlsl','w').write(hlsl(n+'_g','vert',s['g'],AIDE+VP)); open(d+'/grains_ps.hlsl','w').write(hlsl(n+'_g','frag',s['g'],FP))
    im=Image.open(G+n+'-4k.webp').convert('RGB'); im.save(d+'/fond.jpg',quality=90,subsampling=0); Image.open(M+n+'-m.webp').convert('RGB').save(d+'/zones.png',optimize=True)
    if s['c']: Image.open(M+n+'-c.webp').convert('RGB').save(d+'/ciel.jpg',quality=93,subsampling=0)
    x,y=[float(a[:-1])/100 for a in INFO[n][1].split()]; c=s['c'] or [0,1,1]; k=s['k'] or [0,0,0]; t={None:0,'pluie':1,'petales':2,'feuilles':2,'neige':2,'lucioles':3,'braises':3}[s['t']]
    open(d+'/scene.txt','w',encoding='utf-8').write(f"{x} {y}\n{c[0]} {c[1]} {c[2]}\n{k[0]} {k[1]} {k[2]}\n{t} {s['n']}\n{INFO[n][0]}\n")
print(len(SC),'scènes',sum(os.path.getsize(f) for f in glob.glob(O+'*/*'))//1024//1024,'Mio')
