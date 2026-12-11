# Sidecars

Un sidecar est un petit fichier qu'un logiciel photo écrit à côté d'une image pour retenir ce que la
personne a fait (une note, un rejet, des étiquettes de couleur, des mots-clés, « retouchée »). Le moteur les
lit par des fournisseurs, un par format, et les fusionne champ par champ. Le moteur lui-même ne nomme aucun
logiciel.

## Ce qui est lu

| Fournisseur | Fichier | Lu |
|---|---|---|
| `darktable` | `IMG.ARW.xmp`, copies `IMG_02.ARW.xmp` | note, rejet (une note de -1), étiquettes de couleur, mots-clés hiérarchiques, retouchée (les empreintes de l'historique diffèrent), position, titre, description, auteur, droits, nom de version |
| `xmp` | `IMG.ARW.xmp` ou `IMG.xmp` | les mêmes champs sous la forme XMP générique : `xmp:Rating`, `xmp:Label`, `lr:hierarchicalSubject`, `digiKam:TagsList`, `dc:subject`, `crs:HasSettings`, `exif:GPS*` ; le préfixe qu'un document emploie importe peu, son espace de noms compte |
| `lightcraft` | le même `.xmp` | `lc:flag` : `pick`, `none` ou `reject` ; toute autre valeur reste inconnue |
| `dxo` | `IMG.ARW.dop` | note, mots-clés, position, mention de droits ; « retouchée » reste inconnu, car PhotoLab écrit un `.dop` dès qu'on ouvre une image |
| `rawtherapee` | `IMG.ARW.pp3` | les étoiles (`Rank` de 1 à 5 ; 0 veut dire « non classée » et ne dit rien), l'étiquette de couleur, l'indicateur de corbeille (un rejet) et les mots-clés du panneau de métadonnées ; « retouchée » reste inconnu, car le programme écrit un profil aux valeurs par défaut dès qu'on ouvre une image |
| `file` | l'image elle-même | le XMP embarqué dans l'image, fourni par l'appelant (lu par exiftool à une étape ultérieure) ; toujours classé en dernier |

Un fichier darktable lu alors que seul le fournisseur `xmp` est actif reste utilisé, comme XMP générique.
`IMG.ARW.xmp` l'emporte sur `IMG.xmp` ; `IMG_01.ARW.xmp` est la copie 1 de `IMG.ARW`, sauf s'il existe une image
nommée `IMG_01.ARW` : c'est alors le sidecar de celle-ci.

## Fusion

Pour chaque version d'une photo, un champ vient du fournisseur le mieux classé qui l'énonce. Deux champs suivent
une autre règle : **rejetée** est vrai dès qu'un fournisseur le dit (un rejet dans un programme est un geste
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
- Non couverts : les logiciels qui gardent leurs données dans un catalogue plutôt que dans un fichier, et tout
  format sans fichier réel pour le lire (le `.arp` d'ART ressemble au `.pp3`, mais aucun fichier réel n'était
  disponible pour le vérifier). Un nouveau format est un fournisseur de plus.

## Comment c'est vérifié

`test_sidecars` fait tourner les lecteurs sur des fichiers inventés. Un second contrôle, lancé à la main, les
compare au lecteur d'origine de morfPhoto (Qt) sur une vraie bibliothèque : les deux lisent tous les sidecars
des mêmes dossiers et leurs résultats sont comparés image par image (sidecars trouvés, lisibles ou non,
versions fusionnées, sources, position).
