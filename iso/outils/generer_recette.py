# Rassemble en un seul fichier tout ce que l'ISO change : applis, réglages, services, tâches. Sortie : ../installation/recette.json
import json, re, pathlib
I = pathlib.Path(__file__).resolve().parent.parent; R = I.parent / 'recette'
if not R.exists(): R = I.parent.parent / 'recette'
lire = lambda f: json.loads((R / f).read_text(encoding='utf-8-sig'))
machine, session, retirer_valeurs = [], [], []
SAUTE = {('HKLM\\SYSTEM\\CurrentControlSet\\Services\\WerSvc', 'Start'), ('HKLM\\SYSTEM\\CurrentControlSet\\Services\\DiagTrack', 'Start'), ('HKLM\\SYSTEM\\CurrentControlSet\\Services\\WSAIFabricSvc', 'Start')}


def poser(cle, nom, typ, val, niveau, pourquoi):
    k = re.sub(r'^hkey_users\\default', 'HKCU', cle, flags=re.I)
    k = re.sub(r'^HKEY_LOCAL_MACHINE', 'HKLM', k, flags=re.I)
    k = re.sub(r'^HKEY_USERS', 'HKU', k, flags=re.I)
    if (k, nom) in SAUTE:
        return
    l = session if k.upper().startswith('HKCU') else machine
    l[:] = [x for x in l if not (x['cle'].lower() == k.lower() and x['nom'].lower() == nom.lower())]
    l.append(dict(cle=k, nom=nom, type=typ, valeur=val, niveau=niveau, pourquoi=pourquoi))


QUOI = dict(DisableTelemetry='collecte', DisableSuggestions='publicités et suggestions', DisableLockscreenTips='publicités de l’écran de verrouillage', DisableSettings365Ads='publicités Microsoft 365', DisableEdgeAds='publicités dans Edge', DisableEdgeAI='IA dans Edge',
            DisableEdgeStartup='Edge lancé d’avance', DisableCopilot='Copilot', DisableOfficeCopilot='Copilot dans Office', DisableRecall='Recall', DisablePaintAI='IA dans Paint', DisableNotepadAI='IA dans le Bloc-notes', DisableBing='Bing dans la recherche',
            DisableCloudSearch='recherche dans le nuage', DisableStoreSearchSuggestions='Store dans la recherche', DisableStartRecommended='recommandations du menu Démarrer', DisableDVR='enregistrement des jeux en arrière-plan', DisableDeliveryOptimization='partage des mises à jour avec d’autres PC',
            PreventUpdateAutoReboot='redémarrage surprise', DisableDeviceAutoAppDownload='applis installées par les fabricants de matériel', ShowKnownFileExt='extensions visibles', EnableEndTask='fermer une appli depuis la barre')
for r in lire('controle_registre.json'):
    for cle, v in r.get('valeurs', []):
        m = re.match(r'"(.*?)"=(.*)$', v)
        nom, x = m.group(1), m.group(2)
        if x == '-':
            continue
        if x.startswith('dword:'):
            poser(cle, nom, 'DWord', int(x[6:], 16), 1, QUOI.get(r['reglage'], r['reglage']))
        else:
            poser(cle, nom, 'String', x.strip('"'), 1, QUOI.get(r['reglage'], r['reglage']))
n2 = lire('niveau2.json')
for x in n2['registre']:
    opt = x.get('option')
    if opt == 'SansOneDrive':
        continue
    poser(x['cle'].replace('HKLM:', 'HKLM'), x['nom'], 'DWord', x['valeur'], 3 if opt else 2, x['role'])

M, S = 'HKLM\\SOFTWARE\\', 'HKCU\\Software\\'
CV = 'Microsoft\\Windows\\CurrentVersion\\'
# --- en plus du niveau 1 : publicités, applis qui reviennent, widgets
poser(M + 'Policies\\Microsoft\\Windows\\CloudContent', 'DisableWindowsConsumerFeatures', 'DWord', 1, 1, 'applis publicitaires installées toutes seules')
poser(M + 'Policies\\Microsoft\\Windows\\CloudContent', 'DisableCloudOptimizedContent', 'DWord', 1, 1, 'icônes publicitaires dans la barre')
poser(M + 'Policies\\Microsoft\\Dsh', 'AllowNewsAndInterests', 'DWord', 0, 1, 'widgets')
poser(M + CV + 'Communications', 'ConfigureChatAutoInstall', 'DWord', 0, 1, 'Teams installé tout seul')
for n in ('ContentDeliveryAllowed', 'FeatureManagementEnabled', 'PreInstalledAppsEverEnabled', 'SubscribedContentEnabled', 'SubscribedContent-338387Enabled', 'RotatingLockScreenEnabled'):
    poser(S + CV + 'ContentDeliveryManager', n, 'DWord', 0, 1, 'publicités et suggestions')
poser(M + 'Policies\\Microsoft\\Windows\\Windows Search', 'EnableDynamicContentInWSB', 'DWord', 0, 1, 'images et actualités dans la recherche')
poser(S + CV + 'SearchSettings', 'IsDynamicSearchBoxEnabled', 'DWord', 0, 1, 'images et actualités dans la recherche')
poser(S + CV + 'CrossDeviceResume\\Configuration', 'IsResumeAllowed', 'DWord', 0, 1, 'reprise des applis du téléphone')
# --- réglages de jeu, tous prévus par Windows
poser('HKLM\\SYSTEM\\CurrentControlSet\\Control\\GraphicsDrivers', 'HwSchMode', 'DWord', 2, 2, 'la carte graphique organise elle-même son travail, si le pilote le permet')
poser(S + 'Microsoft\\DirectX\\UserGpuPreferences', 'DirectXUserGlobalSettings', 'String', 'VRROptimizeEnable=1;SwapEffectUpgradeEnable=1;', 2, 'moins de latence pour les jeux fenêtrés')
poser(S + 'Microsoft\\GameBar', 'AutoGameModeEnabled', 'DWord', 1, 2, 'Mode Jeu')
for n in ('MouseSpeed', 'MouseThreshold1', 'MouseThreshold2'):
    poser('HKCU\\Control Panel\\Mouse', n, 'String', '0', 2, 'souris sans accélération')
poser('HKCU\\Control Panel\\Accessibility\\StickyKeys', 'Flags', 'String', '506', 2, 'la touche Maj tapée cinq fois ne coupe plus le jeu')
poser('HKCU\\Control Panel\\Accessibility\\ToggleKeys', 'Flags', 'String', '58', 2, 'pas de bascule au clavier en plein jeu')
poser('HKCU\\Control Panel\\Accessibility\\Keyboard Response', 'Flags', 'String', '122', 2, 'pas de filtre des touches en plein jeu')
# --- bureau qui répond plus vite
poser(S + CV + 'Explorer\\Serialize', 'StartupDelayInMSec', 'DWord', 0, 2, 'programmes du démarrage lancés sans attente')
poser(S + CV + 'Explorer\\Serialize', 'WaitForIdleState', 'DWord', 0, 2, 'programmes du démarrage lancés sans attente')
poser('HKCU\\Control Panel\\Desktop', 'MenuShowDelay', 'String', '60', 2, 'menus ouverts plus vite')
poser(S + 'Classes\\Local Settings\\Software\\Microsoft\\Windows\\Shell\\Bags\\AllFolders\\Shell', 'FolderType', 'String', 'NotSpecified', 2, 'gros dossiers ouverts sans analyse')
poser(S + CV + 'Explorer\\Advanced', 'LaunchTo', 'DWord', 1, 2, 'l’explorateur s’ouvre sur Ce PC')
poser(M + CV + 'CapabilityAccessManager\\ConsentStore\\location', 'Value', 'String', 'Deny', 2, 'localisation coupée (Réglages > Confidentialité pour la remettre)')
# --- veille prolongée et démarrage rapide : un vrai démarrage propre à chaque fois, et plusieurs Go rendus
poser('HKLM\\SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Power', 'HiberbootEnabled', 'DWord', 0, 2, 'vrai démarrage à chaque fois')
poser(M + 'Policies\\Microsoft\\Windows\\Task Scheduler\\Maintenance', 'WakeUp', 'DWord', 0, 2, 'le PC en veille ne se réveille plus la nuit pour l’entretien')
# --- maximum : ce qui se paie par une fonction en moins
poser(M + 'Policies\\Microsoft\\Windows\\System', 'EnableCdp', 'DWord', 0, 3, 'liens avec le téléphone et les autres appareils, partage de proximité')
poser('HKLM\\SYSTEM\\CurrentControlSet\\Control', 'SvcHostSplitThresholdInKB', 'DWord', 0x08000000, 3, 'services regroupés : beaucoup moins de programmes ouverts')
poser(M + 'Policies\\Microsoft\\Windows\\Windows Search', 'DisableSearch', 'DWord', 1, 3, 'panneau de recherche de Windows en moins (la liste des applis du menu Démarrer reste)')

GARDER = {
 'Microsoft.WindowsStore': 'Store', 'Microsoft.StorePurchaseApp': 'achats du Store', 'Microsoft.DesktopAppInstaller': 'winget', 'Microsoft.SecHealthUI': 'Sécurité Windows', 'Microsoft.GamingApp': 'appli Xbox et Game Pass', 'Microsoft.Xbox.TCUI': 'Xbox', 'Microsoft.XboxGamingOverlay': 'Game Bar',
 'Microsoft.XboxIdentityProvider': 'connexion Xbox', 'Microsoft.Windows.Photos': 'images', 'Microsoft.Paint': 'dessin', 'Microsoft.ScreenSketch': 'captures d’écran', 'Microsoft.WindowsNotepad': 'Bloc-notes', 'Microsoft.WindowsCalculator': 'calculatrice', 'Microsoft.WindowsTerminal': 'terminal', 'Microsoft.ZuneMusic': 'lecteur de vidéos et de musique',
}
RETIRER = '''Clipchamp.Clipchamp Microsoft.549981C3F5F10 Microsoft.BingFinance Microsoft.BingNews Microsoft.BingSearch Microsoft.BingSports Microsoft.BingWeather Microsoft.Copilot Microsoft.Edge.GameAssist Microsoft.GetHelp Microsoft.Getstarted
Microsoft.M365Companions Microsoft.Microsoft3DViewer Microsoft.MicrosoftOfficeHub Microsoft.MicrosoftSolitaireCollection Microsoft.MicrosoftStickyNotes Microsoft.MixedReality.Portal Microsoft.Office.OneNote Microsoft.OutlookForWindows Microsoft.People Microsoft.PowerAutomateDesktop
Microsoft.SkypeApp Microsoft.StartExperiencesApp Microsoft.Todos Microsoft.Wallet Microsoft.WidgetsPlatformRuntime Microsoft.Windows.AIHub Microsoft.Windows.DevHome Microsoft.WindowsAlarms Microsoft.WindowsCamera microsoft.windowscommunicationsapps Microsoft.WindowsFeedbackHub
Microsoft.WindowsMaps Microsoft.WindowsSoundRecorder Microsoft.XboxSpeechToTextOverlay Microsoft.YourPhone Microsoft.ZuneVideo MicrosoftCorporationII.MicrosoftFamily MicrosoftCorporationII.QuickAssist MicrosoftTeams MSTeams MicrosoftWindows.Client.WebExperience MicrosoftWindows.CrossDevice'''.split()
assert not set(GARDER) & set(RETIRER)

services = [dict(nom=s['nom'], demarrage=4, niveau=3 if s.get('option') else 2, parUtilisateur=bool(s.get('parUtilisateur')), pourquoi=s['role'], perte=s['perte']) for s in n2['services']]
services += [dict(nom='WerSvc', demarrage=3, niveau=1, parUtilisateur=False, pourquoi='Rapports d’erreurs : seulement à la demande, et rien n’est envoyé', perte='Rien'),
             dict(nom='WSAIFabricSvc', demarrage=3, niveau=1, parUtilisateur=False, pourquoi='IA de Windows : seulement si une appli la demande', perte='Rien')]
T = '\\Microsoft\\Windows\\'
taches = [dict(chemin=t['chemin'], nom=t['nom'], niveau=2, pourquoi=t['role']) for t in n2['taches']]
taches += [dict(chemin=T + 'Application Experience\\', nom=n, niveau=1, pourquoi='inventaire envoyé à Microsoft') for n in ('Microsoft Compatibility Appraiser', 'Microsoft Compatibility Appraiser Exp')]
taches += [dict(chemin=T + 'Customer Experience Improvement Program\\', nom=n, niveau=1, pourquoi='statistiques d’utilisation') for n in ('Consolidator', 'UsbCeip')]
services += [dict(nom='InventorySvc', demarrage=3, niveau=2, parUtilisateur=False, pourquoi='Inventaire des applis et du matériel : seulement si Windows le demande', perte='Rien')]
taches += [dict(chemin=T + 'DiskDiagnostic\\', nom='Microsoft-Windows-DiskDiagnosticDataCollector', niveau=1, pourquoi='statistiques des disques')]

# --- tâches relevées dans un Windows d'origine, qui envoient des statistiques, réclament un avis ou analysent pour rien
for c, n, q in (('Flighting\\FeatureConfig\\', 'BootstrapUsageDataReporting', 'statistiques d’utilisation'), ('Flighting\\FeatureConfig\\', 'GovernedFeatureUsageProcessing', 'statistiques d’utilisation'), ('Flighting\\FeatureConfig\\', 'UsageDataReceiver', 'statistiques d’utilisation'),
                ('Sustainability\\', 'SustainabilityTelemetry', 'statistiques d’énergie'), ('Sustainability\\', 'PowerGridForecastTask', 'prévisions du réseau électrique téléchargées'), ('UsageAndQualityInsights\\', 'UsageAndQualityInsights-MaintenanceTask', 'statistiques d’utilisation'),
                ('PerformanceTrace\\', 'ShowFeedbackToast', 'demandes d’avis'), ('PerformanceTrace\\', 'WhesvcToast', 'demandes d’avis'), ('PI\\', 'Sqm-Tasks', 'statistiques sur la puce TPM et le démarrage'), ('Autochk\\', 'Proxy', 'statistiques sur les contrôles du disque'),
                ('DiskFootprint\\', 'Diagnostics', 'statistiques sur la place du disque'), ('Power Efficiency Diagnostics\\', 'AnalyzeSystem', 'analyse de l’énergie, pour un rapport que personne ne lit'), ('Windows Error Reporting\\', 'QueueReporting', 'envoi des rapports de plantage'),
                ('AccountHealth\\', 'RecoverabilityToastTask', 'rappels pour compléter le compte Microsoft'), ('AppListBackup\\', 'Backup', 'liste des applis envoyée dans le nuage'), ('AppListBackup\\', 'BackupNonMaintenance', 'liste des applis envoyée dans le nuage')):
    taches.append(dict(chemin=T + c, nom=n, niveau=2, pourquoi=q))
assert len({(x['chemin'] + x['nom']).lower() for x in taches}) == len(taches)

d = dict(version='1.2', niveaux={'1': 'publicités, applis et collecte', '2': 'services, tâches et réglages de jeu', '3': 'maximum : se paie par une fonction en moins'},
         applis=dict(garder=GARDER, retirer=RETIRER), installationsSurprises=['OutlookUpdate', 'DevHomeUpdate', 'CrossDeviceUpdate', 'MS_Teams', 'ChatAutoInstall'], machine=machine, session=session, services=services, taches=taches,
         interdits=re.search(r"\$INTERDIT = '(.*?)'", (R / 'niveau2.ps1').read_text(encoding='utf-8-sig')).group(1))
l = lambda x: json.dumps(x, ensure_ascii=False)
t = '{\n "version": ' + l(d['version']) + ',\n "niveaux": ' + l(d['niveaux']) + ',\n "interdits": ' + l(d['interdits']) + ',\n "installationsSurprises": ' + l(d['installationsSurprises']) + ',\n "applis": {\n  "garder": ' + l(GARDER) + ',\n  "retirer": ' + l(RETIRER) + '\n },\n'
t += ',\n'.join(f' "{k}": [\n  ' + ',\n  '.join(l(x) for x in d[k]) + '\n ]' for k in ('machine', 'session', 'services', 'taches')) + '\n}\n'
json.loads(t)
(I / 'installation' / 'recette.json').write_text(t, encoding='utf-8')
print(len(machine), 'réglages du PC,', len(session), 'réglages de la session,', len(services), 'services,', len(taches), 'tâches,', len(RETIRER), 'applis enlevées')
for n in (1, 2, 3):
    print(n, sum(x['niveau'] == n for x in machine + session), 'réglages')
