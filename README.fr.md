# CYBEROS

[English](README.md) · **Français**

[![Licence : MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

Un projet personnel pour se fabriquer son propre Windows 11 : léger, sûr, réglé pour les jeux, puis beau. À partir de l'ISO officielle, sans couper aucune protection.

**C'est un projet en cours. Il n'est pas prêt pour un usage quotidien.** Toute aide est la bienvenue.

![Le bureau dessiné par le moteur : à gauche l'heure en points lumineux, la musique et la semaine, à droite deux photos, la lune, le processeur, la carte graphique et la mémoire, en bas la barre en verre avec un chat endormi dessus](docs/bureau.webp)

Cette image est dessinée par le moteur lui-même, avec des données et des icônes d'exemple.

## Les parties du projet

État au 2 janvier 2027.

| Partie | Ce que c'est | Ce qui marche | Ce qui manque ou n'est pas essayé |
|---|---|---|---|
| [Ton ISO CyberOS](iso/) | Un menu à double-clic qui prend l'ISO officielle de Windows 11 et fabrique la tienne. Ou qui installe CyberOS dans un seul fichier, à côté de ton Windows | Fabriquée sous Windows en 2 minutes, puis installée pour de vrai dans des machines virtuelles, avec TPM et démarrage sécurisé. Les 1 066 fichiers de Microsoft restent identiques | Pas encore essayée sur un vrai PC, ni avec l'édition Famille |
| [Mode jeu](jeu/) | Un programme de 60 Ko, en C. Pendant une partie, les programmes de fond passent en mode efficacité, sur un quart des cœurs. Ensuite, tout revient | Essayé avec un faux jeu sur Windows 11 et Windows Server 2025, même quand le programme est tué en pleine partie | Pas encore essayé avec un vrai jeu |
| [Recherche](lanceur/) | Alt + Espace, quelques lettres, Entrée. Une petite fenêtre en C à la place du panneau de recherche de Windows | Essayée sur Windows 11 et Windows Server 2025 : elle trouve applis et réglages, calcule, et ne tourne que pendant qu'on s'en sert | Elle ne cherche pas dans les fichiers : elle passe la main à l'Explorateur |
| [Mesure d'un jeu](mesure_jeu/) | Un script qui compte les images par seconde d'un vrai jeu avec [PresentMon](https://github.com/GameTechDev/PresentMon), et dit si un écart est vrai ou non | Retrouve au dixième près le rythme d'un faux jeu : 100, 116,4 et 90 images par seconde | Pas encore essayée avec un vrai jeu |
| [Maquette de l'interface](bureau/) | Une seule page HTML : verre liquide en WebGL2, 11 fonds animés doucement, des gadgets, un panneau de réglages appelé « Atelier » | 56 essais automatiques réussis dans Chromium. Affichage vérifié dans WebKitGTK | Pas essayée sur un vrai iPhone. La musique, les mesures et les machines virtuelles sont simulées |
| [Moteur des fonds](moteur/) | Un programme Windows qui anime les fonds derrière les icônes. C et Direct3D 11 | Démarre et reste derrière les icônes sur Windows 11 25H2 et Windows Server 2025, sur des machines d'essai sans carte graphique, et sur un PC de tous les jours en Windows 11 26H2, avec un écran 1080p et un écran 4K. Lit aussi tes vidéos et tes images | Essayé sur une seule carte graphique, une Radeon |
| [Animer une image](animateur/) | Une page web qui anime une image fixe : ciel, feuilles, eau, lumières, brume, pluie, pétales, neige | Trouve le ciel et les lumières, se corrige au pinceau, enregistre un .jpg normal que le moteur sait animer. Essayé dans Chromium | Pas essayé sur un vrai téléphone |
| [Barre et gadgets](moteur/src/) | Le même programme dessine une barre d'applis en verre et des gadgets : heure, musique, semaine, lune, processeur, carte graphique, mémoire, photos | Sur de vrais Windows jetables : la barre remplace celle de Windows, ouvre et range les applis, lit la musique en cours, se cache en plein écran, et tout revient à l'arrêt, même si le programme est tué | Toute neuve. Les gadgets se mettent sur un écran à la fois, au choix. La température ne se lit que sur une carte AMD |
| [Profil de nettoyage](recette/) | Niveau 1 : un profil pour [Win11Debloat](https://github.com/Raphire/Win11Debloat) qui enlève les publicités, les applis et la collecte inutiles. Niveau 2 : un script, avec retour en arrière, pour les services, les tâches et les réglages | Les deux niveaux appliqués sur un Windows 11 25H2 jetable. Les réglages de sécurité sont les mêmes avant et après. Dans une machine virtuelle : 330 Mo de mémoire et 16 programmes en moins | Rien n'a été appliqué sur un PC utilisé tous les jours. Aucun gain de FPS n'est mesuré ni promis |

### Ton ISO CyberOS

Double-clique sur `iso/CyberOS.cmd` : un menu s'ouvre.

1. **Essayer CyberOS à côté de ton Windows.** CyberOS tient dans un seul fichier, et un choix apparaît au démarrage. Aucune partition n'est créée ni effacée. Le choix 2 enlève tout et remet le démarrage d'avant.
2. **Fabriquer une ISO**, pour une clé USB ou une machine virtuelle. L'installation te demande toujours sur quel disque aller : rien ne s'efface tout seul.
3. **Mesurer un jeu**, avant et après.

- **Les fichiers de Microsoft ne sont pas modifiés.** L'ISO gagne un fichier de réponses et un dossier de réglages, c'est tout.
- **Deux niveaux.** « CyberOS » n'enlève rien d'utile. « Maximum » remplace aussi la recherche de Windows par celle de CyberOS, et retire l'impression, l'index des fichiers et les liens avec le téléphone.
- **Les protections restent** : TPM, démarrage sécurisé, Defender, pare-feu, SmartScreen, contrôle de compte, mises à jour. Le [Store, Xbox, Game Bar, Photos et winget](iso/installation/recette.json) aussi. Une seule reste éteinte, le Contrôle intelligent des applications : d'après [Microsoft](https://support.microsoft.com/fr-fr/windows/security/threat-malware-protection/smart-app-control-frequently-asked-questions), il ne s'active pas quand les données facultatives sont coupées. Actif, il bloquerait aussi le mode jeu et la recherche, qui ne sont pas signés.
- **Ton ISO contient Windows : garde-la pour toi.** Ce dépôt ne contient que la fabrique. Il te faut une licence de Windows 11, ou la [version d'évaluation](https://www.microsoft.com/fr-fr/evalcenter/download-windows-11-enterprise) de 90 jours pour essayer.

| Au repos | Windows d'origine | CyberOS | CyberOS maximum |
|---|---|---|---|
| Programmes ouverts | 120 | 101 | 68 |
| Services | 80 | 72 | 69 |
| Mémoire réservée | 1 717 Mo | 1 306 Mo | 1 012 Mo |
| Mémoire occupée | 2 029 Mo | 1 639 Mo | 1 286 Mo |
| Données envoyées en 5 minutes | 30 Ko | 3 Ko | 4 Ko |
| Place sur le disque | 22,0 Go | 17,9 Go | 17,5 Go |

Mesuré le 2 janvier 2027 dans des machines virtuelles (4 cœurs, 8 Go), avec la version d'évaluation de Windows 11 Entreprise 26H2 : sept minutes de calme, puis cinq minutes de mesure. Deux installations de chaque version, trois ou quatre mesures, moyenne.

- **Plus calme et plus vite prêt.** Entre l'origine et « maximum », sur deux machines de même vitesse, le démarrage passe de 26 à 20 secondes, et le travail de fond de 31 à 18 secondes de processeur en cinq minutes.
- **Ce n'est pas un gain d'images par seconde.** Un Windows nettoyé ne rend pas un jeu plus rapide à lui seul : [LTT Labs](https://www.lttlabs.com/articles/2026/11/25/fix-windows-or-switch-to-linux) n'a pas trouvé d'écart net. Ce qui compte, c'est ce qui tourne pendant la partie, d'où le mode jeu.
- **Ce qui reste est surtout de la sécurité.** Defender prend environ 250 Mo. Il reste.
- **Récrire tout le bureau de Windows** ferait gagner moins de 60 Mo de plus, mesuré en arrêtant l'Explorateur et le menu Démarrer. Le projet garde donc ceux de Windows.

### Mode jeu

`cyberos_jeu.exe` attend, sans rien faire, qu'un jeu passe au premier plan. Alors :

- les programmes de ta liste (navigateurs, lanceurs, IA locale…) passent en mode efficacité, sur un quart des cœurs, les moins rapides ;
- ceux que tu as choisis de fermer se ferment, puis se relancent à la fin, avec les mêmes options ;
- l'alimentation passe en « Performances élevées », puis revient comme avant.

Sur deux écrans, le programme dont tu te sers n'est jamais ralenti. Le jeu lui-même n'est jamais touché : il est seulement reconnu à l'endroit où il est rangé. Aucun crochet, aucune injection.

Essai avec un faux jeu à 240 images par seconde, sur 4 cœurs, le 2 janvier 2027. Deux programmes de fond occupent tous les cœurs : c'est un cas extrême, fabriqué pour l'essai. Images par seconde, médiane de six mesures sur trois machines.

| | Windows Server 2025 | 1 % les plus lentes | Windows 11 (ARM) | 1 % les plus lentes |
|---|---|---|---|---|
| Jeu seul | 238 | 198 | 234 | 106 |
| Avec les deux programmes | 158 | 42 | 162 | 42 |
| Les mêmes, avec le mode jeu | 240 | 227 | 239 | 139 |

Au repos, il prend 0 ms de processeur en 20 secondes et environ 1 Mo de mémoire présente. Sur un PC où rien ne tourne en fond, il ne change rien.

### La recherche

**Alt + Espace**, quelques lettres, **Entrée**. Elle ouvre les applis et les réglages de Windows, calcule (`12*7`), et passe la main à l'Explorateur ou au navigateur. « Éteindre » et « Redémarrer » demandent une confirmation. Rien n'est envoyé sur internet, sauf si tu choisis « sur le web ».

| | Programmes ouverts en permanence | Mémoire |
|---|---|---|
| Recherche de Windows | 7 | 142 Mo |
| Recherche de CyberOS | 0 | rien au repos, 8 Mo pendant qu'elle est ouverte |

Elle s'affiche en un dixième de seconde environ. Pendant une partie, la touche est rendue au jeu. Pour en changer : `recherche=` dans `%LOCALAPPDATA%\CyberOS\jeu.txt`.

### Mesurer un vrai jeu

```powershell
.\mesure_jeu\mesurer_jeu.ps1 -Quoi "mon Windows"
```

Lance ton jeu, appuie sur **F10** : 60 secondes sont mesurées. Refais la même chose avec l'autre réglage, trois fois chacun, puis `-Tableau` compare. Un écart plus petit que celui entre deux mesures du même réglage est affiché « pas prouvé ».

### La maquette

- Le verre courbe l'image sur ses bords, sépare un peu les couleurs et ajoute des reflets.
- Les fonds bougent doucement : ciel, feuilles, pluie, pétales.
- Des gadgets pour la musique et les paroles, le processeur, la carte graphique et la mémoire, les notes et les tâches. Des panneaux pour les jeux, les IA, le labo, les projets GitHub et les machines virtuelles.
- Le fond, la couleur, le dock et les gadgets se règlent dans l'Atelier.

![La maquette dans un navigateur : on déplace un gadget sur un fond animé et le verre courbe l'image, puis des pétales et de la pluie tombent sur deux autres fonds](docs/apercu.webp)

| Bureau avec l'Atelier ouvert | Téléphone |
|---|---|
| <img src="docs/bureau-atelier.webp" width="640" alt="Affichage bureau : le panneau de réglages avec les vignettes des fonds et les options d'animation, sur un fond de nuit avec une lune"> | <img src="docs/telephone.webp" width="200" alt="Affichage téléphone : horloge, champ de recherche et gadgets empilés sur un fond à l'arbre rouge"> |

### La barre et les gadgets

Dans le menu du moteur, près de l'horloge : **Barre et gadgets**. Rien n'est activé au départ.

- **La barre** reprend les applis épinglées dans la barre de Windows, dans le même ordre. Un clic ouvre, montre ou range. Le clic droit propose d'épingler, de déplacer ou de fermer. Glisse une appli dessus pour l'ajouter. La liste est dans `barre.txt`, et `icones/nom.png` remplace une icône.
- **Toutes les fonctions de Windows restent là :** menu Démarrer, recherche, réglages rapides, calendrier. Le menu de la barre remontre celle de Windows un moment, pour les icônes près de l'horloge.
- **Les gadgets** se déplacent en les glissant. Le clic droit les cache ou les remet. Leurs fichiers sont à côté du programme : `gadgets.txt`, `semaine.txt`, le dossier `photos`.
- **La musique** est celle que Windows connaît déjà : Spotify, navigateur, lecteur. Les paroles sont coupées au départ. Si tu les actives, le titre, l'artiste et la durée sont envoyés à [LRCLIB](https://lrclib.net), un service libre et gratuit.
- **Les icônes du bureau** peuvent être cachées, jamais supprimées. Le bouton **Bureau** de la barre les remontre à la place des gadgets.
- **Aucun crochet, aucune injection, aucun fichier de Windows modifié.** La barre de Windows est seulement cachée. Un second exemplaire du programme, endormi, la rend si le premier plante.

### Le moteur des fonds

- Un fond par écran.
- 10, 15 ou 30 images par seconde pour les fonds dessinés, 15 ou 30 pour les vidéos.
- Il se met en pause en plein écran, quand le bureau est caché, quand la session est verrouillée, et après 2 minutes sans souris ni clavier.

### Tes propres fonds

Clique sur l'icône du moteur, près de l'horloge, puis **Fond de l'écran > Ajouter un fond…**. Tu peux choisir :

- une vidéo `.mp4` : elle tourne en boucle, sans le son, et la puce vidéo de la carte graphique la lit ;
- une image `.jpg` ou `.png` : elle est dessinée une seule fois ;
- une image animée, faite avec l'outil ci-dessous.

Les fichiers sont copiés dans le dossier `mes-fonds`, à côté du programme.

Vidéo 4K et écran 1080p ? Range une copie 1080p du même nom dans `mes-fonds/1080p` : les écrans de 1200 lignes au plus lisent cette copie. La puissance reste la même, mais le moteur prend environ 210 Mo de mémoire en moins.

### Animer une image

Ouvre [`animateur/index.html`](animateur/) dans un navigateur, ou choisis **Animer une image** dans le menu du moteur. Rien n'est envoyé sur internet.

<img src="docs/animer.webp" width="720" alt="L'outil : l'image animée à gauche, et à droite ce qui tombe, ce qui bouge, le pinceau et l'ambiance">

1. Pose une image. L'outil trouve le ciel et les lumières.
2. Peins ce qui doit bouger aussi : feuilles et cheveux, eau, brume.
3. Ajoute de la pluie, des pétales, de la neige, des lucioles ou des braises.
4. Enregistre. Tu obtiens un `.jpg` normal, avec l'animation rangée dedans : il s'ouvre partout, et le moteur l'anime.

### Essais sur un vrai Windows

Chaque changement tourne sur des Windows jetables prêtés par GitHub. Les chiffres sont sur la page de chaque [essai](https://github.com/Triplex78654/CyberOS/actions/workflows/premier-lancement.yml). Premiers résultats, 1er janvier 2027, sans carte graphique :

- **Moteur :** il démarre, reste derrière les icônes, revient après un redémarrage de l'explorateur et se ferme proprement. Il prend environ 40 Mo de mémoire en x64. L'essai compare l'écran au fond choisi : 95 % des points correspondent, sur Windows 11 comme sur Windows Server 2025. Une fois fermé, l'ancien bureau est revenu. Il s'arrête complètement (0,00 % du processeur) en plein écran et après 2 minutes sans souris ni clavier, puis il reprend. Son coût graphique ne peut pas être jugé là, car le processeur dessine tout.
- **Tes propres fonds :** l'essai ouvre le menu, ajoute une vidéo avec **Ajouter un fond…** et la voit tourner avec les bonnes couleurs, après plusieurs boucles. Une image animée sortie de l'outil bouge. Une photo de téléphone couchée est redressée, et elle ne coûte rien une fois dessinée. Sur un écran 1080p, la copie 1080p est bien celle qui est lue ; si elle est abîmée, l'originale prend le relais.
- **Barre et gadgets :** l'essai lit l'écran, clique sur la barre, ouvre l'explorateur et les Réglages, coche un cœur, déplace un gadget, passe en plein écran, relance l'explorateur, puis tue le programme. La barre de Windows et les icônes reviennent à chaque fois.
- **Nettoyage, niveau 1 :** l'essai à blanc ne change rien. Le vrai passage prend une minute environ et les 114 valeurs du registre sont en place. Defender, le pare-feu, le contrôle de compte et les mises à jour n'ont pas bougé. Cette image était déjà légère : 4 ou 5 applis seulement ont été enlevées.
- **Nettoyage, niveau 2 :** services, tâches et réglages ont été appliqués puis remis comme avant. Le retrait des vieux composants n'a pas toujours pu être annulé : c'est maintenant une option, coupée au départ.

### Vérifier ton PC pour les jeux

`recette/verifier.ps1` lit les réglages qui freinent les jeux, et les protections que les anti-triche demandent : vitesse de la mémoire, Resizable BAR, fréquence des écrans, TPM, démarrage sécurisé, isolation du noyau. **Il ne change rien** et n'a pas besoin des droits d'administrateur.

```powershell
powershell -ExecutionPolicy Bypass -File recette\verifier.ps1
```

### Ce que gagne le nettoyage

Mesuré dans une machine virtuelle le 1er janvier 2027 : Windows 11 Entreprise 26H2 en français, 8 Go de mémoire, 4 cœurs. Chaque mesure est une moyenne sur une minute, 8 minutes après un redémarrage.

| État | Programmes | Services | Mémoire réservée | Démarrage |
|---|---|---|---|---|
| Windows neuf, 1re mesure | 135 | 89 | 1 966 Mo | 28,1 s |
| Windows neuf, 2e mesure | 141 | 91 | 2 022 Mo | 25,4 s |
| Niveau 1 | 121 | 85 | 1 631 Mo | 32,0 s |
| Niveaux 1 et 2 | 118 | 82 | 1 639 Mo | 31,0 s |
| Les deux, sans impression ni index de recherche | 115 | 79 | 1 585 Mo | 26,0 s |
| Et sans OneDrive ni applis en arrière-plan | 114 | 79 | 1 552 Mo | 26,7 s |

- **Le niveau 1 fait presque tout le gain :** au moins 330 Mo et 14 programmes en moins.
- **Le niveau 2 ne fait pas gagner de mémoire mesurable.** Il arrête 3 services et 6 tâches : il sert à la vie privée, pas à la vitesse.
- **Les options gagnent un peu :** environ 50 Mo sans impression ni index, puis environ 30 Mo sans OneDrive ni applis en arrière-plan. Une seule mesure chacune.
- **Le démarrage ne change pas de façon mesurable :** entre 25 et 32 s, sans ordre clair.
- Un premier essai, sur une autre machine de GitHub, montre la même chose : 1 942 Mo, puis 1 638, puis 1 613. Deux mesures du même état s'écartent de 5 à 97 Mo.
- « Mémoire réservée » : ce que Windows et les programmes ont demandé, même s'ils ne s'en servent pas encore. Ce qui reste est surtout Defender, environ 270 Mo, et il reste actif exprès.
- Le niveau 2 a été mesuré en version 1.1. La version 1.2 laisse en place PcaSvc et TrkWks, que la 1.1 coupait sans gain mesurable.

### Serveurs qui contrôlent les PC

Des serveurs de jeu demandent parfois un partage d'écran, et vérifient que des services de Windows tournent. [Pika Network](https://support.pika-network.net/articles/screenshare-info) (Minecraft) peut sanctionner un joueur si PcaSvc, SysMain ou DPS sont coupés. [NEXT RP](https://next-rp-29.gitbook.io/next-rp/suporte/processos-interrompidos) (FiveM) fait aussi remettre en marche DiagTrack, le service de diagnostic que le niveau 1 coupe.

- Le nettoyage laisse PcaSvc, SysMain et DPS en place.
- `niveau2.ps1 -Appliquer -PourControles` remet DiagTrack. Il n'envoie alors que le minimum permis.
- `verifier.ps1` signale ces services s'ils sont coupés.

<!-- ESSAIS-WINDOWS -->

## Essayer la maquette

Il faut un navigateur avec WebGL2 et Python 3.

1. Télécharge le dépôt (**Code > Download ZIP**) et décompresse-le, ou clone-le.
2. Dans le dossier du dépôt, lance un petit serveur local :

```bash
python -m http.server 8000 --bind 127.0.0.1 --directory bureau
```

3. Ouvre <http://127.0.0.1:8000> dans ton navigateur.

Tu peux aussi ouvrir `bureau/index.html` par un double-clic. Le fond reste alors immobile et le verre est plus simple, car le navigateur empêche une page locale de lire ses propres images.

La page charge sa police depuis Google Fonts. Sans connexion, elle prend une police du système.

Pour essayer les autres parties, lis d'abord [CONTRIBUTING.md](CONTRIBUTING.md#en-français).

## Mesures

### Le moteur, avec une vraie carte graphique

Mesuré le 1er janvier 2027 sur un PC de tous les jours : Radeon RX 6750 XT, Ryzen 7 5800X, Windows 11 26H2, un écran 1080p à 240 Hz et un écran 4K à 60 Hz. Le fond remplit une fenêtre agrandie sur l'écran 1080p.

| Fond | Puissance de la carte | Moteur 3D | Puce vidéo | Mémoire |
|---|---|---|---|---|
| Bureau seul, sans le moteur | 32,5 W | | | |
| Image fixe | 32,3 W | 0,0 % | 0 % | 114 Mo |
| Fond dessiné, 15 images par seconde | 34,0 W | 1,9 % | 0 % | 97 Mo |
| Vidéo 1080p, 30 images par seconde | 36,0 W | 1,2 % | 16 % | 137 Mo |
| Vidéo 4K, 30 images par seconde | 35,9 W | 2,1 % | 41 % | 347 Mo |

- **Une image fixe ne coûte rien.** Un fond dessiné ajoute environ 1,5 W, une vidéo environ 3,5 W. Sur l'écran 4K, les puissances sont les mêmes à 0,3 W près.
- **La taille de la vidéo ne change pas la puissance.** Elle change la mémoire et le travail de la puce vidéo.
- **Le processeur** reste sous 3,5 % d'un seul cœur.
- La carte tourne au ralenti pendant ces mesures, et cela gonfle les pourcentages. Les watts disent mieux ce que le fond coûte.
- La puissance vient du pilote d'AMD, lu quatre fois par seconde pendant 8 secondes. Une seule mesure par fond. Le bureau seul, mesuré avant et après, varie de 0,1 W.

Pour mesurer le tien, lance `mesurer.ps1`, à côté du moteur. Il ne règle rien.

**Derrière les icônes, sur les deux écrans à la fois,** avec une vidéo sur chacun : 35,5 W, contre 32,1 W sans le moteur. Avec un programme en plein écran, le moteur prend 0 % du processeur et du moteur 3D.

### La barre et les gadgets

Mesuré le 2 janvier 2027 sur le même PC, dans une fenêtre, sans puis avec, en alternance.

| Fond | Sans | Avec la barre et les gadgets | Dessin d'une image | Mémoire en plus |
|---|---|---|---|---|
| Écran 1080p, vidéo | 36,1 W | 36,1 W | 0,25 ms, puis 0,41 ms | 34 Mo |
| Écran 1080p, fond dessiné | 34,0 W | 34,0 W | 0,21 ms, puis 0,43 ms | 27 Mo |
| Écran 4K, vidéo | 36,4 W | 37,0 W | 0,96 ms, puis 1,46 ms | 47 Mo |

- Moyennes de 2 ou 3 essais de 8 secondes. Le bureau seul variait de 32,3 à 33,3 W ce soir-là : un demi-watt reste dans cette marge.
- **Pas encore mesuré :** la barre et les gadgets à la place de la barre de Windows, sur un PC de tous les jours.

### La maquette, dans un navigateur

Fond animé seul. Conditions : Radeon RX 6750 XT, 2560 × 1440, 15 images par seconde, mesure au minuteur de la carte graphique, carte au repos.

| Trois fonds différents | Part de la carte graphique |
|---|---|
| Avant optimisation | 1,24 %, 1,56 %, 2,18 % |
| Après optimisation | 0,64 %, 0,75 %, 0,81 % |

Le coût du verre et des gadgets de la maquette n'a **pas été mesuré**.

## Ce que le projet ne fait pas

- Il ne fournit aucun fichier de Windows ni ISO : seulement de quoi fabriquer la tienne à partir de l'officielle.
- Il n'injecte rien dans les jeux, et ne modifie ni pilote ni fichier de jeu.
- Il ne désactive pas la sécurité. Le profil de nettoyage garde Defender, le pare-feu, SmartScreen, le contrôle de compte, les mises à jour de Windows, le TPM, le démarrage sécurisé et l'isolation du noyau.

## Comment aider

- **Essaie sur ton PC.** NVIDIA, Intel ou AMD, un écran ou plusieurs : chaque retour sert. Utilise le [formulaire d'essai](https://github.com/Triplex78654/CyberOS/issues/new/choose).
- **Prends une tâche** marquée [help wanted](https://github.com/Triplex78654/CyberOS/issues?q=is%3Aissue+is%3Aopen+label%3A%22help+wanted%22). Certaines portent [good first issue](https://github.com/Triplex78654/CyberOS/issues?q=is%3Aissue+is%3Aopen+label%3A%22good+first+issue%22).
- **Envoie une idée ou un bug.**

Tu peux écrire en français ou en anglais. Les règles et les détails sont dans [CONTRIBUTING.md](CONTRIBUTING.md#en-français).

## Feuille de route

1. Installer l'ISO CyberOS sur un vrai PC et y mesurer de vrais jeux, avant et après.
2. Essayer l'ISO avec l'édition Famille de Windows 11 : elle a été essayée avec l'édition Entreprise.
3. Essayer le moteur, la barre et les gadgets sur d'autres PC : cartes NVIDIA et Intel, autres écrans. Puis les mettre dans l'ISO.
4. Ajouter des gadgets : notes, jeux, projets GitHub, machines virtuelles.
5. Traduire l'interface en anglais.

## Crédits et licence

Le code est sous [licence MIT](LICENSE).

**Les fonds d'écran ne sont pas sous MIT.** Chacun garde sa licence : voir [CREDITS.md](CREDITS.md).

CYBEROS n'est pas lié à Microsoft. Windows et les autres noms appartiennent à leurs propriétaires.
