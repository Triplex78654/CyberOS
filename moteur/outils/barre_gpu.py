# Compile les programmes graphiques de la barre (moteur/src/gpu) et les range dans src/barre_gpu.h.
# Il faut MinGW-w64, Wine, et le d3dcompiler_47.dll de Microsoft dans le dossier D3DCOMPILEUR (comme pour generique.py).
import os,pathlib,shutil,subprocess,tempfile
M=pathlib.Path(__file__).resolve().parents[1]; C=pathlib.Path(os.environ.get('D3DCOMPILEUR','.')); assert (C/'d3dcompiler_47.dll').exists(),'D3DCOMPILEUR doit donner le dossier de d3dcompiler_47.dll'
L=[('REDUIRE','reduire','image'),('FLOU','flou','image'),('VERRE','verre','image'),('CALQUE','calque','image')]
T=pathlib.Path(tempfile.mkdtemp())
for n,f,g in L: (T/n.lower()).mkdir(); shutil.copy(M/'src/gpu'/(f+'.hlsl'),T/n.lower()/(g+'.hlsl'))
subprocess.run(['x86_64-w64-mingw32-gcc','-municode','-O1','-w',str(M/'outils/compiler.c'),'-o',str(C/'compiler.exe')],check=True)
r=subprocess.run(['wine',str(C/'compiler.exe'),'Z:'+str(T).replace('/','\\')],capture_output=True,text=True,env={**os.environ,'WINEDEBUG':'-all','WINEDLLOVERRIDES':'d3dcompiler_47=n'}); print(r.stdout)
o=['/* Programmes graphiques de la barre, compilés par outils/barre_gpu.py depuis src/gpu. Ne pas modifier à la main. */']
for n,f,g in L: b=(T/n.lower()/(g+'.cso')).read_bytes(); o.append(f'static const unsigned char {n}[] = {{{",".join(map(str,b))}}};'); print(n,len(b),'octets')
(M/'src/barre_gpu.h').write_text('\n'.join(o)+'\n')
