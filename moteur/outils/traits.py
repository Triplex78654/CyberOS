# Petits dessins de l'interface (wifi, loupe, lecture...) : formes du jeu libre Phosphor (licence MIT, paquet npm @phosphor-icons/core).
# python3 traits.py <dossier du paquet>  -> écrit src/traits.h : des courbes simples, sur une grille de 2560.
import pathlib,re,sys
from fontTools.svgLib.path import parse_path
from fontTools.pens.recordingPen import RecordingPen
S=pathlib.Path(sys.argv[1])/'assets'; M=pathlib.Path(__file__).resolve().parents[1]
L=[('WIFI','bold/wifi-high-bold'),('CABLE','bold/desktop-bold'),('LOUPE','bold/magnifying-glass-bold'),('AVANT','fill/skip-back-fill'),('PAUSE','fill/pause-fill'),('LIRE','fill/play-fill'),('APRES','fill/skip-forward-fill'),
   ('COEUR','fill/heart-fill'),('NOTE','fill/music-notes-fill'),('PLUS','bold/plus-bold'),('COCHE','bold/check-bold'),('PHOTO','fill/image-fill')]
o=['/* Petits dessins de l\'interface, écrits par outils/traits.py depuis Phosphor (licence MIT, voir LICENCES.md). M, L, C, Z ; grille de 2560 */','enum { '+', '.join('T_'+n for n,_ in L)+', NB_TRAITS };','static const char *const TRAITS[NB_TRAITS] = {']
for n,f in L:
    d=re.search(r'<path d="([^"]+)"',(S/(f+'.svg')).read_text()).group(1); p=RecordingPen(); parse_path(d,p); s=''; v=lambda q:f'{round(q[0]*10)} {round(q[1]*10)} '
    for op,a in p.value:
        if op=='moveTo': s+='M'+v(a[0]); ici=a[0]
        elif op=='lineTo': s+='L'+v(a[0]); ici=a[0]
        elif op=='curveTo': s+='C'+''.join(v(q) for q in a); ici=a[-1]
        elif op=='qCurveTo': c,e=a; s+='C'+v((ici[0]+2/3*(c[0]-ici[0]),ici[1]+2/3*(c[1]-ici[1])))+v((e[0]+2/3*(c[0]-e[0]),e[1]+2/3*(c[1]-e[1])))+v(e); ici=e
        elif op in('closePath','endPath'): s+='Z'
    o.append(f'    "{s.strip()}",  /* {n} */'); print(n,len(s))
(M/'src/traits.h').write_text('\n'.join(o)+'\n};\n',encoding='utf-8')
