# Contributing to CYBEROS

**English** · [Français](#en-français)

Thank you for helping. This project is young, so a short and honest report is worth a lot. You can write in English or French.

## Before you test

- The parts are at an early stage. Try them at your own risk.
- The cleanup profile changes Windows. Never apply it directly to a PC you need (see below).
- Check your files before you post them. Remove anything personal.

## Report a test

Open an issue with the **Test on my PC** form. Give:

- Windows edition and version (press Windows + R, type `winver`).
- Graphics card and driver version.
- Screens: number, resolution, scaling, which one is the main screen.
- What you did, what you expected, what happened. "It works" is useful too.
- For the engine: `journal.txt` and `mesures.txt`. Both are written next to the program.

### Wallpaper engine

The source and the build script are in [`moteur/`](moteur/). The build uses MinGW-w64 (`moteur/construire.sh`). The program needs its `scenes` folder next to it. It is not code-signed.

```text
cyberos_fond.exe --fenetre        try it in a normal window
cyberos_fond.exe                  start behind the desktop icons
cyberos_fond.exe --essai 20       run 20 seconds, write mesures.txt, then close
cyberos_fond.exe --scene bus,lune     one wallpaper per screen, main screen first
cyberos_fond.exe --ips 10         10, 15 or 30 frames per second
cyberos_fond.exe --arret          close the running engine
```

Program messages are in French.

### Bar and widgets

They are part of the engine. To try them in a window, without touching the Windows taskbar:

```powershell
cyberos_fond.exe --fenetre --agrandie --barre --gadgets
cyberos_fond.exe --image desktop.png   draws your desktop into a picture and shows nothing on screen
```

The code is in `moteur/src/`: `barre.c` (bar), `gadgets.c` (widgets), `musique.c` (current song and lyrics), `verre.c` and `gpu/*.hlsl` (glass), `encre.c` (text and shapes). After changing a shader, run `moteur/outils/barre_gpu.py`.

### Cleanup profile

The profile is in [`recette/`](recette/). Follow this order and do not skip steps:

1. Dry run, which changes nothing, with [Win11Debloat](https://github.com/Raphire/Win11Debloat):

```powershell
.\Win11Debloat.ps1 -Config .\CYBEROS_profil_nettoyage.json -WhatIf
```

2. A throwaway Windows, for example in a virtual machine. Level 2 (`recette/niveau2.ps1`) comes after level 1: without an option it only lists the changes, `-Appliquer` applies them, `-Annuler` restores the previous state.
3. A full disk image of your PC.
4. Only then, your PC.

Read the list of apps first. It may remove one you use.

## Propose a change

1. Open an issue first if the change is large, so that we can agree on it.
2. Fork the repository and create a branch.
3. Change one thing per pull request.
4. Say what you changed, how you tried it, and what you did not try.

## Rules

- **Security stays on.** No change may disable Defender, the firewall, SmartScreen, User Account Control, updates, TPM, Secure Boot or core isolation.
- **Games stay untouched.** No injection into a game, no modified driver, no modified game file.
- **Measure before and after.** A claim about speed or memory needs a number, the machine and the conditions. Otherwise write "not measured".
- **Free pictures only.** Add a picture only if its licence allows redistribution and changes. Give the author, the link and the licence in [CREDITS.md](CREDITS.md).
- No Windows files and no modified ISO.

By contributing code, you agree that it is released under the [MIT licence](LICENSE).

---

## En français

Merci pour ton aide. Le projet débute : un retour court et honnête compte beaucoup. Tu peux écrire en français ou en anglais.

### Avant d'essayer

- Les parties sont à un stade précoce. Tu les essaies à tes risques.
- Le profil de nettoyage modifie Windows. Ne l'applique jamais directement sur un PC dont tu as besoin.
- Relis tes fichiers avant de les publier. Enlève ce qui est personnel.

### Signaler un essai

Ouvre un ticket avec le formulaire **Essai sur mon PC**. Indique :

- L'édition et la version de Windows (touches Windows + R, taper `winver`).
- La carte graphique et la version du pilote.
- Les écrans : nombre, définition, mise à l'échelle, écran principal.
- Ce que tu as fait, ce que tu attendais, ce qui s'est passé. « Ça marche » est utile aussi.
- Pour le moteur : `journal.txt` et `mesures.txt`, écrits à côté du programme.

**Moteur** ([`moteur/`](moteur/)). Fabrication avec MinGW-w64 (`moteur/construire.sh`). Le dossier `scenes` doit être à côté du programme. Il n'est pas signé. Les commandes sont dans le bloc ci-dessus : `--fenetre` pour un essai dans une fenêtre, `--essai 20` pour mesurer 20 secondes, `--arret` pour fermer.

**Barre et gadgets** ([`moteur/src/`](moteur/src/)). Ils font partie du moteur. `--fenetre --agrandie --barre --gadgets` les montre dans une fenêtre, sans toucher à la barre de Windows. `--image bureau.png` dessine ton bureau dans une image sans rien afficher.

**Profil de nettoyage** ([`recette/`](recette/)). Toujours dans cet ordre : un passage à blanc avec `-WhatIf`, puis un Windows jetable (machine virtuelle), puis une image complète du disque, puis ton PC. Lis d'abord la liste des applis. Le niveau 2 (`recette/niveau2.ps1`) vient après : sans option il montre seulement les changements, `-Appliquer` les fait, `-Annuler` remet l'état d'avant.

### Proposer un changement

1. Pour un gros changement, ouvre d'abord un ticket.
2. Fais un fork et une branche.
3. Une seule chose par pull request.
4. Dis ce que tu as changé, comment tu l'as essayé, et ce que tu n'as pas essayé.

### Les règles

- **La sécurité reste active** : Defender, pare-feu, SmartScreen, contrôle de compte, mises à jour, TPM, démarrage sécurisé, isolation du noyau.
- **Les jeux restent intouchés** : aucune injection, aucun pilote modifié, aucun fichier de jeu modifié.
- **Mesurer avant et après** : un chiffre va avec la machine et les conditions. Sinon, écris « non mesuré ».
- **Images libres seulement** : la licence doit permettre la redistribution et la modification. Note l'auteur, le lien et la licence dans [CREDITS.md](CREDITS.md).
- Aucun fichier de Windows ni ISO modifiée.

En proposant du code, tu acceptes sa publication sous [licence MIT](LICENSE).
