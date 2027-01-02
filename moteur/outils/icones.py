# Dessine les icônes rondes livrées avec la barre (dossier icones). Glyphes du jeu libre Phosphor (licence MIT, paquet npm @phosphor-icons/core).
# python3 icones.py <dossier du paquet> [dossier de sortie] [exemples]. Demande rsvg-convert. « exemples » ajoute des icônes inventées, pour les images de présentation.
import pathlib,re,subprocess,sys
S=pathlib.Path(sys.argv[1])/'assets/fill'; D=pathlib.Path(sys.argv[2]) if len(sys.argv)>2 else pathlib.Path(__file__).resolve().parents[1]/'icones'; D.mkdir(exist_ok=True,parents=True)
L={'Bureau':('desktop-fill','#8FE0EE','#2597B4','#fff',270),'Explorateur':('folder-simple-fill','#FFCF6B','#F39A1E','#fff',262),'Navigateur':('compass-fill','#63C3FF','#1E6FEB','#fff',300),'Réglages':('gear-six-fill','#98A2B6','#4A5266','#fff',292),'Boutique':('handbag-fill','#4BDDB4','#0E9C7B','#fff',262),
   'Jeux':('game-controller-fill','#B09BFF','#6B49EA','#fff',286),'Messages':('chat-circle-dots-fill','#FF9BBB','#E8467E','#fff',284),'Musique':('music-notes-fill','#FF9C7A','#EE4F38','#fff',262),'Invite de commandes':('','#2A2E38','#12141A','#fff',0)}
if 'exemples' not in sys.argv: L={n:v for n,v in L.items() if n in('Bureau','Explorateur','Réglages','Invite de commandes')}
for n,(g,a,b,c,t) in L.items():
    if g: d=re.search(r'<path d="([^"]+)"',(S/(g+'.svg')).read_text()).group(1); k=t/256; o=(512-t)/2; f=f'<g transform="translate({o} {o}) scale({k})" filter="url(#o)"><path d="{d}" fill="{c}"/></g>'
    else: f='<g fill="none" stroke="#fff" stroke-width="34" stroke-linecap="round" stroke-linejoin="round"><path d="M158 176l82 80-82 80"/><path d="M270 346h92"/></g>'
    ring='<circle cx="256" cy="256" r="244" fill="none" stroke="#fff" stroke-opacity=".9" stroke-width="20"/>' if not g else ''
    svg=f'''<svg xmlns="http://www.w3.org/2000/svg" width="512" height="512" viewBox="0 0 512 512"><defs><linearGradient id="g" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="{a}"/><stop offset="1" stop-color="{b}"/></linearGradient><radialGradient id="l" cx=".5" cy="0" r=".75"><stop offset="0" stop-color="#fff" stop-opacity=".28"/><stop offset="1" stop-color="#fff" stop-opacity="0"/></radialGradient><filter id="o" x="-20%" y="-20%" width="140%" height="140%"><feDropShadow dx="0" dy="3" stdDeviation="4" flood-color="#000" flood-opacity=".22"/></filter></defs><circle cx="256" cy="256" r="256" fill="url(#g)"/><circle cx="256" cy="256" r="256" fill="url(#l)"/>{ring}{f}</svg>'''
    subprocess.run(['rsvg-convert','-w','384','-h','384','-o',str(D/(n+'.png'))],input=svg.encode(),check=True)
print(len(L),'icônes dans',D)
