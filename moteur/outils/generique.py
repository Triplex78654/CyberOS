# Fabrique src/generique.h : les programmes graphiques communs à toutes les images animées, pris dans animateur/index.html
# L'outil et le moteur partagent donc le même dessin. À relancer après un changement des programmes de l'outil.
# Il faut glslangValidator, spirv-cross, MinGW-w64, Wine, et le d3dcompiler_47.dll de Microsoft (il vient avec Windows et avec Edge) dans le dossier D3DCOMPILEUR.
import re,subprocess,pathlib,os,shutil
R=pathlib.Path(__file__).resolve().parents[2]; V=(R/'animateur/index.html').read_text(encoding='utf-8'); T=pathlib.Path('/tmp/generique'); shutil.rmtree(T,ignore_errors=True)
C=pathlib.Path(os.environ.get('D3DCOMPILEUR','.')); assert (C/'d3dcompiler_47.dll').exists(),'D3DCOMPILEUR doit donner le dossier de d3dcompiler_47.dll'   # celui de Wine ferait du code quatre fois plus gros
bout=lambda n:re.search(r'const '+n+r'=`(.*?)`;',V,re.S).group(1)
AIDE,FS,VP,FP=map(bout,('AIDE','FSG','VPG','FPG'))
TETE='''#version 450
layout(std140,binding=0) uniform U{vec4 C;vec4 Q;vec4 Kq;vec2 R;float T;float V;float AS;float p0;float p1;float p2;vec4 F;vec4 E;vec4 B;vec4 G;vec4 H;};
#define K Kq.rgb
layout(binding=1) uniform sampler2D I;layout(binding=2) uniform sampler2D P;layout(binding=3) uniform sampler2D M;
'''
def nettoyer(t):
    t=re.sub(r'uniform (?:sampler2D|vec[234]|float) [^;]+;','',t).replace('precision highp float;','').replace('v.y=1.-v.y;',''); t=re.sub(r'#ifdef APERCU.*?#endif\n','',t,flags=re.S).replace('mod(x,256.)','((x)-256.*floor((x)/256.))')
    for a,b in(('flat out vec2 a;','layout(location=2) flat out vec2 a;'),('out vec4 b;','layout(location=0) out vec4 b;'),('out float y;','layout(location=1) out float y;'),('flat in vec2 a;','layout(location=2) flat in vec2 a;'),('in vec4 b;','layout(location=0) in vec4 b;'),('in float y;','layout(location=1) in float y;'),('out vec4 o;','layout(location=0) out vec4 o;'),('gl_VertexID','gl_VertexIndex'),('gl_InstanceID','gl_InstanceIndex')): t=t.replace(a,b)
    assert 'uniform' not in t and not re.search(r'\bmod\(',t); return t
def hlsl(nom,ext,defs,corps):
    g=f'/tmp/gen_{nom}.{ext}'; open(g,'w').write(TETE+''.join('#define '+x+'\n' for x in defs)+nettoyer(corps)); subprocess.run(['glslangValidator','-V','--quiet',g,'-o',g+'.spv'],check=True)
    return subprocess.run(['spirv-cross',g+'.spv','--hlsl','--shader-model','50'],capture_output=True,text=True,check=True).stdout
(T/'fond').mkdir(parents=True); (T/'video').mkdir(); shutil.copy(R/'moteur/src/video.hlsl',T/'video/image.hlsl'); (T/'fond/image.hlsl').write_text(hlsl('image','frag',[],AIDE+FS))
for f in('PLUIE','FEUILLE','LUEUR'): d=T/f.lower(); d.mkdir(); (d/'grains_vs.hlsl').write_text(hlsl(f+'v','vert',[f],AIDE+VP)); (d/'grains_ps.hlsl').write_text(hlsl(f+'p','frag',[f],FP))
subprocess.run(['x86_64-w64-mingw32-gcc','-municode','-O1','-w',str(R/'moteur/outils/compiler.c'),'-o',str(C/'compiler.exe')],check=True)
print(subprocess.run(['wine',str(C/'compiler.exe'),'Z:'+str(T).replace('/','\\')],capture_output=True,text=True,env={**os.environ,'WINEDEBUG':'-all','WINEDLLOVERRIDES':'d3dcompiler_47=n'}).stdout)
o='/* programmes des images animées : fabriqué par outils/generique.py depuis animateur/index.html */\n'
for n,f in(('G_IMAGE','fond/image.cso'),('G_PLUIE_VS','pluie/grains_vs.cso'),('G_PLUIE_PS','pluie/grains_ps.cso'),('G_FEUILLE_VS','feuille/grains_vs.cso'),('G_FEUILLE_PS','feuille/grains_ps.cso'),('G_LUEUR_VS','lueur/grains_vs.cso'),('G_LUEUR_PS','lueur/grains_ps.cso')): o+='static const unsigned char '+n+'[] = {'+','.join(map(str,(T/f).read_bytes()))+'};\n'
(R/'moteur/src/generique.h').write_text(o,encoding='utf-8'); (R/'moteur/src/video.h').write_text('/* montre une image de vidéo : fabriqué depuis src/video.hlsl (ps_5_0) */\nstatic const unsigned char VIDEO[] = {'+','.join(map(str,(T/'video/image.cso').read_bytes()))+'};\n',encoding='utf-8'); print(len(o)//1024,'Kio de source')
