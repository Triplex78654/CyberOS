# CYBEROS

**English** · [Français](README.fr.md)

[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

A personal project to build your own Windows 11: light, safe, tuned for games, then good-looking. It starts from the official ISO and turns no protection off.

**This is work in progress. It is not ready for daily use.** Anyone who wants to help is welcome.

![The desktop drawn by the engine: on the left the time in dots of light, the music and the week, on the right two photos, the Moon, the processor, the graphics card and the memory, at the bottom the glass bar with a cat asleep on it](docs/bureau.webp)

The engine drew this picture itself, with sample data and sample icons. The interface is in French.

## The parts of the project

State on 2 January 2027.

| Part | What it is | Works | Not done or not tried |
|---|---|---|---|
| [Your CyberOS ISO](iso/) | A double-click menu that takes the official Windows 11 ISO and builds yours. Or installs CyberOS in a single file, next to your Windows | Built on Windows in 2 minutes, then really installed in virtual machines, with TPM and Secure Boot. Microsoft's 1,066 files stay identical | Not tried on a real PC yet, nor with the Home edition |
| [Game mode](jeu/) | A 60 KB program in C. During a game, background programs switch to efficiency mode, on a quarter of the cores. Afterwards, everything goes back | Tried with a fake game on Windows 11 and Windows Server 2025, even when the program is killed mid-game | Not tried with a real game yet |
| [Search](lanceur/) | Alt + Space, a few letters, Enter. A small window in C instead of the Windows search panel | Tried on Windows 11 and Windows Server 2025: finds apps and settings, calculates, and only runs while you use it | It does not search inside files: it hands over to File Explorer |
| [Measure a game](mesure_jeu/) | A script that counts the frames per second of a real game with [PresentMon](https://github.com/GameTechDev/PresentMon), and tells whether a difference is real | Finds the pace of a fake game to the tenth: 100, 116.4 and 90 frames per second | Not tried with a real game yet |
| [Interface mockup](bureau/) | One HTML page: liquid glass in WebGL2, 11 slowly animated wallpapers, widgets, a settings panel called "Atelier" | 56 automated checks passed in Chromium. Display checked in WebKitGTK | Not tried on a real iPhone. Music, system readings and virtual machines are simulated |
| [Wallpaper engine](moteur/) | A Windows program that animates the wallpapers behind the desktop icons. C and Direct3D 11 | Starts and stays behind the icons on Windows 11 25H2 and Windows Server 2025, on test machines without a graphics card, and on a PC in daily use running Windows 11 26H2, with a 1080p screen and a 4K screen. Also plays your own videos and pictures | Tried with a single graphics card, a Radeon |
| [Animate a picture](animateur/) | A web page that animates a still picture: sky, leaves, water, lights, mist, rain, petals, snow | Finds the sky and the lights, lets you correct them with a brush, saves an ordinary .jpg that the engine can animate. Tried in Chromium | Not tried on a real phone |
| [Bar and widgets](moteur/src/) | The same program draws a glass app bar and widgets: time, music, week, Moon, processor, graphics card, memory, photos | On real throwaway Windows machines: the bar replaces the Windows one, opens and minimises apps, reads the current song, hides in full screen, and everything comes back on exit, even if the program is killed | Brand new. Widgets sit on one screen at a time, the one you choose. Temperature is read on AMD cards only. In French |
| [Cleanup profile](recette/) | Level 1: a profile for [Win11Debloat](https://github.com/Raphire/Win11Debloat) that removes ads, unwanted apps and data collection. Level 2: a script with an undo for services, tasks and settings | Both levels applied on a throwaway Windows 11 25H2. Security settings were the same before and after. In a virtual machine: 330 MB of memory and 16 programs less | Nothing has been applied to a PC in daily use. No FPS gain is measured or promised |

### Your CyberOS ISO

Double-click `iso/CyberOS.cmd`: a menu opens (in French for now).

1. **Try CyberOS next to your Windows.** CyberOS sits in a single file, and a choice appears at startup. No partition is created or erased. Choice 2 removes everything and restores the previous startup.
2. **Build an ISO**, for a USB stick or a virtual machine. Setup always asks which disk to use: nothing is erased by itself.
3. **Measure a game**, before and after.

- **Microsoft's files are not modified.** The ISO gains an answer file and a settings folder, nothing else.
- **Two levels.** "CyberOS" removes nothing useful. "Maximum" also replaces Windows search with the CyberOS one, and drops printing, the file index and phone links.
- **Protections stay on**: TPM, Secure Boot, Defender, firewall, SmartScreen, User Account Control, updates. So do the [Store, Xbox, Game Bar, Photos and winget](iso/installation/recette.json). Only Smart App Control stays off: according to [Microsoft](https://support.microsoft.com/en-us/windows/smart-app-control-overview-285ea03d-fa88-4d56-882e-6698afdb7003), it does not turn on when optional diagnostic data is off. If it were on, it would also block game mode and the search, which are not signed.
- **Your ISO contains Windows: keep it to yourself.** This repository only holds the builder. You need a Windows 11 licence, or the 90-day [evaluation version](https://www.microsoft.com/en-us/evalcenter/download-windows-11-enterprise) to try it.

| At rest | Original Windows | CyberOS | CyberOS maximum |
|---|---|---|---|
| Programs running | 120 | 101 | 68 |
| Services | 80 | 72 | 69 |
| Memory reserved | 1,717 MB | 1,306 MB | 1,012 MB |
| Memory in use | 2,029 MB | 1,639 MB | 1,286 MB |
| Data sent in 5 minutes | 30 KB | 3 KB | 4 KB |
| Disk space | 22.0 GB | 17.9 GB | 17.5 GB |

Measured on 2 January 2027 in virtual machines (4 cores, 8 GB), with the evaluation version of Windows 11 Enterprise 26H2: seven quiet minutes, then five minutes of measurement. Two installations of each version, three or four measurements, averaged.

- **Quieter, and ready sooner.** Between the original and "maximum", on two machines of the same speed, startup goes from 26 to 20 seconds, and background work from 31 to 18 seconds of processor time in five minutes.
- **This is not an FPS gain.** A cleaned Windows does not make a game faster by itself: [LTT Labs](https://www.lttlabs.com/articles/2026/11/25/fix-windows-or-switch-to-linux) found no clear difference. What matters is what runs during the game, hence game mode.
- **What remains is mostly security.** Defender takes about 250 MB. It stays.
- **Rewriting the whole Windows desktop** would save less than 60 MB more, measured by stopping Explorer and the Start menu. So the project keeps the Windows ones.

### Game mode

`cyberos_jeu.exe` waits, doing nothing, until a game comes to the front. Then:

- the programs on your list (browsers, launchers, local AI…) switch to efficiency mode, on a quarter of the cores, the slowest ones;
- the ones you chose to close are closed, then started again at the end with the same options;
- the power plan switches to High performance, then back.

With two screens, the program you are using is never slowed down. The game itself is never touched: it is only recognised by the folder it sits in. No hooks, no injection.

Test with a fake game at 240 frames per second, on 4 cores, 2 January 2027. Two background programs keep every core busy: an extreme case, made for the test. Frames per second, median of six runs on three machines.

| | Windows Server 2025 | slowest 1% | Windows 11 (ARM) | slowest 1% |
|---|---|---|---|---|
| Game alone | 238 | 198 | 234 | 106 |
| With the two programs | 158 | 42 | 162 | 42 |
| Same, with game mode | 240 | 227 | 239 | 139 |

At rest it uses 0 ms of processor time in 20 seconds and about 1 MB of memory. On a PC where nothing runs in the background, it changes nothing.

### Search

**Alt + Space**, a few letters, **Enter**. It opens apps and Windows settings, calculates (`12*7`), and hands over to File Explorer or the browser. Shutting down and restarting ask for a confirmation. Nothing goes online unless you choose the web entry.

| | Programs always running | Memory |
|---|---|---|
| Windows search | 7 | 142 MB |
| CyberOS search | 0 | nothing at rest, 8 MB while it is open |

It shows up in about a tenth of a second. During a game, the key goes back to the game. To change it: `recherche=` in `%LOCALAPPDATA%\CyberOS\jeu.txt`.

### Measure a real game

```powershell
.\mesure_jeu\mesurer_jeu.ps1 -Quoi "my Windows"
```

Start your game and press **F10**: 60 seconds are measured. Do the same with the other setup, three times each, then `-Tableau` compares them. A difference smaller than the gap between two runs of the same setup is shown as not proven.

### The mockup

- The glass bends the picture at the edges, splits the colours a little and adds highlights.
- Wallpapers move gently: sky, leaves, rain, petals.
- Widgets for music and lyrics, processor, graphics card and memory, notes and tasks. Panels for games, AI tools, experiments, GitHub projects and virtual machines.
- You change wallpaper, colour, dock and widgets in the Atelier.

![The mockup in a browser: a widget is moved over an animated wallpaper and the glass bends the picture, then petals and rain fall on two other wallpapers](docs/apercu.webp)

| Desktop with the Atelier open | Phone |
|---|---|
| <img src="docs/bureau-atelier.webp" width="640" alt="Desktop layout: the settings panel with wallpaper thumbnails and animation options, over a moonlit wallpaper"> | <img src="docs/telephone.webp" width="200" alt="Phone layout: clock, search field and stacked widgets over a red tree wallpaper"> |

### The bar and the widgets

In the engine's menu, near the clock: **Barre et gadgets**. Nothing is on by default.

- **The bar** takes the apps pinned to the Windows taskbar, in the same order. A click opens, shows or minimises. Right-click to pin, move or close. Drag an app onto it to add it. The list is in `barre.txt`, and `icones/name.png` replaces an icon.
- **Every Windows function stays:** Start menu, search, quick settings, calendar. The bar's menu brings back the Windows taskbar for a moment, for the icons near the clock.
- **Widgets** move when you drag them. Right-click hides them or puts them back. Their files sit next to the program: `gadgets.txt`, `semaine.txt`, the `photos` folder.
- **The music** is what Windows already knows: Spotify, a browser, a player. Lyrics are off by default. If you turn them on, the title, artist and length are sent to [LRCLIB](https://lrclib.net), a free and open service.
- **Desktop icons** can be hidden, never deleted. The **Bureau** button on the bar shows them again in place of the widgets.
- **No hooks, no injection, no Windows file changed.** The Windows taskbar is only hidden. A second, sleeping copy of the program gives it back if the first one crashes.

### The wallpaper engine

- One wallpaper per screen.
- 10, 15 or 30 frames per second for drawn wallpapers, 15 or 30 for videos.
- Pauses on full screen, when the desktop is hidden, when the session is locked, and after 2 minutes without mouse or keyboard input.

### Your own wallpapers

Click the engine's icon near the clock, then **Fond de l'écran > Ajouter un fond…** (add a wallpaper). You can pick:

- an `.mp4` video: it loops without sound, and the graphics card's video chip decodes it;
- a `.jpg` or `.png` picture: it is drawn only once;
- an animated picture, made with the tool below.

Files are copied to the `mes-fonds` folder next to the program.

A 4K video on a 1080p screen? Put a 1080p copy with the same name in `mes-fonds/1080p`: screens of 1200 lines or fewer play that copy. The power stays the same, but the engine uses about 210 MB of memory less.

### Animate a picture

Open [`animateur/index.html`](animateur/) in a browser, or choose **Animer une image** in the engine's menu. Nothing is sent over the internet. The page is in French.

<img src="docs/animer.webp" width="720" alt="The tool: the animated picture on the left, and on the right what falls, what moves, the brush and the mood">

1. Drop a picture. The tool finds the sky and the lights.
2. Paint what else should move: leaves and hair, water, mist.
3. Add rain, petals, snow, fireflies or embers.
4. Save. You get an ordinary `.jpg` with the animation stored inside: it opens everywhere, and the engine animates it.

### Tests on a real Windows

Every change runs on throwaway Windows machines lent by GitHub. The figures are on the page of each [run](https://github.com/Triplex78654/CyberOS/actions/workflows/premier-lancement.yml). First results, 1 January 2027, without a graphics card:

- **Engine:** starts, sits behind the icons, comes back after Explorer restarts, closes cleanly. It uses about 40 MB of memory on x64. The test compares the screen with the chosen wallpaper: 95 % of the points match, on Windows 11 and on Windows Server 2025. Once closed, the old desktop is back. It stops completely (0.00 % of the processor) in full screen and after 2 minutes without input, then resumes. Its graphics cost cannot be judged there, because the processor draws everything.
- **Your own wallpapers:** the test opens the menu, adds a video with **Ajouter un fond…** and sees it play with the right colours, after several loops. An animated picture made with the tool moves. A sideways phone photo is turned upright, and costs nothing once drawn. On a 1080p screen, the 1080p copy is the one that plays; if it is damaged, the original takes over.
- **Bar and widgets:** the test reads the screen, clicks on the bar, opens Explorer and Settings, ticks a heart, moves a widget, goes full screen, restarts Explorer, then kills the program. The Windows taskbar and the icons come back every time.
- **Cleanup, level 1:** the dry run changes nothing. The real run takes about a minute and all 114 registry values are in place. Defender, the firewall, User Account Control and updates did not change. That image was already lean, so only 4 or 5 apps were removed.
- **Cleanup, level 2:** services, tasks and settings were applied and then restored. Removing old components could not always be undone, so it is now an option that is off by default.

### Check your PC for games

`recette/verifier.ps1` reads the settings that slow games down, and the protections that anti-cheats ask for: memory speed, Resizable BAR, screen refresh rate, TPM, Secure Boot, memory integrity. **It changes nothing** and does not need administrator rights. Its text is in French.

```powershell
powershell -ExecutionPolicy Bypass -File recette\verifier.ps1
```

### What the cleanup gains

Measured in a virtual machine on 1 January 2027: Windows 11 Enterprise 26H2 in French, 8 GB of memory, 4 cores. Each figure is an average over one minute, 8 minutes after a restart.

| State | Programs | Services | Committed memory | Start-up |
|---|---|---|---|---|
| New Windows, 1st measurement | 135 | 89 | 1,966 MB | 28.1 s |
| New Windows, 2nd measurement | 141 | 91 | 2,022 MB | 25.4 s |
| Level 1 | 121 | 85 | 1,631 MB | 32.0 s |
| Levels 1 and 2 | 118 | 82 | 1,639 MB | 31.0 s |
| Both, without printing or the search index | 115 | 79 | 1,585 MB | 26.0 s |
| Also without OneDrive or background Store apps | 114 | 79 | 1,552 MB | 26.7 s |

- **Level 1 brings nearly all the gain:** at least 330 MB and 14 programs less.
- **Level 2 saves no measurable memory.** It stops 3 services and 6 scheduled tasks: it is there for privacy, not for speed.
- **The options save a little:** about 50 MB without printing and the index, then about 30 MB without OneDrive and background apps. One measurement each.
- **Start-up does not change in a measurable way:** between 25 and 32 s, in no clear order.
- An earlier run, on another GitHub machine, shows the same: 1,942 MB, then 1,638, then 1,613. Two measurements of the same state differ by 5 to 97 MB.
- What is left in memory is mostly Defender, about 270 MB. It stays on deliberately.
- Level 2 was measured in version 1.1. Version 1.2 leaves PcaSvc and TrkWks alone: version 1.1 turned them off for no measurable gain.

### Servers that inspect PCs

Some game servers ask for a screen share and check that certain Windows services are running. [Pika Network](https://support.pika-network.net/articles/screenshare-info) (Minecraft) can punish a player if PcaSvc, SysMain or DPS are turned off. [NEXT RP](https://next-rp-29.gitbook.io/next-rp/suporte/processos-interrompidos) (FiveM) also has players turn DiagTrack back on, the diagnostic service that level 1 turns off.

- The cleanup leaves PcaSvc, SysMain and DPS alone.
- `niveau2.ps1 -Appliquer -PourControles` turns DiagTrack back on. It then sends only the minimum Windows allows.
- `verifier.ps1` reports these services if they are turned off.

<!-- ESSAIS-WINDOWS -->

## Try the mockup

You need a browser with WebGL2 and Python 3.

1. Download the repository (**Code > Download ZIP**) and unpack it, or clone it.
2. In the repository folder, start a small local server:

```bash
python -m http.server 8000 --bind 127.0.0.1 --directory bureau
```

3. Open <http://127.0.0.1:8000> in your browser.

You can also open `bureau/index.html` by double-clicking it. The wallpaper then stays still and the glass is simpler, because browsers do not let a local page read its own pictures.

The page loads its font from Google Fonts. Without a connection it uses a system font.

To try the other parts, read [CONTRIBUTING.md](CONTRIBUTING.md) first.

## Measurements

### The engine, with a real graphics card

Measured on 1 January 2027 on a PC in daily use: Radeon RX 6750 XT, Ryzen 7 5800X, Windows 11 26H2, one 1080p screen at 240 Hz and one 4K screen at 60 Hz. The wallpaper fills a maximised window on the 1080p screen.

| Wallpaper | Card power | 3D engine | Video chip | Memory |
|---|---|---|---|---|
| Desktop alone, without the engine | 32.5 W | | | |
| Still picture | 32.3 W | 0.0 % | 0 % | 114 MB |
| Drawn wallpaper, 15 frames per second | 34.0 W | 1.9 % | 0 % | 97 MB |
| 1080p video, 30 frames per second | 36.0 W | 1.2 % | 16 % | 137 MB |
| 4K video, 30 frames per second | 35.9 W | 2.1 % | 41 % | 347 MB |

- **A still picture costs nothing.** A drawn wallpaper adds about 1.5 W, a video about 3.5 W. On the 4K screen the power figures are the same to within 0.3 W.
- **The size of the video does not change the power.** It changes the memory and the work of the video chip.
- **The processor** stays under 3.5 % of a single core.
- The card runs at very low speed during these tests, which inflates the percentages. Watts say more about the real cost.
- The power comes from AMD's driver, read four times a second for 8 seconds. One measurement per wallpaper. The desktop alone, measured before and after, varies by 0.1 W.

To measure yours, run `mesurer.ps1`, next to the engine. It changes no setting.

**Behind the icons, on both screens at once,** with a video on each: 35.5 W, against 32.1 W without the engine. With a program in full screen, the engine uses 0 % of the processor and of the 3D engine.

### The bar and the widgets

Measured on 2 January 2027 on the same PC, in a window, with and without them in turn.

| Wallpaper | Without | With the bar and the widgets | Drawing one frame | Extra memory |
|---|---|---|---|---|
| 1080p screen, video | 36.1 W | 36.1 W | 0.25 ms, then 0.41 ms | 34 MB |
| 1080p screen, drawn | 34.0 W | 34.0 W | 0.21 ms, then 0.43 ms | 27 MB |
| 4K screen, video | 36.4 W | 37.0 W | 0.96 ms, then 1.46 ms | 47 MB |

- Averages of 2 or 3 tests of 8 seconds. The desktop alone varied from 32.3 to 33.3 W that evening, so half a watt is within the noise.
- **Not measured yet:** the bar and the widgets in place of the Windows taskbar, on a PC in daily use.

### The mockup, in a browser

Animated wallpaper only. Conditions: Radeon RX 6750 XT, 2560 × 1440, 15 frames per second, measured with the graphics card timer, card otherwise idle.

| Three different wallpapers | Share of the graphics card |
|---|---|
| Before optimisation | 1.24 %, 1.56 %, 2.18 % |
| After optimisation | 0.64 %, 0.75 %, 0.81 % |

The cost of the glass and of the widgets of the mockup has **not been measured**.

## What it does not do

- It does not provide any Windows file or ISO: only the means to build yours from the official one.
- It does not inject anything into games, and does not change any driver or game file.
- It does not turn off security. The cleanup profile keeps Defender, the firewall, SmartScreen, User Account Control, Windows updates, TPM, Secure Boot and core isolation.

## How to help

- **Test on your PC.** NVIDIA, Intel or AMD, one screen or several: every report is useful. Use the [test form](https://github.com/Triplex78654/CyberOS/issues/new/choose).
- **Pick a task** labelled [help wanted](https://github.com/Triplex78654/CyberOS/issues?q=is%3Aissue+is%3Aopen+label%3A%22help+wanted%22). Some are marked [good first issue](https://github.com/Triplex78654/CyberOS/issues?q=is%3Aissue+is%3Aopen+label%3A%22good+first+issue%22).
- **Send an idea or a bug.**

You can write in English or French. Rules and details are in [CONTRIBUTING.md](CONTRIBUTING.md).

## Roadmap

1. Install the CyberOS ISO on a real PC and measure real games on it, before and after.
2. Try the ISO with the Home edition of Windows 11: it was tried with Enterprise.
3. Try the engine, the bar and the widgets on other PCs: NVIDIA and Intel cards, other screens. Then put them in the ISO.
4. Add widgets: notes, games, GitHub projects, virtual machines.
5. Translate the interface into English.

## Credits and licence

The code is under the [MIT licence](LICENSE).

**The wallpapers are not under MIT.** Each keeps its own licence: see [CREDITS.md](CREDITS.md).

CYBEROS is not affiliated with Microsoft. Windows and other names belong to their owners.
