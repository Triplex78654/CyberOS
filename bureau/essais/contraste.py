# Contraste du texte sur chaque verre, mesuré dans les pixels réellement calculés, pour les 12 fonds
import asyncio,sys
from aide import *
JS='''()=>{const lin=v=>v<=.04045?v/12.92:((v+.055)/1.055)**2.4,R={};for(const e of document.querySelectorAll('.gele')){if(e.id==='goutte'||e.id==='bulle')continue;const c=e.querySelector(':scope>v-gel>canvas'),w=c.width,h=c.height,m=Math.round(Math.min(w,h)*.27),d=c.getContext('2d').getImageData(m,m,Math.max(1,w-2*m),Math.max(1,h-2*m)).data,L=[];for(let i=0;i<d.length;i+=4*7)L.push(.2126*lin(d[i]/255)+.7152*lin(d[i+1]/255)+.0722*lin(d[i+2]/255));L.sort((a,b)=>a-b);const sombre=getComputedStyle(e).color.match(/\\d+/g).slice(0,3).reduce((a,b)=>a+ +b,0)<200,q=L[Math.floor(L.length*(sombre?.02:.98))],k=sombre?(q+.05)/.0553:1.05/(q+.05),n=(e.id||e.dataset.g||e.className.replace(/verre|gele|vit| /g,'')||e.tagName)+(sombre?' (texte foncé)':'');R[n]=Math.min(R[n]??99,+k.toFixed(2))}return R}'''
async def main():
    async with async_playwright() as p:
        b,g=await ouvrir(p,1707,960,1.5); await g.goto(URL+'#essai'); await g.wait_for_timeout(2200); await g.evaluate("()=>{S.vie='stop';vif.regler()}"); P={}
        for op in (10,0):
            await g.evaluate(f"()=>{{S.op={op}}}")
            for n in ('gare','rue','plage','ecarlate','bus','braise','cerisiers','etoiles','rouge','foret','lune'):
                await g.evaluate("n=>ambiance(n)",n); await g.wait_for_timeout(500)
                for sec in ('notes','atelier'):
                    await g.evaluate("s=>ouvrir(s)",sec); await g.wait_for_timeout(650)
                    for k,v in (await g.evaluate(JS)).items():
                        if v<P.get(k,(99,))[0]: P[k]=(v,n,op)
        for k,v in sorted(P.items(),key=lambda x:x[1][0]): print(f'{v[0]:6.2f} : 1   {k:34s} pire fond : {v[1]}  (curseur {v[2]})')
        print('erreurs',g.err[:3]); await b.close()
asyncio.run(main())
