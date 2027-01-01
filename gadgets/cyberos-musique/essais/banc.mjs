// Banc d'essai : fait tourner ../main.js avec un faux DeskGlaze. Aucun accès à internet.
//   node essais/banc.mjs
// Tous les titres et toutes les paroles ci-dessous sont inventés.
import { readFileSync } from 'node:fs';
import vm from 'node:vm';
import assert from 'node:assert/strict';

const code = readFileSync(new URL('../main.js', import.meta.url), 'utf8');
const ini = readFileSync(new URL('../plugin.ini', import.meta.url), 'utf8');

// Relecture des règles de canvas.rs (DeskGlaze 0.3.1) pour les seules commandes utilisées ici.
const ENCRE = String.raw`(#[0-9A-Fa-f]{6}([0-9A-Fa-f]{2})?|fg|fg2|accent|track)(@[\d.]+)?`;
const PINCEAU = new RegExp(`^(${ENCRE}|g\\(\\d+(,${ENCRE}){2,4}\\))$`);
const UNIE = /^(#[0-9A-Fa-f]{6}([0-9A-Fa-f]{2})?|fg|fg2|accent|track)$/;
const nombre = x => assert.ok(x !== undefined && Number.isFinite(Number(x)), 'nombre attendu : ' + x);
function verifier(c) {
  assert.ok(!c.includes(';'), 'point-virgule : ' + c);
  assert.ok(!/[\u0000-\u001f]/.test(c), 'caractère de contrôle');
  const m = c.split(' ');
  const pinceau = x => assert.match(x, PINCEAU, c);
  switch (m[0]) {
    case 'rect': m.slice(1, 6).forEach(nombre); pinceau(m[6]); break;
    case 'circle': m.slice(1, 4).forEach(nombre); pinceau(m[4]); break;
    case 'ring': m.slice(1, 6).forEach(nombre); assert.match(m[6], UNIE, c); break;
    case 'icon': m.slice(1, 4).forEach(nombre); assert.match(m[4], /^E[0-9A-F]{3}$/); assert.match(m[5], UNIE); break;
    case 'text': case 'bold': {
      m.slice(1, 6).forEach(nombre); assert.match(m[6], /^[lcr]$/); assert.match(m[7], UNIE, c);
      const t = m.slice(8).join(' ').trim();
      assert.ok(t.length > 0 && Array.from(t).length <= 100, 'texte vide ou trop long : ' + c);
      break;
    }
    default: assert.fail('commande inconnue : ' + c);
  }
}

function monde({ reglages = {}, memoire = {}, web = () => ({ status: 404 }), media = null } = {}) {
  const w = {
    media, abonnes: new Set(), ecoute: {}, calques: [], dessins: 0, ordres: [], requetes: [],
    memoire: structuredClone(memoire), surMedia: null, surVisible: null,
  };
  const desk = {
    api: 12, lang: 'zh', settings: { verre: 'liquid', voile: '68', lrclib: '0', ...reglages },
    on: (n, f) => { (w.ecoute[n] ??= []).push(f); return () => {}; },
    layer: Object.assign((nom, v) => {
      w.calques.push(structuredClone({ nom, v }));
      if (v?.draw) { v.draw.forEach(verifier); w.dessins++; w.dessin = [...v.draw]; }
    }, { onVisibility: f => { w.surVisible = f; return () => {}; } }),
    media: {
      on: f => { w.surMedia = f; return () => {}; },
      onProgress: f => { w.abonnes.add(f); f(w.media && { ...w.media }); return () => w.abonnes.delete(f); },
      previous: () => w.ordres.push('previous'), playPause: () => w.ordres.push('playPause'), next: () => w.ordres.push('next'),
    },
    storage: {
      get: (k, d) => structuredClone(w.memoire[k] ?? d),
      set: (k, v) => { w.memoire[k] = structuredClone(v); },
      remove: k => { delete w.memoire[k]; },
    },
  };
  const fetch = async (url, o) => {
    w.requetes.push({ url, o });
    const r = web(url);
    if (r instanceof Error) throw r;
    return { ok: r.status >= 200 && r.status < 300, status: r.status, json: async () => r.corps };
  };
  w.minuteurs = 0;
  vm.runInNewContext(code, { desk, fetch, console: { warn() {}, log() {} }, setTimeout: () => w.minuteurs++, setInterval: () => w.minuteurs++ });

  w.emettre = (n, d) => (w.ecoute[n] ?? []).forEach(f => f(d));
  w.joue = async (m) => { w.media = m && { ...m }; for (const f of [...w.abonnes]) f(w.media && { ...w.media }); await new Promise(r => setImmediate(r)); };
  // Comme DeskGlaze : un instantané par seconde, seulement pendant la lecture.
  w.avancer = async (s) => { for (let i = 0; i < s; i++) if (w.media?.playing) await w.joue({ ...w.media, position: w.media.position + 1 }); };
  w.visible = (v, reason = v ? 'visible' : 'fullscreen') => w.surVisible({ name: 'musique', screen: '', visible: v, reason });
  w.texte = () => w.dessin.filter(c => /^(text|bold) /.test(c)).map(c => c.split(' ').slice(8).join(' '));
  return w;
}

const morceau = (o = {}) => ({ title: 'Morceau d’essai', artist: 'Groupe d’essai', playing: true, position: 0, duration: 200, lyric: null, ...o });
const LRC = '[00:01.00]ligne d’essai 1\n[00:05.00]ligne d’essai 2\n[00:09.50]ligne d’essai 3';
const trouve = () => ({ status: 200, corps: { syncedLyrics: LRC } });

const essais = [];
const essai = (nom, f) => essais.push([nom, f]);

essai('rien ne joue : message, ni barre ni boutons', async () => {
  const w = monde();
  assert.equal(w.texte().slice(1).join(' '), 'Lance un morceau dans Spotify, YouTube ou une autre appli');
  assert.ok(!w.dessin.some(c => /^(circle|icon) /.test(c)));
  const n = w.dessins; await w.avancer(30); await w.joue(null);
  assert.equal(w.dessins, n);
});

essai('lecture : une mise à jour par seconde au plus, sans aucun envoi par défaut', async () => {
  const w = monde({ media: morceau({ lyric: 'ligne d’essai 1' }) });
  assert.deepEqual(w.texte(), ['Musique et paroles', 'ligne d’essai 1', 'Morceau d’essai, Groupe d’essai']);
  const n = w.dessins; await w.avancer(60);
  assert.ok(w.dessins - n <= 60 && w.dessins > n, String(w.dessins - n));
  assert.equal(w.requetes.length, 0);
  assert.equal(w.minuteurs, 0);
  assert.ok(w.dessin.some(c => c.startsWith('rect 20 146 ')));
});

essai('pause : un seul dessin (icône), puis plus rien', async () => {
  const w = monde({ media: morceau({ position: 20 }) });
  const n = w.dessins; await w.joue(morceau({ position: 20, playing: false }));
  assert.equal(w.dessins, n + 1);
  assert.ok(w.dessin.some(c => c.includes('E768')));
  await w.joue(morceau({ position: 20, playing: false })); await w.avancer(30);
  assert.equal(w.dessins, n + 1);
});

essai('morceau suivant : l’ancienne ligne disparaît', async () => {
  const w = monde({ media: morceau({ lyric: 'ligne d’essai 1', position: 50 }) });
  await w.joue(morceau({ title: 'Deuxième essai' }));
  assert.deepEqual(w.texte(), ['Musique et paroles', '♪', 'Deuxième essai, Groupe d’essai']);
});

essai('paroles absentes, lrclib coupé : « ♪ » et aucun envoi', async () => {
  const w = monde({ media: morceau() }); await w.avancer(20);
  assert.equal(w.texte()[1], '♪'); assert.equal(w.requetes.length, 0);
});

essai('paroles absentes, lrclib activé : « Pas de paroles », gardé en mémoire', async () => {
  const w = monde({ media: morceau(), reglages: { lrclib: '1' } });
  await w.avancer(2); assert.equal(w.requetes.length, 0, 'pas avant 3 secondes');
  await w.avancer(10);
  assert.equal(w.requetes.length, 1);
  assert.equal(w.texte().slice(1, -1).join(' '), 'Pas de paroles pour ce morceau');
  const w2 = monde({ media: morceau(), reglages: { lrclib: '1' }, memoire: w.memoire });
  await w2.avancer(10); assert.equal(w2.requetes.length, 0);
});

essai('lrclib activé : seuls artiste, titre et durée partent, la ligne suit la lecture', async () => {
  const w = monde({ media: morceau(), reglages: { lrclib: '1' }, web: trouve });
  await w.avancer(3);
  const u = new URL(w.requetes[0].url);
  assert.equal(u.origin + u.pathname, 'https://lrclib.net/api/get');
  assert.deepEqual([...u.searchParams.keys()], ['artist_name', 'track_name', 'duration']);
  assert.deepEqual({ ...w.requetes[0].o.headers }, { 'Lrclib-Client': 'cyberos-musique 1.0.0' });
  assert.equal(w.texte()[1], 'ligne d’essai 1');
  await w.avancer(2); assert.equal(w.texte()[1], 'ligne d’essai 2');
  await w.avancer(5); assert.equal(w.texte()[1], 'ligne d’essai 3');
  assert.equal(w.requetes.length, 1);
});

essai('fichier local (ligne dès 0:00) : rien ne part, même avec lrclib activé', async () => {
  const w = monde({ media: morceau({ lyric: '♪' }), reglages: { lrclib: '1' }, web: trouve });
  await w.avancer(10);
  await w.joue({ ...w.media, lyric: 'ligne d’essai du fichier' });
  assert.equal(w.requetes.length, 0); assert.equal(w.texte()[1], 'ligne d’essai du fichier');
});

essai('fichier local dont la 1re ligne tarde : la demande part, le fichier passe ensuite devant', async () => {
  const w = monde({ media: morceau(), reglages: { lrclib: '1' }, web: trouve });
  await w.avancer(5); assert.equal(w.requetes.length, 1);
  await w.joue({ ...w.media, lyric: 'ligne d’essai du fichier' });
  assert.equal(w.texte()[1], 'ligne d’essai du fichier');
});

essai('vidéo longue, direct sans artiste : rien ne part', async () => {
  for (const m of [morceau({ duration: 3600 }), morceau({ artist: '' }), morceau({ duration: 20 })]) {
    const w = monde({ media: m, reglages: { lrclib: '1' } });
    await w.avancer(10); assert.equal(w.requetes.length, 0);
  }
});

essai('titre de vidéo « Artiste - Titre » : nettoyé, puis un second essai', async () => {
  const w = monde({ reglages: { lrclib: '1' }, media: morceau({ artist: 'Chaîne d’essai - Topic', title: 'Groupe - Air d’essai (Clip officiel)' }) });
  await w.avancer(5);
  const p = w.requetes.map(r => new URL(r.url).searchParams).map(q => [q.get('artist_name'), q.get('track_name')]);
  assert.deepEqual(p, [['Chaîne d’essai', 'Groupe - Air d’essai'], ['Groupe', 'Air d’essai']]);
});

essai('panne réseau : message, pas de nouvelle demande, rien gardé', async () => {
  const w = monde({ media: morceau(), reglages: { lrclib: '1' }, web: () => new Error('coupé') });
  await w.avancer(20);
  assert.equal(w.requetes.length, 1); assert.equal(w.memoire.paroles, undefined);
  assert.equal(w.texte().slice(1, -1).join(' '), 'Paroles indisponibles pour le moment');
});

essai('titre très long, paroles longues, « ; » et retours à la ligne', async () => {
  const w = monde({ media: morceau({ title: 'Un titre vraiment interminable '.repeat(12), artist: 'Collectif au nom lui aussi beaucoup trop long pour la ligne', lyric: 'ligne d’essai très longue ; '.repeat(15) + '\nfin' }) });
  const t = w.texte();
  assert.equal(t.length, 4, 'titre, deux lignes de paroles, légende');
  assert.ok(t[2].endsWith('…'));
  assert.match(t[3], /…, Collectif .*…$/);
  assert.ok(!w.dessin.some(c => c.includes(';')));
  const s = monde({ media: morceau({ title: 'x'.repeat(500), artist: '', lyric: '漢'.repeat(80) }) });
  assert.ok(s.texte().every(x => x.length <= 100));
});

essai('plein écran : désabonné, aucun dessin ni envoi, puis reprise', async () => {
  const w = monde({ media: morceau(), reglages: { lrclib: '1' }, web: trouve });
  w.visible(false);
  assert.equal(w.abonnes.size, 0);
  const n = w.calques.length;
  await w.joue(morceau({ title: 'Pendant le jeu', position: 30 })); await w.avancer(30);
  w.surMedia({ tone: '#203040', title: 'Pendant le jeu', playing: true });
  assert.equal(w.calques.length, n); assert.equal(w.requetes.length, 0);
  w.visible(true);
  assert.equal(w.abonnes.size, 1);
  assert.ok(w.texte().includes('Pendant le jeu, Groupe d’essai'));
});

essai('couleur de la pochette : éclaircie si elle est sombre', async () => {
  const w = monde({ media: morceau({ position: 100 }) });
  w.surMedia({ tone: '#101840' });
  const c = w.dessin.find(x => /^rect 20 146 145 /.test(x)).split(' ').pop();
  assert.ok(lum(rvb(c)) >= 0.4, c);
});

essai('boutons : précédent, lecture, suivant, et rien si on relâche ailleurs', async () => {
  const w = monde({ media: morceau() });
  w.emettre('space', { w: 1920, h: 1080, full: false, screens: [{ id: 'A', w: 1920, h: 1080 }] });
  const clic = (x, y, fin = [x, y]) => {
    w.emettre('layer', { name: 'musique', type: 'down', button: 0, x, y });
    w.emettre('layer', { name: 'musique', type: 'up', button: 0, x: fin[0], y: fin[1] });
  };
  const ox = 1920 - 330 - 24, oy = 64;
  for (const dx of [107, 165, 223]) clic(ox + dx, oy + 186);
  clic(ox + 165, oy + 186, [ox + 20, oy + 20]);
  assert.deepEqual(w.ordres, ['previous', 'playPause', 'next']);
});

essai('déplacement d’un écran 1080p vers un écran 4K, puis écran débranché', async () => {
  const w = monde({ media: morceau() });
  const deux = [{ id: 'A', w: 1920, h: 1080 }, { id: 'B', w: 2560, h: 1440 }];
  w.emettre('space', { w: 1920, h: 1080, full: false, screens: deux });
  const ox = 1566, oy = 64;
  w.emettre('layer', { name: 'musique', type: 'down', button: 0, x: ox + 40, y: oy + 20 });
  w.emettre('layer', { name: 'musique', type: 'move', button: 0, x: 2000, y: 100, over: { screen: 'B', x: 500, y: 300 } });
  w.emettre('layer', { name: 'musique', type: 'up', button: 0, x: 2000, y: 100 });
  assert.deepEqual(w.memoire.place, { x: 460, y: 280, screen: 'B' });
  w.emettre('space', { w: 1920, h: 1080, full: false, screens: [deux[0]] });
  assert.equal(w.calques.at(-1).v.screen, '');
  assert.deepEqual(w.memoire.place.screen, 'B', 'la place choisie reste');
  w.emettre('space', { w: 1920, h: 1080, full: false, screens: deux });
  assert.deepEqual(w.calques.at(-1).v, { screen: 'B', x: 460, y: 280 });
});

essai('mémoire des paroles : 30 morceaux au plus, effaçable', async () => {
  const w = monde({ reglages: { lrclib: '1' }, web: trouve });
  for (let i = 0; i < 40; i++) { await w.joue(morceau({ title: 'Essai ' + i })); await w.avancer(3); }
  assert.equal(w.memoire.paroles.length, 30);
  w.emettre('act', { act: 'oublier' });
  assert.equal(w.memoire.paroles, undefined);
  assert.equal(w.texte()[1], '♪');
});

essai('fiche plugin.ini : pas de lyrics=online, lrclib coupé au départ', async () => {
  const lignes = ini.split('\n').filter(l => l && !l.startsWith('#'));
  assert.ok(!lignes.some(l => l.startsWith('lyrics=')));
  assert.ok(lignes.includes('cover=1') && lignes.includes('text={lyric}'));
  assert.ok(lignes.some(l => /^set=lrclib \|.*\| switch 0$/.test(l)));
});

// Contraste calculé (pas mesuré à l'écran) : voile seul posé sur un fond tout blanc.
function rvb(h) { return [1, 3, 5].map(i => parseInt(h.slice(i, i + 2), 16)); }
function lum(c) { const l = c.map(v => (v /= 255) <= 0.04045 ? v / 12.92 : ((v + 0.055) / 1.055) ** 2.4); return 0.2126 * l[0] + 0.7152 * l[1] + 0.0722 * l[2]; }
essai('contraste du texte sur fond blanc, réglage de départ : au moins 4,5', async () => {
  const w = monde({ media: morceau() });
  const v = w.dessin[0].split(' ').pop(), a = parseInt(v.slice(7), 16) / 255;
  const fond = rvb(v).map(c => c * a + 255 * (1 - a));
  const doux = 0xd6 / 255;
  for (const [nom, c] of [['blanc', [255, 255, 255]], ['atténué', fond.map(f => 255 * doux + f * (1 - doux))]]) {
    const r = (lum(c) + 0.05) / (lum(fond) + 0.05);
    console.log(`    texte ${nom} : ${r.toFixed(2)}`);
    assert.ok(r >= 4.5, nom + ' ' + r);
  }
});

let rates = 0;
for (const [nom, f] of essais) {
  try { await f(); console.log('ok    ' + nom); }
  catch (e) { rates++; console.log('RATÉ  ' + nom + '\n      ' + e.message); }
}
console.log(`${essais.length - rates}/${essais.length} essais réussis`);
process.exit(rates ? 1 : 0);
