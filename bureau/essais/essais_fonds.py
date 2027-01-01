import asyncio,sys
from aide import *
R=[]
def ok(n,c): R.append((n,bool(c)))
async def main():
    async with async_playwright() as p:
        b,g=await ouvrir(p,1440,900); await g.goto(URL+'#essai'); await g.wait_for_timeout(3500)
        m=lambda: g.evaluate('({ips:vif.mes.ips,c:vif.mes.c,g:vif.mes.g,vu:document.querySelector("#vif").classList.contains("vu"),cout:vif.cout()})')
        x=await m(); print('normal',x); ok('le fond vit',x['vu'] and x['ips']>1)
        await g.click('[data-s=atelier]'); await g.click('[data-set=vie][data-v=stop]'); await g.wait_for_timeout(900); x=await m(); print('arrêté',x); ok('arrêté : plus rien',x['ips']==0 and not x['vu'] and 'ne coûte rien' in x['cout'])
        await g.click('[data-set=vie][data-v=eco]'); await g.wait_for_timeout(4500); x=await m(); print('éco',x); ok('éco reprend',x['vu'] and x['ips']>0.5)
        for v in ('neige','pluie','lucioles','petales','rien','auto'):
            await g.click(f'[data-set=part][data-v={v}]'); await g.wait_for_timeout(1300); ok('ambiance '+v,(await m())['vu'])
        await g.click('[data-set=force][data-v=fort]'); await g.click('[data-set=vie][data-v=normal]'); await g.wait_for_timeout(600)
        await g.evaluate('document.querySelector("[data-set=vie]").scrollIntoView({block:"center"})'); await g.wait_for_timeout(2600); await g.screenshot(path=SORTIE+'u_atelier.png')
        await g.click('[data-s=machine]'); await g.wait_for_timeout(2600); await g.screenshot(path=SORTIE+'u_machine.png'); ok('coût affiché dans Machine','images par seconde' in await g.inner_text('#corps')); await g.keyboard.press('Escape')
        await g.click('#jeu'); await g.wait_for_timeout(5000); n0=await g.evaluate('vif.mes.n'); await g.wait_for_timeout(1500); n1=await g.evaluate('vif.mes.n'); x=await m(); print('mode jeu',x,n0,n1); ok('mode Jeu : fond arrêté',n0==n1 and x['ips']==0); await g.click('#retour'); await g.wait_for_timeout(3500); ok('reprend après le jeu',(await m())['ips']>0.5)
        # endormissement : on avance l'horloge de la page de 2 min 10
        await g.evaluate('(()=>{const v=performance.now.bind(performance);performance.now=()=>v()+130000})()'); await g.wait_for_timeout(5000); n0=await g.evaluate('vif.mes.n'); await g.wait_for_timeout(1200); n1=await g.evaluate('vif.mes.n'); ok('s’endort après 2 min sans rien toucher',n0==n1); await g.mouse.move(500,500); await g.mouse.move(520,520); await g.wait_for_timeout(3000); n2=await g.evaluate('vif.mes.ips'); ok('se réveille à la souris',n2>0.3)
        # fond personnel : respiration douce sans découpe
        from PIL import Image; Image.open(BUREAU+'/fonds/lune.webp').convert('RGB').resize((1600,686)).save(SORTIE+'perso.jpg'); await g.set_input_files('#p-img',SORTIE+'perso.jpg'); await g.wait_for_timeout(3500); x=await m(); ok('mon propre fond s’anime',x['vu'] and x['ips']>0.5 and await g.evaluate('JSON.parse(localStorage["cyberos-bureau-2"]).fonds.length')==1) 
        print('erreurs',g.err[:4]); await b.close()
        # travail du programme seul : petite fenêtre, pour que le dessin logiciel ne fausse pas la mesure
        b,g=await ouvrir(p,120,90); await g.goto(URL+'#essai'); await g.wait_for_timeout(3000); await g.add_style_tag(content='.verre{backdrop-filter:none!important}')
        for vie in ('normal','eco','stop'):
            await g.evaluate(f'document.querySelector("[data-s=atelier]").click();document.querySelector("[data-set=vie][data-v={vie}]").click();document.querySelector("#ferme").click()'); await g.wait_for_timeout(2500)
            cl=await g.context.new_cdp_session(g); await cl.send('Performance.enable'); f=lambda r:{x['name']:x['value'] for x in r['metrics']}; a=f(await cl.send('Performance.getMetrics')); await g.wait_for_timeout(6000); z=f(await cl.send('Performance.getMetrics'))
            print(vie,'page entière, part d’un cœur : %.2f %%'%(100*(z['TaskDuration']-a['TaskDuration'])/6),'| dessin seul %.3f %%'%(await g.evaluate('vif.mes.c')),'| images/s %.1f'%(await g.evaluate('vif.mes.ips')))
        await b.close()
    bad=[n for n,v in R if not v]; print(len(R),'essais,',len(bad),'en échec',bad)
asyncio.run(main())
