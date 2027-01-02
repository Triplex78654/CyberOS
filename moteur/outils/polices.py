# Prépare la police de l'interface : Host Grotesk, licence libre OFL, prise dans le paquet npm @fontsource/host-grotesk.
# python3 polices.py <dossier du paquet>  -> écrit moteur/polices/*.ttf et la licence. Demande fonttools et brotli.
import pathlib,shutil,sys
from fontTools.ttLib import TTFont
S=pathlib.Path(sys.argv[1]); D=pathlib.Path(__file__).resolve().parents[1]/'polices'; D.mkdir(exist_ok=True)
for w,n,t in ((400,'Regular','Regular'),(500,'Medium','Medium'),(600,'SemiBold','SemiBold'),(700,'Bold','Bold')):
    f=TTFont(S/f'files/host-grotesk-latin-{w}-normal.woff2'); f.flavor=None; fam='Host Grotesk'; base=n in('Regular','Bold')
    noms={1:fam if base else f'{fam} {n}',2:n if base else 'Regular',3:f'HostGrotesk-{n};cyberos',4:f'{fam} {t}' if n!='Regular' else fam,6:f'HostGrotesk-{n}',16:fam,17:n}
    for i,v in noms.items():
        f['name'].removeNames(nameID=i)
        f['name'].setName(v,i,3,1,0x409)
    f['OS/2'].usWeightClass=w; s=f['OS/2'].fsSelection&~0x61; f['OS/2'].fsSelection=s|(0x20 if n=='Bold' else 0x40 if n=='Regular' else 0); f['head'].macStyle=1 if n=='Bold' else 0
    f.save(D/f'HostGrotesk-{n}.ttf'); print(n,(D/f'HostGrotesk-{n}.ttf').stat().st_size)
shutil.copy(S/'LICENSE',D/'OFL.txt')
