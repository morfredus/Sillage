# Paquets

Ce que contient une release de Sillage, comment chaque paquet est construit, et comment vérifier un téléchargement.

## Ce qui est publié

| Fichier | Pour | Construit par |
|---|---|---|
| `sillage-<v>-win64-setup.exe` | Windows 10/11, 64 bits : installeur (par utilisateur par défaut, sans droits d'administrateur) | la CI (`windows-dist`) |
| `sillage-<v>-win64-portable.zip` | Windows : décompresser et lancer | la CI (`windows-dist`) |
| `sillage-<v>-linux-amd64.deb` | Debian, Ubuntu et dérivées, PC | la CI (`linux-deb`) |
| `sillage-<v>-linux-arm64.deb` | Idem, en ARM64 (Raspberry Pi 4/5 avec un système 64 bits) ; dépôt public seulement | la CI (`linux-arm64-deb`) |
| `sillage-<v>-x86_64.AppImage` et `.zsync` | Tout Linux récent, PC : un seul fichier, Qt inclus ; le `.zsync` laisse AppImageUpdate ne récupérer que ce qui a changé | la CI (`linux-appimage`) |
| `SHA256SUMS.txt` | Sommes de contrôle de tous les fichiers ci-dessus | le script de release |
| `*.asc` | Signatures GPG détachées des paquets Linux et de `SHA256SUMS.txt` | le script de release |

Chaque paquet contient l'application (`sillage`) et la ligne de commande (`sillage-cli`). Les paquets Windows
contiennent aussi ExifTool (dossier `exiftool`, trouvé par le programme avant le PATH) ; le `.deb` recommande
`libimage-exiftool-perl`, et l'AppImage demande qu'ExifTool soit installé. Le script Windows le lit dans
`third_party/exiftool-win` (le Windows Executable d'exiftool.org décompressé, hors dépôt) ou via `-ExifToolDir`.

Les paquets ne sont jamais construits à la main pour une release : le script de release télécharge les artefacts
du run de la CI du commit tagué, donc ce qui est publié est ce qui y a été construit et testé.

## Windows

`scripts/windows/package-win.ps1` compile le programme avec le preset `mingw-app` (MSYS2 UCRT64), copie les deux
programmes dans un dossier et lance `windeployqt6` dessus. `windeployqt6` copie Qt et ses plugins mais pas les
bibliothèques MinGW dont ceux-ci ont besoin à leur tour (harfbuzz, freetype, ICU, glib, zlib, runtime C++...). Le
script suit les dépendances de chaque programme, bibliothèque et plugin du dossier avec `objdump` et copie ce qui se
trouve dans le dossier MSYS2, jusqu'à ce que plus rien de nouveau n'apparaisse. Le résultat est vérifié avec un
`PATH` qui ne contient rien de MSYS2.

L'installeur (`installer/sillage.iss`, Inno Setup 6) installe par utilisateur sauf demande contraire. Tâches
optionnelles : icône du bureau, « Ajouter à Sillage » au clic droit des dossiers, et la recherche de nouvelle version
(activée par défaut, avec ou sans bêtas et candidates). Décocher la recherche écrit « désactivée » ; les autres tâches
décochées n'écrivent rien. La désinstallation retire les fichiers et les clés de registre de l'installeur, et conserve les
catalogues et les réglages.

Les réglages vivent dans le registre de l'utilisateur (`HKEY_CURRENT_USER\Software\sillage`) : le zip est un
programme portable, pas un profil portable. Les catalogues vont où les réglages le disent (par défaut à côté du
programme).

## Linux

`cmake --install` place les programmes, l'entrée de bureau, la description AppStream et les icônes sous leurs noms
usuels (`fr.morfredus.sillage`). Les deux paquets Linux sont faits à partir de cette installation.

- **.deb** : `scripts/linux/package-deb.sh`. Les dépendances sont les bibliothèques que les programmes demandent
  directement, résolues sur la machine qui compile, plus `libxcb-cursor0` (le plugin xcb de Qt en a besoin depuis
  Qt 6.5). L'architecture est celle de la machine de compilation : l'arm64 se construit sur une machine ARM64, sans
  compilation croisée.
- **AppImage** : `scripts/linux/package-appimage.sh` (linuxdeploy et son plugin Qt, épinglés par version et
  SHA-256, téléchargés au premier lancement). Il est construit sur Ubuntu 22.04 (glibc 2.35) pour tourner sur tout
  système plus récent.

## Vérifier un téléchargement

Sommes de contrôle (tout système avec `sha256sum`) :

```
sha256sum -c --ignore-missing SHA256SUMS.txt
```

Signature d'un paquet Linux, avec la clé publique du projet (`docs/sillage-public.asc` dans le dépôt) :

```
gpg --import sillage-public.asc
gpg --fingerprint 7F7843D7E8A55F5E43C6B7F8EF053994CC6F291A
gpg --verify sillage-<v>-linux-amd64.deb.asc sillage-<v>-linux-amd64.deb
gpg --verify SHA256SUMS.txt.asc SHA256SUMS.txt
```

L'empreinte doit être `7F78 43D7 E8A5 5F5E 43C6  B7F8 EF05 3994 CC6F 291A`, la clé nommée « morfredus (Sillage release) ».

La deuxième commande couvre aussi les fichiers Windows, par leurs sommes de contrôle. Les fichiers Windows ne sont pas
signés par un certificat de signature de code : SmartScreen peut avertir au premier lancement.
