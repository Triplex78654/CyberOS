import asyncio,re,os,base64,io,json
from PIL import Image
from aide import *
im=Image.new('RGB',(1600,900),(240,200,90)); im.save(SORTIE+'moi.png')
R=[]
def ok(n,c): R.append((n,bool(c)))
async def main():
    async with async_playwright() as p:
        b=await p.chromium.launch(executable_path=CHROME,args=['--no-sandbox','--use-angle=swiftshader','--enable-unsafe-swiftshader','--ignore-gpu-blocklist'])
        c=await b.new_context(viewport={'width':1440,'height':900},locale='fr-FR',timezone_id='Europe/Paris',permissions=['clipboard-read','clipboard-write']); g=await c.new_page(); err=[]
        g.on('pageerror',lambda e:err.append(str(e)[:200])); g.on('console',lambda m:err.append(m.text[:160]) if m.type=='error' and 'net::' not in m.text and 'Failed to load' not in m.text else None)
        await g.route(re.compile(r'https://fonts\..*'),lambda r:r.abort())
        await g.goto(URL); await g.wait_for_timeout(900)
        for k in ('jeux','musique','notes','machine','ia','labo','dev','kali','atelier'):
            await g.click(f'[data-s={k}]'); await g.wait_for_timeout(120); ok('panneau '+k, await g.is_visible('#panneau') and len(await g.inner_text('#corps'))>40 and await g.evaluate('document.querySelector("#corps").scrollWidth<=document.querySelector("#corps").clientWidth+1'))
        await g.keyboard.press('Escape'); ok('échap ferme', not await g.is_visible('#panneau'))
        await g.fill('#g-tache','<b>x</b> essai'); await g.press('#g-tache','Enter'); ok('tâche ajoutée, texte neutralisé','<b>x</b> essai' in await g.inner_text('[data-g=faire]'))
        await g.click('[data-g=faire] input[type=checkbox] >> nth=0'); ok('tâche cochée', await g.evaluate('JSON.parse(localStorage["cyberos-bureau-2"]).taches[0].f'))
        await g.click('[data-s=notes]'); await g.fill('#p-h','21:15'); await g.fill('#p-r','Éteindre'); await g.press('#p-r','Enter'); ok('rappel','21:15' in await g.inner_text('[data-rap]')); await g.fill('#p-note','mon idée secrète'); await g.keyboard.press('Escape')
        await g.fill('#cherche','idee'); ok('recherche dans les notes','mon idée' in await g.inner_text('#trouve')); await g.keyboard.press('Enter'); ok('entrée ouvre le résultat', await g.is_visible('#panneau')); await g.keyboard.press('Escape')
        h=await g.query_selector('[data-g=musique] .poignee'); a=await h.bounding_box(); await g.mouse.move(a['x']+80,a['y']+20); await g.mouse.down(); await g.mouse.move(700,420,steps=8); await g.mouse.up(); d=await (await g.query_selector('[data-g=musique]')).bounding_box(); ok('gadget déplacé', abs(d['x']-620)<4 and abs(d['y']-400)<4)
        await g.reload(); await g.wait_for_timeout(700); d2=await (await g.query_selector('[data-g=musique]')).bounding_box(); ok('place gardée après rechargement', abs(d2['x']-d['x'])<2 and abs(d2['y']-d['y'])<2)
        await g.click('[data-s=atelier]'); acc=[]
        for k in ('gare','rue','plage','ecarlate','bus','braise','cerisiers','etoiles','rouge','foret','lune'):
            await g.click(f'.vig [data-amb={k}]'); await g.wait_for_timeout(260); acc.append((k,await g.evaluate('[...getComputedStyle(document.documentElement).getPropertyValue("--accent")].join("")'), await g.evaluate('document.querySelector("#dock").style.getPropertyValue("--op")')))
        ok('11 fonds, couleurs tirées de chacun', len({x[1] for x in acc})>=6); print(acc)
        await g.set_input_files('#p-img',SORTIE+'moi.png'); await g.wait_for_timeout(700); ok('mon fond ajouté', await g.evaluate('JSON.parse(localStorage["cyberos-bureau-2"]).fonds.length===1') and 'Mon fond 1' in await g.inner_text('#corps'))
        print('accent de mon fond', await g.evaluate('document.documentElement.style.getPropertyValue("--accent")'), 'teinte', await g.evaluate('document.querySelector("#dock").style.getPropertyValue("--op")'))
        await g.click('[data-do=fosup]'); await g.wait_for_timeout(300); ok('mon fond retiré', await g.evaluate('JSON.parse(localStorage["cyberos-bureau-2"]).fonds.length===0'))
        for k in ('projets','hack','pause','bureau'):
            await g.click(f'[data-pret={k}]'); await g.wait_for_timeout(350); ok('bureau prêt '+k, await g.evaluate('document.querySelectorAll(".gad").length')>=2)
        for v in ('droite','bas','gauche'):
            await g.click(f'[data-v={v}]'); await g.wait_for_timeout(450); q=await (await g.query_selector('#dock')).bounding_box(); ok('dock '+v, q['x']>=0 and q['y']>=0 and q['x']+q['width']<=1440 and q['y']+q['height']<=900); await g.screenshot(path=SORTIE+f'e_{v}.png')
        for v in ('l','s','m'): await g.click(f'[data-set=taille][data-v={v}]'); await g.wait_for_timeout(150); q=await (await g.query_selector('#dock')).bounding_box(); ok('dock taille '+v, q['y']>=0 and q['y']+q['height']<=900)
        for k in ('minut','photos','jours'): await g.check(f'[data-gad={k}]')
        ok('gadgets en plus', await g.evaluate('document.querySelectorAll(".gad").length')==6)
        await g.click('[data-do=copier]'); await g.wait_for_timeout(150); t=await g.evaluate('navigator.clipboard.readText()'); ok('réglage copié sans données privées','secrète' not in t and 'taches' not in t and '"side"' in t)
        await g.fill('#p-coll','n’importe quoi'); await g.click('[data-do=coller]'); ok('mauvais réglage refusé','pas un réglage' in await g.inner_text('#dit'))
        await g.fill('#p-coll',t.replace('"side":"gauche"','"side":"droite"')); await g.click('[data-do=coller]'); await g.wait_for_timeout(300); ok('réglage collé, notes gardées', await g.evaluate('document.body.className==="droite"&&JSON.parse(localStorage["cyberos-bureau-2"]).notes.includes("secrète")'))
        await g.click('[data-do=zero]'); await g.wait_for_timeout(300); await g.keyboard.press('Escape')
        await g.click('[data-s=kali]'); await g.click('[data-vm=v1][data-a=marche]'); ok('machine virtuelle démarrée','En marche' in await g.inner_text('#corps')); await g.keyboard.press('Escape')
        await g.click('#jeu'); ok('mode Jeu : tout fermé, machine en pause', await g.is_visible('#vide') and 'en pause' in await g.inner_text('#vp')); await g.click('#retour')
        await g.click('#goutte'); ok('la goutte parle','processeur' in await g.inner_text('#dit'))
        await g.evaluate('document.activeElement.blur()'); print('erreurs de page',err)
        # coût au repos : combien de travail en 5 s sans rien toucher
        cl=await c.new_cdp_session(g); await cl.send('Performance.enable'); m0={x['name']:x['value'] for x in (await cl.send('Performance.getMetrics'))['metrics']}; await g.wait_for_timeout(5000); m1={x['name']:x['value'] for x in (await cl.send('Performance.getMetrics'))['metrics']}
        print('au repos, part d’un cœur :',round(100*(m1['TaskDuration']-m0['TaskDuration'])/5,2),'% ; mémoire JS',round(m1['JSHeapUsedSize']/1048576,1),'Mio')
        await c.close()
        c=await b.new_context(viewport={'width':390,'height':844},device_scale_factor=2,is_mobile=True,has_touch=True); g=await c.new_page(); e2=[]; g.on('pageerror',lambda e:e2.append(str(e)[:200])); await g.route(re.compile(r'https://fonts\..*'),lambda r:r.abort()); await g.goto(URL); await g.wait_for_timeout(700)
        for k in ('kali','atelier','notes','jeux'):
            await g.evaluate(f'document.querySelector("[data-s={k}]").click()'); await g.wait_for_timeout(450); ok('téléphone, '+k, await g.evaluate('document.documentElement.scrollWidth<=390&&document.querySelector("#corps").scrollWidth<=document.querySelector("#corps").clientWidth+1')); await g.screenshot(path=SORTIE+f't_{k}.png')
        petits=await g.evaluate('[...document.querySelectorAll("button,.btn,input:not(.vh)")].filter(e=>e.offsetParent&&(e.offsetHeight<43)&&e.type!=="checkbox"&&e.type!=="range").map(e=>e.className+"|"+e.textContent.slice(0,20)+e.offsetHeight).slice(0,8)'); print('cibles trop petites',petits,'erreurs',e2)
        await b.close()
    bad=[n for n,v in R if not v]; print(len(R),'essais,',len(bad),'en échec',bad)
asyncio.run(main())
