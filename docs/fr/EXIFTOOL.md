# ExifTool

ExifTool est l'outil qui lit les données de prise de vue à l'intérieur d'une image (date, boîtier, objectif,
focale, ouverture, vitesse, ISO, position) et le XMP que l'image porte. Le moteur ne le lie pas : il le
sollicite par un processus et interprète sa réponse. Cette page couvre les deux moitiés (`providers/exiftool` : la partie qui n'a pas
besoin de processus, et la session qui le lance) ; le processus est décrit sous « Le lancer », et le parcours des dossiers vient à l'étape suivante de
l'indexation autonome.

## Ce qui est demandé

Une réponse JSON par image. ExifTool est interrogé pour **toutes** les balises (`-all -G1:4 -a`) et Sillage garde celles
d'une liste fixe (`kTags` et `kLibraryTags`, `providers/exiftool/src/exiftool.cpp`) : 144 entrées, soit 129 noms de balises,
dont 17 entrées de la photothèque (XMP et IPTC). Demander les balises une par une coûtait environ 0,15 à 0,3 ms par balise et
par photo ; seules les 28 dont il faut la valeur numérique (`#`) sont encore nommées, avant `-all`. Les balises sont rangées
sous leur nom seul : quand plusieurs portent le même nom, la première de la liste l'emporte, et sans groupe demandé c'est
celle qu'ExifTool préfère. La date est demandée sous forme ISO (`2024-06-15 14:23:01`), ce qui change le format, pas
l'instant. La vitesse est gardée lisible (`1/250`) et numérique. L'ISO est pris dans le tag EXIF explicite : sur certains
boîtiers Ricoh et Pentax, un ISO nu donne l'index de la note constructeur au lieu de la valeur. Quand la bibliothèque est
désactivée, les balises XMP et IPTC de la bibliothèque sont écartées.

Depuis le niveau de lecture 10, la liste prend aussi le flash, la balance des blancs, la mesure, la mise au point, la rafale,
l'obturateur, la stabilisation, le lieu écrit en IPTC ou XMP, et d'autres. La plupart ne sont pas encore affichées : elles sont
gardées pour qu'une version suivante n'ait pas à faire relire les photos. Ajouter un nom à la liste demande toujours une
relecture, puisque seules les balises listées sont gardées.

Les habitudes de prise de vue sont demandées aussi : le mode d'exposition en nombre EXIF (`ExposureProgram#`), et le style d'image sous le nom que chaque marque lui donne (simulation de film Fujifilm, Picture Control Nikon, style créatif Sony, style photo Panasonic, mode d'image Olympus, ton d'image Pentax et Ricoh, `PictureStyle`), avec des groupes explicites pour qu'une balise du même nom, utilisée pour autre chose par une autre marque, ne soit pas lue comme un style. Un texte comme `Unknown (47385)` n'est pas un style non plus : c'est ce qu'ExifTool écrit pour un code qu'il ne sait pas nommer (un Ricoh GR III en écrit un dans `ImageTone`), donc le style reste absent. Elles sont lues ensuite dans les balises brutes gardées dans le catalogue (`applyShootingExtras`) : une photo indexée avant qu'elles soient demandées n'en a aucune tant qu'elle n'est pas relue en entier.

## Ce qui est renvoyé

Les valeurs sont gardées comme ExifTool les présente : rien n'est corrigé, arrondi ou regroupé. Un texte
vide n'est pas une valeur. Un nombre peut arriver en nombre JSON ou en texte ; les deux sont lus. L'ISO est
arrondi à l'entier le plus proche. Les balises de la liste sont gardées en JSON brut, ce
qui permet de lire ensuite le XMP embarqué sans relire l'image.

## Les trois états

- ExifTool a répondu et le champ est là : **connu**.
- ExifTool a répondu et le champ n'y est pas : **absent**.
- ExifTool n'a pas pu lire le fichier (abîmé, non pris en charge, délai dépassé), ou a renvoyé une date
  incompréhensible : **inexploitable**. Le fichier existe ; c'est l'information qu'on ne peut pas dire.

## Le lancer

`ExifToolSession` garde un processus ExifTool ouvert (`-stay_open`) et lui envoie les fichiers un par un ; le
processus est lancé par l'API du système (`posix_spawn` sous Linux, `CreateProcess` sous Windows), sans Qt.
Une réponse se termine à un marqueur numéroté. Si ExifTool ne répond pas à temps (15 s sans un octet), ou si le
processus disparaît, il est tué et un nouveau démarre pour le fichier suivant : un mauvais fichier ne peut pas
décaler les réponses de ceux d'après. Sans `-stay_open` (ou quand le processus persistant ne démarre pas),
chaque fichier a son propre processus, avec les arguments envoyés sur son entrée plutôt que sur la ligne de
commande : sous Windows, ExifTool ne lit pas un nom de fichier non ASCII donné en ligne de commande. La sortie
d'erreur d'ExifTool est ignorée.

Un fichier qu'ExifTool ne sait pas lire (un `.jpg` qui n'en est pas un) revient comme répondu sans rien dedans,
parce qu'ExifTool ne fait que prévenir sur sa sortie d'erreur ; un fichier absent, lui, est une réponse en
erreur.

## Garde-fous du protocole

Le flux d'arguments d'ExifTool compte un argument par ligne : un nom de fichier avec un saut de ligne
pourrait donc injecter des arguments (comme une option qui écrase l'original) et il est refusé. En mode
`-stay_open`, un nom qui commence par un tiret serait lu comme une option et il est refusé aussi ; un appel
unique le protège avec `--`. Ce `--` ne doit jamais être envoyé en mode `-stay_open` : la ligne `-execute N`
qui suit serait prise pour un nom de fichier et ExifTool ne répondrait jamais. La fin d'une réponse est un
marqueur (`{ready3}`) qui ne compte que s'il occupe une ligne entière, pour qu'un nom de fichier qui le
contient ne coupe pas la lecture.

## Comment c'est vérifié

`test_exiftool` tourne sur des réponses inventées. Un contrôle manuel (`tools/exiftool-diff`) compare la
lecture et le XMP embarqué avec le code d'origine de morfPhoto sur de vraies sorties d'ExifTool : 8 033
images de sept marques (Fujifilm, Nikon, Sony, Google, Ricoh, Canon, Apple), aucune différence. ExifTool doit
être installé pour produire cette sortie ; la compilation et les tests du moteur ne le lancent jamais.
