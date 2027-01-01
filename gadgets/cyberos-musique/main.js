// @ts-check
// CYBEROS : « Musique et paroles ». Un calque de bureau qui ne se redessine que sur un évènement
// de DeskGlaze, et seulement si l'image change. Aucun minuteur.

const NOM = 'musique';
const L = 330, H = 224;                 // taille en points
const BARRE = { x: 20, y: 146, l: 290, h: 5 };
const BOUTONS = [
  { act: 'previous', x: 107 },
  { act: 'playPause', x: 165 },
  { act: 'next', x: 223 },
];
const BY = 186, RAYON = 24;
const BLANC = '#FFFFFF', DOUX = '#FFFFFFD6', ACCENT = '#A8D4FF';
const LRCLIB = 'https://lrclib.net/api/get';
const GARDES = 30;                      // morceaux dont les paroles restent sur le PC
const OUBLI_VIDE = 7 * 86400000;        // « rien trouvé » est redemandé après 7 jours
const ATTENTE = 3;                      // secondes de lecture avant de demander à lrclib

/** @typedef {[number, string][]} Lignes */
/** @typedef {{cle:string, debut:number|null, hote:boolean, lignes:Lignes|null, etat:string}} Morceau */
/** @typedef {{x:number, y:number, screen:string}} Place */

/** @type {DGMedia|null} */ let media = null;
/** @type {Morceau|null} */ let morceau = null;
/** @type {(()=>void)|null} */ let arretProgres = null;
/** @type {any} */ let espace = null;
/** @type {Place|null} */ let choisie = desk.storage.get('place', /** @type {Place|null} */ (null));
/** @type {Place} */ let place = choisie ?? { x: 40, y: 60, screen: '' };
/** @type {{dx:number, dy:number, x0:number, y0:number, act:string|null, bouge:boolean}|null} */ let prise = null;
let teinte = ACCENT;
let visible = true;
let dernier = '';

// ---------- Texte ----------

/** Une ligne de dessin ne doit contenir ni « ; » ni caractère de contrôle. @param {unknown} s */
const propre = s => String(s ?? '').replace(/;/g, ',').replace(/[\u0000-\u001f\u007f-\u009f]+/g, ' ').replace(/\s+/g, ' ').trim();

/** Largeur estimée : l'extension ne peut pas mesurer le texte. @param {string} s @param {number} corps */
function largeur(s, corps) {
  let n = 0;
  for (const c of s) {
    const u = c.codePointAt(0) ?? 0;
    if (u >= 0x2e80) n += 1.1;
    else if ('iIl.,:\'’!|'.includes(c)) n += 0.29;
    else if ('fjrt()[] '.includes(c)) n += 0.37;
    else if ('mw'.includes(c)) n += 0.86;
    else if ('MW@'.includes(c)) n += 0.95;
    else if (c !== c.toLowerCase()) n += 0.69;
    else n += 0.57;
  }
  return n * corps;
}

/** Coupe avec « … ». @param {string} s @param {number} corps @param {number} max */
function couper(s, corps, max) {
  if (largeur(s, corps) <= max) return s;
  const c = Array.from(s);
  while (c.length && largeur(c.join('') + '…', corps) > max) c.pop();
  return c.join('').trimEnd() + '…';
}

/** Répartit sur quelques lignes. @param {string} s @param {number} corps @param {number} max @param {number} nb */
function replier(s, corps, max, nb) {
  const mots = s.split(' ');
  /** @type {string[]} */ const lignes = [];
  let ligne = '';
  for (let i = 0; i < mots.length; i++) {
    const essai = ligne ? ligne + ' ' + mots[i] : mots[i];
    if (largeur(essai, corps) <= max) { ligne = essai; continue; }
    if (lignes.length === nb - 1) return [...lignes, couper(ligne ? ligne + ' ' + mots.slice(i).join(' ') : mots.slice(i).join(' '), corps, max)];
    if (ligne) lignes.push(ligne);
    ligne = largeur(mots[i], corps) <= max ? mots[i] : couper(mots[i], corps, max);
  }
  return ligne ? [...lignes, ligne] : lignes;
}

/** « Titre, Artiste » sur une ligne, sans faire disparaître l'artiste. @param {string} titre @param {string} artiste */
function legende(titre, artiste) {
  if (!artiste) return couper(titre, 16, 290);
  if (largeur(titre + ', ' + artiste, 16) <= 290) return titre + ', ' + artiste;
  const a = couper(artiste, 16, 130);
  return couper(titre, 16, 290 - largeur(', ' + a, 16)) + ', ' + a;
}

// ---------- Couleur de la pochette ----------

/** Éclaircit la teinte jusqu'à ce qu'elle se voie sur le verre sombre. @param {string} t */
function accent(t) {
  if (!/^#[0-9a-f]{6}$/i.test(t)) return ACCENT;
  let c = [1, 3, 5].map(i => parseInt(t.slice(i, i + 2), 16));
  const lin = (/** @type {number} */ v) => { v /= 255; return v <= 0.04045 ? v / 12.92 : ((v + 0.055) / 1.055) ** 2.4; };
  const lum = () => 0.2126 * lin(c[0]) + 0.7152 * lin(c[1]) + 0.0722 * lin(c[2]);
  for (let i = 0; i < 20 && lum() < 0.4; i++) c = c.map(v => Math.round(v + (255 - v) * 0.15));
  return '#' + c.map(v => v.toString(16).padStart(2, '0')).join('').toUpperCase();
}

const voile = () => {
  const v = Number(desk.settings.voile ?? 68);
  const a = Math.round(Math.max(0, Math.min(90, Number.isFinite(v) ? v : 68)) * 2.55);
  return '#121A3C' + a.toString(16).padStart(2, '0').toUpperCase();
};

// ---------- Dessin ----------

/** La grande phrase et son style. */
function phrase() {
  const m = media, t = morceau;
  if (!m || !t) return { texte: '', calme: true };
  if (t.hote) return { texte: propre(m.lyric) || '♪', calme: false };
  if (t.lignes) return { texte: ligneA(t.lignes, m.position) || '♪', calme: false };
  const etats = /** @type {Record<string,string>} */ ({
    cherche: 'Recherche des paroles…',
    rien: 'Pas de paroles pour ce morceau',
    instrumental: 'Morceau instrumental',
    erreur: 'Paroles indisponibles pour le moment',
  });
  return { texte: etats[t.etat] ?? '♪', calme: true };
}

function dessin() {
  const d = [
    `rect 0 0 ${L} ${H} 30 ${voile()}`,
    `bold 20 12 290 26 15 l ${DOUX} Musique et paroles`,
  ];
  if (!media) {
    replier('Lance un morceau dans Spotify, YouTube ou une autre appli', 20, 270, 3)
      .forEach((l, i) => d.push(`bold 20 ${78 + i * 30} 290 30 20 c ${BLANC} ${l}`));
    return d;
  }
  const couleur = accent(teinte);
  const p = phrase();
  const corps = p.calme ? 18 : 22;
  replier(p.texte, corps, 290, 2).forEach((l, i) => d.push(`bold 20 ${52 + i * 28} 290 28 ${corps} l ${p.calme ? DOUX : BLANC} ${l}`));
  const bas = legende(propre(media.title), propre(media.artist));
  if (bas) d.push(`text 20 112 290 24 16 l ${DOUX} ${bas}`);
  d.push(`rect ${BARRE.x} ${BARRE.y} ${BARRE.l} ${BARRE.h} 2.5 #FFFFFF38`);
  const part = media.duration > 0 ? Math.max(0, Math.min(1, media.position / media.duration)) : 0;
  if (part > 0) d.push(`rect ${BARRE.x} ${BARRE.y} ${Math.max(BARRE.h, Math.round(BARRE.l * part))} ${BARRE.h} 2.5 ${couleur}`);
  for (const b of BOUTONS) {
    const icone = b.act === 'previous' ? 'E892' : b.act === 'next' ? 'E893' : media.playing ? 'E769' : 'E768';
    // Imitation de verre : fond dégradé, reflet en haut, liseré clair.
    d.push(
      `circle ${b.x} ${BY} ${RAYON} ${b.act === 'playPause' ? `g(90,${couleur}@0.5,${couleur}@0.22)` : 'g(90,#FFFFFF@0.24,#FFFFFF@0.08)'}`,
      `rect ${b.x - 10} ${BY - 20} 20 8 4 g(90,#FFFFFF@0.24,#FFFFFF@0.02)`,
      `ring ${b.x} ${BY} ${RAYON - 0.6} 1.2 1 #FFFFFF55`,
      `icon ${b.x - 9} ${BY - 9} 18 ${icone} ${BLANC}`,
    );
  }
  return d;
}

/** N'envoie au calque que ce qui a changé. */
function afficher() {
  if (!visible) return;
  const d = dessin(), s = d.join('\n');
  if (s === dernier) return;
  dernier = s;
  desk.layer(NOM, { draw: d });
}

// ---------- Paroles de lrclib.net ----------

/** @param {string} s @returns {Lignes} */
function lireLRC(s) {
  /** @type {Lignes} */ const v = [];
  let decalage = 0;
  for (const brut of String(s).replace(/^\ufeff/, '').split('\n')) {
    let r = brut.trim();
    const o = /^\[offset:\s*([+-]?\d+)\]$/.exec(r);
    if (o) { decalage = Number(o[1]) / 1000; continue; }
    const temps = [];
    for (let m; (m = /^\[(\d+):(\d+(?:[.:]\d+)?)\]/.exec(r));) {
      temps.push(Number(m[1]) * 60 + Number(m[2].replace(':', '.')));
      r = r.slice(m[0].length).trim();
    }
    for (const t of temps) v.push([t, r]);
  }
  return v.map(([t, l]) => /** @type {[number,string]} */ ([t - decalage, l])).sort((a, b) => a[0] - b[0]);
}

/** @param {Lignes} lignes @param {number} pos */
function ligneA(lignes, pos) {
  let texte = '';
  for (const [t, l] of lignes) { if (t > pos + 0.15) break; texte = l; }
  return propre(texte);
}

/** @returns {{k:string, l:string, e:string, d:number}[]} */
const gardes = () => desk.storage.get('paroles', []);

/** @param {string} k @param {string} l @param {string} e */
function garder(k, l, e) {
  const v = gardes().filter(x => x.k !== k);
  v.push({ k, l: l.slice(0, 16000), e, d: Date.now() });
  try { desk.storage.set('paroles', v.slice(-GARDES)); } catch (err) { console.warn(String(err)); }
}

/** Retire les ajouts courants des titres de vidéos. @param {string} titre */
const titreNet = titre => titre.replace(/\s*[([][^)\]]*(official|officiel|clip|lyrics?|paroles|audio|vid[ée]o|visuali[sz]er|\bMV\b|\b4K\b|\bHD\b)[^)\]]*[)\]]/gi, '').trim() || titre;
/** @param {string} artiste */
const artisteNet = artiste => artiste.replace(/\s+-\s+Topic$/i, '').replace(/VEVO$/, '').trim() || artiste;

/** @param {string} artiste @param {string} titre @param {number} duree */
async function demander(artiste, titre, duree) {
  let url = `${LRCLIB}?artist_name=${encodeURIComponent(artiste)}&track_name=${encodeURIComponent(titre)}`;
  if (duree > 0) url += `&duration=${Math.round(duree)}`;
  const r = await fetch(url, { headers: { 'Lrclib-Client': 'cyberos-musique 1.0.0' } });
  if (r.status === 404) return { l: '', e: 'rien' };
  if (!r.ok) throw new Error('HTTP ' + r.status);
  const j = await r.json();
  if (j.instrumental) return { l: '', e: 'instrumental' };
  return j.syncedLyrics ? { l: String(j.syncedLyrics), e: 'trouve' } : { l: '', e: 'rien' };
}

/** @param {Morceau} t @param {{l:string, e:string}} r */
function poser(t, r) {
  t.etat = r.e;
  t.lignes = r.l ? lireLRC(r.l) : null;
  if (t.lignes && !t.lignes.length) { t.lignes = null; t.etat = 'rien'; }
}

/** @param {Morceau} t @param {DGMedia} m */
async function chercher(t, m) {
  const artiste = artisteNet(propre(m.artist)), titre = titreNet(propre(m.title));
  // Sans artiste, ou hors de la durée d'une chanson (vidéo, direct), rien ne part.
  if (!artiste || !titre || (m.duration > 0 && (m.duration < 40 || m.duration > 900))) { t.etat = 'rien'; return; }
  t.etat = 'cherche';
  try {
    let r = await demander(artiste, titre, m.duration);
    const i = titre.indexOf(' - ');
    // Vidéos « Artiste - Titre » publiées par une autre chaîne : un second essai.
    if (r.e === 'rien' && i > 0 && morceau === t) r = await demander(titre.slice(0, i), titre.slice(i + 3), m.duration);
    garder(t.cle, r.l, r.e);
    poser(t, r);
  } catch (err) {
    t.etat = 'erreur';
    console.warn(String(err));
  }
  if (morceau === t) afficher();
}

// ---------- Évènements de la musique ----------

/** @param {DGMedia|null} m */
function progres(m) {
  media = m && m.title ? m : null;
  if (!media) { morceau = null; return afficher(); }
  const cle = media.artist + '\n' + media.title;
  if (morceau?.cle !== cle) morceau = { cle, debut: null, hote: false, lignes: null, etat: '' };
  const t = morceau;
  // Une ligne venue de DeskGlaze (ton fichier .lrc) passe avant tout le reste.
  if (media.lyric) t.hote = true;
  if (!t.hote && !t.etat && desk.settings.lrclib === '1') {
    const deja = gardes().find(x => x.k === cle && (x.l || Date.now() - x.d < OUBLI_VIDE));
    if (deja) poser(t, deja);
    else if (media.playing) {
      if (t.debut === null || media.position < t.debut) t.debut = media.position;
      if (media.position - t.debut >= ATTENTE) chercher(t, media);
    }
  }
  afficher();
}

function suivre() {
  if (!arretProgres) arretProgres = desk.media.onProgress(progres);
}

/** Calque caché, couvert, écran éteint, plein écran ou jeu : plus rien du tout. @param {boolean} v */
function montrer(v) {
  if (v === visible) return;
  visible = v;
  if (v) suivre();               // DeskGlaze renvoie aussitôt l'état, qui redessine si besoin
  else { arretProgres?.(); arretProgres = null; }
}

// ---------- Place sur l'écran ----------

const ecrans = () => /** @type {any[]} */ (espace?.screens ?? (espace ? [espace] : []));
const idPrincipal = () => ecrans()[0]?.id ?? '';

/** La place choisie si son écran est là, sinon en haut à droite de l'écran principal. @returns {Place} */
function placeVoulue() {
  const tous = ecrans();
  if (!tous.length) return choisie ?? place;
  const cible = choisie && (choisie.screen ? tous.find(s => s.id === choisie?.screen) : tous[0]);
  const s = cible || tous[0];
  // Hauteur fixe par défaut : une barre qui se masque ne doit pas faire bouger le gadget.
  const p = cible && choisie ? choisie : { x: s.w - L - 24, y: 64, screen: '' };
  return {
    x: Math.max(0, Math.min(p.x, s.w - L)),
    y: Math.max(0, Math.min(p.y, s.h - H)),
    screen: s === tous[0] ? '' : s.id,
  };
}

/** @param {Place} p */
function deplacer(p) {
  if (p.x === place.x && p.y === place.y && p.screen === place.screen) return;
  const change = p.screen !== place.screen;
  place = p;
  desk.layer(NOM, change ? { screen: p.screen, x: p.x, y: p.y } : { x: p.x, y: p.y });
}

function retenir() { choisie = { ...place }; desk.storage.set('place', choisie); }

/** @param {number} x @param {number} y */
const boutonA = (x, y) => media ? BOUTONS.find(b => Math.hypot(x - b.x, y - BY) <= RAYON)?.act ?? null : null;

desk.on('layer', (/** @type {any} */ e) => {
  if (e.name !== NOM) return;
  if (e.type === 'place') { deplacer({ x: e.x, y: e.y, screen: place.screen }); return retenir(); }
  if (e.button !== 0) return;
  if (e.type === 'down') {
    const dx = e.x - place.x, dy = e.y - place.y;
    prise = { dx, dy, x0: e.x, y0: e.y, act: boutonA(dx, dy), bouge: false };
  } else if (e.type === 'move' && prise && !prise.act) {
    const ecran = e.over ? (e.over.screen === idPrincipal() ? '' : e.over.screen) : place.screen;
    if (!prise.bouge && ecran === place.screen && Math.hypot(e.x - prise.x0, e.y - prise.y0) < 5) return;
    prise.bouge = true;
    const ici = e.over ?? e;
    deplacer({ x: ici.x - prise.dx, y: ici.y - prise.dy, screen: ecran });
  } else if (e.type === 'up' && prise) {
    const p = prise; prise = null;
    if (p.act) {
      if (boutonA(e.x - place.x, e.y - place.y) === p.act) desk.media[/** @type {'previous'|'playPause'|'next'} */ (p.act)]();
    } else if (p.bouge) retenir();
  }
});

desk.on('space', s => {
  espace = s;
  if (!prise && !s.full) deplacer(placeVoulue());
});

// ---------- Réglages, menu, démarrage ----------

desk.on('set', () => {
  if (morceau && !morceau.hote) Object.assign(morceau, { lignes: null, etat: '', debut: null });
  desk.layer(NOM, { material: /** @type {string} */ (desk.settings.verre) || 'liquid' });
  if (visible && media) progres(media);
  else afficher();
});

desk.on('act', ({ act }) => {
  if (act === 'replacer') {
    choisie = null;
    desk.storage.remove('place');
    deplacer(placeVoulue());
  } else if (act === 'oublier') {
    desk.storage.remove('paroles');
    // « oublie » n'est pas redemandé tout de suite et affiche « ♪ ».
    if (morceau) Object.assign(morceau, { lignes: null, etat: 'oublie' });
    afficher();
  }
});

dernier = dessin().join('\n');
desk.layer(NOM, {
  screen: place.screen,
  x: place.x, y: place.y, w: L, h: H,
  level: 'desktop', hit: true,
  glass: 30, material: desk.settings.verre || 'liquid',
  draw: dernier.split('\n'),
});

desk.media.on(v => {
  teinte = v.tone || '';
  afficher();
});
desk.layer.onVisibility(s => {
  if (s.name === NOM && s.reason !== 'removed') montrer(s.visible);
});
if (visible) suivre();
