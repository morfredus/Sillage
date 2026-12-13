# Le parcours des dossiers

`scanFolder` liste les images et les fichiers sidecar d'un dossier surveillé, avec leur taille et leur date. Il
n'ouvre et ne lit rien : la lecture revient aux fournisseurs ExifTool et sidecars. C++17 standard, sans Qt, le
même sous Windows et sous Linux.

## Les règles (celles de morfPhoto)

- **Images** : les 23 extensions RAW que morfPhoto connaît (`.arw`, `.cr2`, `.cr3`, `.nef`, `.raf`, `.dng`...)
  et les types explicites JPEG (`.jpg`, `.jpeg`, `.jpe`), TIFF, HEIC, PNG et WebP. L'extension se lit après le
  dernier point et se compare en minuscules : `IMG.NEF` et `IMG.nef` sont du même type. Le type de fichier est
  `raw`, `jpeg`, `tiff`, `heic`, `png`, `webp` ou `other`.
- **Fichiers sidecar** : `.xmp`, `.dop`, `.pp3` et `.arp` par défaut, liste que l'appelant peut changer. Un nom qui n'est qu'une extension (`.xmp`) est un sidecar. La lecture de leur contenu
  est le travail d'un autre fournisseur.
- **Liens** : un lien vers un fichier compte comme un fichier (et le dit) ; un lien vers rien, et un lien vers un
  dossier, ne sont pas suivis.
- **Dates** : secondes depuis 1970, tronquées, quelle que soit l'horloge du système de fichiers (Windows compte
  depuis 1601, l'écart est mesuré une fois).
- **Chemins** : UTF-8 avec des barres obliques partout. `normalizedPath` donne un chemin comme le catalogue le garde (barres
  obliques, une seule entre deux noms, aucune à la fin, un chemin réseau gardant ses deux barres du début, un chemin relatif
  rendu complet depuis le dossier où tourne le programme, une lettre de lecteur Windows en capitale ; sous Linux une barre
  oblique inverse est une lettre d'un nom et reste) : le programme, la ligne de commande et tout programme qui utilise le
  moteur écrivent le même texte pour le même dossier, donc un dossier n'est jamais surveillé deux fois. Sous Windows un dossier
  est aussi retrouvé quelle que soit la casse de son nom (`Photos` est `photos`), sous Linux la casse est une différence.

## L'interruption

Un partage réseau ou un disque amovible peut disparaître pendant un parcours. `stillAvailable` est interrogé tous
les 256 éléments (`checkEvery`) ; quand il répond non, ou quand le système de fichiers échoue lui-même, le
parcours s'arrête, `completed` reste faux et `error` dit pourquoi. L'appelant ne prend jamais une liste courte
pour une liste complète : aucun fichier n'est marqué disparu après un parcours interrompu.

## Autour

`isWithinRoots` dit si un chemin est la racine ou se trouve sous une racine autorisée, après résolution de `..` et
des liens (un voisin qui commence pareil, `photos2` à côté de `photos`, n'est pas sous `photos` ; un nom se compare
sans la casse sous Windows). `probeAccessible` dit si un dossier est joignable dans un délai : un montage réseau
mort peut bloquer une vérification simple pendant des minutes, donc elle tourne sur son propre fil et une réponse
tardive vaut non.

## Comment c'est vérifié

`test_scanner` construit une arborescence (images en deux casses, accents et espaces, trois sortes de sidecars,
du bruit, un sous-dossier, des liens) et vérifie chaque règle ci-dessus. Un contrôle manuel (`tools/scan-diff`)
compare le parcours avec le scanner Qt d'origine de morfPhoto sur une vraie bibliothèque : 63 566 fichiers et
sidecars, le même ensemble, les mêmes types, tailles et dates.

## Vitesse

Sous Windows, le parcours utilise la liste propre du système (`FindFirstFileEx`), qui donne en un seul appel le nom,
le genre, la taille et la date de chaque élément : environ 63 000 fichiers en environ 0,5 s. La bibliothèque
standard, qui redemande trois fois au système pour chaque fichier, prenait environ 16 s. Les liens et autres points
d'analyse (espaces réservés du cloud compris) sont rares et passent par la bibliothèque standard : ils sont jugés
comme avant. Sous Linux la liste de la bibliothèque standard porte déjà le type.
