# Aide commune : sert la maquette sur ce PC, ouvre Chromium (rendu sans carte graphique) et garde les erreurs de la page
import sys,asyncio,re,os,json,tempfile,threading,functools,http.server
from playwright.async_api import async_playwright
BUREAU=os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..')); SORTIE=tempfile.mkdtemp(prefix='cyberos_')+os.sep
class Muet(http.server.SimpleHTTPRequestHandler):
    def log_message(self,*a): pass
_s=http.server.ThreadingHTTPServer(('127.0.0.1',0),functools.partial(Muet,directory=BUREAU)); threading.Thread(target=_s.serve_forever,daemon=True).start()
URL=f'http://127.0.0.1:{_s.server_port}/index.html'
ARGS=['--no-sandbox','--use-angle=swiftshader','--enable-unsafe-swiftshader','--ignore-gpu-blocklist']; CHROME=os.environ.get('CHROME') or None
async def ouvrir(p,w,h,d=1,**k):
    b=await p.chromium.launch(executable_path=CHROME,args=ARGS); c=await b.new_context(viewport={'width':w,'height':h},device_scale_factor=d,locale='fr-FR',timezone_id='Europe/Paris',**k); g=await c.new_page(); g.err=[]
    g.on('pageerror',lambda e:g.err.append(str(e)[:400])); g.on('console',lambda m:g.err.append(m.text[:600]) if m.type in('error','warning') and 'ERR_' not in m.text and 'GPU stall' not in m.text and 'Failed to load' not in m.text else None)
    return b,g
