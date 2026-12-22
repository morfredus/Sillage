# Sidecars

Un sidecar est un petit fichier qu'un logiciel photo écrit à côté d'une image pour retenir ce que la
personne a fait (une note, un rejet, des labels couleur, des mots-clés, « retouchée »). Le moteur les
lit par des fournisseurs, un par format, et les fusionne champ par champ. Le moteur lui-même ne nomme aucun
logiciel.

Certains logiciels gardent cela dans leur propre base de données et n'écrivent aucun fichier sans qu'on le leur demande. Les
bibliothèques de digiKam, darktable et Lightroom Classic peuvent aussi être lues, comme des fournisseurs de plus (`digikam`,
`darktable-db`, `lightroom`) fusionnés selon les mêmes règles : voir [INDEXING.md](INDEXING.md). Lightroom Classic n'est pas encore
vérifié sur un vrai catalogue.

## Ce qui est lu

| Fournisseur | Fichier | Lu |
|---|---|---|
| `darktable` | `IMG.ARW.xmp`, copies `IMG_02.ARW.xmp` | note, rejet (une note de -1), labels couleur, mots-clés hiérarchiques, retouchée (les empreintes de l'historique diffèrent), position, titre, description, auteur, droits, nom de version |
| `xmp` | `IMG.ARW.xmp` ou `IMG.xmp` | les mêmes champs sous la forme XMP générique : `xmp:Rating`, `xmp:Label`, `lr:hierarchicalSubject`, `digiKam:TagsList`, `dc:subject`, `crs:HasSettings`, `exif:GPS*` ; le préfixe qu'un document emploie importe peu, son espace de noms compte |
| `lightcraft` | le même `.xmp` | `lc:flag` : `pick`, `none` ou `reject` ; toute autre valeur reste inconnue. « Retouchée » vient de `lc:settings` : Lightcraft écrit tous les outils à leur valeur par défaut pour une photo que personne n'a touchée, donc une photo est retouchée quand un outil réglé par la personne s'écarte de son défaut (lumière, couleur, courbe, mixeur, étalonnage, effets, optique, recadrage, masques, retouches ponctuelles...). Ce que le programme remplit seul (netteté et réduction du bruit couleur par appareil, balance des blancs lue dans le fichier, profil d'objectif) ne compte pas, et un outil que le lecteur ne connaît pas ne peut pas faire passer une photo pour retouchée |
| `dxo` | `IMG.ARW.dop` | note (de 1 à 5 ; 0 est « non notée » et ne dit rien, donc ne peut pas cacher les étoiles d'un autre sidecar), mots-clés, position, mention de droits. « Retouchée » vient de `Settings.Overrides` : PhotoLab écrit le préréglage appliqué sous `Settings.Base` quoi que la personne fasse, et seulement ce qui a été changé par rapport à ce préréglage sous `Overrides`, donc une photo est retouchée quand `Overrides` n'est pas vide. Vérifié sur 10 418 `.dop` réels : 10 137 l'ont vide, 281 portent de vrais changements (retrait de voile, rendu pellicule, recadrage, correction de perspective, filigrane, courbe de tons...) |
| `rawtherapee` | `IMG.ARW.pp3` | les étoiles (`Rank` de 1 à 5 ; 0 veut dire « non classée » et ne dit rien), le label couleur, l'indicateur de corbeille (un rejet) et les mots-clés du panneau de métadonnées ; « retouchée » reste inconnu, car le programme écrit un profil aux valeurs par défaut dès qu'on ouvre une image |
| `art` | `IMG.ARW.arp` | le même INI que RawTherapee, donc les mêmes champs (label couleur, indicateur de corbeille, mots-clés) ; ART n'y garde pas de note en étoiles, et « retouchée » reste inconnu pour la même raison ; la présence du fichier dit que la photo a été dématricée (voir plus bas) |
| `file` | l'image elle-même | le XMP embarqué dans l'image, fourni par l'appelant (lu par exiftool à une étape ultérieure) ; toujours classé en dernier |

Un fichier darktable lu alors que seul le fournisseur `xmp` est actif reste utilisé, comme XMP générique.
`IMG.ARW.xmp` l'emporte sur `IMG.xmp` ; `IMG_01.ARW.xmp` est la copie 1 de `IMG.ARW`, sauf s'il existe une image
nommée `IMG_01.ARW` : c'est alors le sidecar de celle-ci.

## Fusion

Pour chaque version d'une photo, un champ vient de l'un des fournisseurs qui l'énoncent, et une règle dit lequel. Deux
sidecars peuvent se contredire (4 étoiles dans un `.dop`, 2 dans un `.xmp`), et la règle tranche sans rien dire :

- **Par défaut, le sidecar écrit le plus récemment l'emporte** : le dernier logiciel utilisé garde l'avis le plus récent. Deux
  sidecars écrits en même temps (darktable et Lightcraft partagent un même `.xmp`), ou un sidecar sans date connue, retombent sur
  l'ordre des fournisseurs.
- **Ou un fournisseur est cru** (Préférences, Indexation, ou `--prefer NOM` en ligne de commande), pour une personne dont le
  catalogueur principal est ce programme : son sidecar l'emporte dès qu'il énonce le champ, et les autres tranchent entre eux
  par la première règle. Une photo sans sidecar de ce programme suit aussi la première règle.
- Le XMP embarqué dans l'image passe toujours en dernier. Une note de 0 dans un `.dop` ou un `.pp3` veut dire « non notée » et
  n'énonce rien, donc elle ne cache jamais les étoiles qu'un autre sidecar porte.
- Une nouvelle règle s'applique à la prochaine mise à jour de l'index, qui relit les sidecars (les images ne sont pas ouvertes).
- La date est celle du fichier : un programme qui réécrit son sidecar chaque fois qu'on ouvre une image a l'air récent sans avoir
  changé d'avis, et un outil de copie qui remet les dates à zéro peut réordonner les fichiers. Nommer le catalogueur principal
  évite les deux.

Deux champs
suivent une autre règle : **rejetée** est vrai dès qu'un fournisseur le dit (un rejet dans un programme est un geste
qu'un autre ne sait pas défaire), et **retouchée** est vrai dès qu'un fournisseur le dit. Ils ne sont faux que
si au moins un fournisseur le dit et qu'aucun ne dit le contraire. Un fournisseur qui connaît un champ et le
trouve vide (une liste de mots-clés vide) l'énonce : une liste vide est un « aucun » connu, pas un inconnu.

## Les trois états

`applyLibrary` remplit les champs du moteur à partir d'un résultat fusionné. Un champ qu'aucun ne dit est
**absent**. Quand l'un des sidecars de la photo n'a pas pu être lu, les champs qui restent vides sont
**inexploitables** à la place : ce sidecar peut les contenir. Le rapport de qualité distingue alors « aucun
sidecar ne le dit » de « un sidecar dit quelque chose qui ne se lit pas ». Les statistiques n'utilisent que les
valeurs connues : aucun des deux états n'est compté comme zéro.

## Limites

- Les fichiers de plus de 16 Mo ne sont pas lus. Le XMP en UTF-16 n'est pas lu (il compte comme illisible) ;
  l'ISO-8859-1 est lu quand la déclaration XML l'annonce.
- Un DOCTYPE est ignoré et les entités qu'il déclare ne sont pas développées. Seules les cinq entités
  prédéfinies et les références numériques le sont.
- Un XMP qui s'interrompt garde ce qui a été lu avant la coupure ; celui qui s'interrompt avant son premier
  `rdf:Description` est illisible.
- Les noms se comparent avec une casse ASCII seulement.
- Le format `.dop` est lu d'après de vrais fichiers PhotoLab 8 ; les copies (copies virtuelles) ne sont pas lues.
- Le format `.pp3` est lu d'après de vrais fichiers RawTherapee 5.6 à 5.9 (un fichier INI écrit par GLib). Une liste
  s'écrit `a;b;` avec `\;` pour un point-virgule dans un élément. Une liste de mots-clés vide ne dit rien : elle
  n'efface pas les mots-clés qu'une autre source connaît.
- Le format `.arp` (ART, une dérivation de RawTherapee) est lu d'après de vrais fichiers ART 1.26 : le même INI qu'un
  `.pp3`, nommé `IMG.ARW.arp`. ART écrit chaque section d'outil dès qu'une image est ouverte, donc un profil ne dit pas
  si l'image a été retouchée : un profil remis aux valeurs par défaut d'ART est aussi rempli qu'un profil retouché, et ART calcule certaines valeurs lui-même (courbe de tons calée sur l'histogramme, balance des blancs, débruitage de la chrominance). Les étoiles et le label couleur ne sont pas dans le `.arp` mais dans `IMG.xmp` (le nom sans l'extension de l'image), que le lecteur `xmp` prend déjà en charge.
- **Dématricée et retouchée sont deux états.** *Dématricée* dit qu'un sidecar d'un logiciel qui développe les raw existe : un
  `.dop` (DxO) ou un `.arp` (ART) la rend vraie. Elle est fausse quand les sidecars lus ne viennent d'aucun logiciel de
  développement (un simple `.xmp`, ou aucun), et inconnue quand la photo n'a que les fichiers de darktable, de RawTherapee ou de
  Lightcraft, ou un sidecar illisible : le moment où ces fichiers naissent (à l'ouverture, ou après un premier réglage) n'est pas
  vérifié, donc rien n'est affirmé. *Retouchée* dit que la personne a changé des réglages, et n'est connue que là où le fichier le
  montre. La valeur se calcule au chargement du catalogue, d'après les sidecars que l'index garde déjà : rien à réindexer. Le
  sidecar d'un fournisseur désactivé n'existe pas pour Sillage, il ne compte donc pas non plus.
- Non couverts : les logiciels qui gardent leurs données dans un catalogue plutôt que dans un fichier, et tout
  format sans fichier réel pour le lire. Un nouveau format est un fournisseur de plus.

## Comment c'est vérifié

`test_sidecars` fait tourner les lecteurs sur des fichiers inventés. Un second contrôle, lancé à la main, les
compare au lecteur d'origine de morfPhoto (Qt) sur une vraie bibliothèque : les deux lisent tous les sidecars
des mêmes dossiers et leurs résultats sont comparés image par image (sidecars trouvés, lisibles ou non,
versions fusionnées, sources, position).

## Le recadrage

Quatre des fournisseurs disent aussi le recadrage fait par la personne, sous la forme de la **part du cadre qu'il garde** (1 = pas de
recadrage). Le moteur ne le range pas encore dans le catalogue ; les lecteurs et la fusion sont là (`ProviderRead.crop`, `cropShare`,
`cropZoom`).

| Fournisseur | Où | Notes |
|---|---|---|
| `art`, `rawtherapee` | `[Crop]` : `Enabled`, `W`, `H` | pixels de l'image traitée : il faut donc la taille entière du cadre pour en faire une part (le cadre d'ART pour un raw de 6000 x 4000 est 6012 x 4016 : l'écart est sous 1 %). `Enabled=false` est un « pas de recadrage » connu même s'il reste des nombres |
| `darktable` | `darktable:history`, étape `crop`, 24 octets hexadécimaux | quatre flottants petit-boutistes : bords gauche, haut, **droit**, **bas**. La dernière étape `crop` active avant `history_end` compte ; un historique sans étape `crop` est « pas de recadrage » ; un bloc compressé n'est pas lu |
| `dxo` | `Settings.Overrides.CropRect = { x, y, l, h }` | fractions du cadre (pas quatre bords). Sans recadrage dans `Overrides`, celui du préréglage (`Base`), normalement le cadre entier ; `CropActive = false` est « pas de recadrage » |
| `lightcraft` | `lc:settings`, `crop.geometry.rect` | `x0`, `y0`, `x1`, `y1`, fractions du cadre |

Le zoom d'un recadrage vaut `1 / racine(part)` : exact quand le recadrage garde le format, un compromis quand il le change. DigiKam recadre dans
un nouveau fichier, pas dans un sidecar : l'historique qu'il écrit dans le XMP de ce fichier (`digiKam:ImageHistory`, niveau de
lecture 7) porte le recadrage en pixels de l'image qu'il a recadrée et nomme l'original. Le fichier enregistré est une copie
(« derived ») d'une prise de vue de la photothèque : écarté du profil, et son recadrage devient celui de l'original, sur le cadre de
l'original (pas d'original dans la photothèque, un recadrage hors de son cadre, ou un redimensionnement ou une rotation libre avant
le recadrage : inconnu). Le chemin de l'original que porte l'historique n'est jamais gardé. Un raw converti par digiKam peut ne pas avoir
exactement le cadre que dit ExifTool (un recadrage par défaut de 6000 x 4000 contre 6112 x 4064 avec les marges du capteur) : la
part peut s'écarter de quelques pour cent. Luminar n'écrit aucun sidecar pour un recadrage : rien n'est connu pour ses photos.
