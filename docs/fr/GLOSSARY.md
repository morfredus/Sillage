# Glossaire : les mots du programme

Les mots de la fenêtre sont ceux que les photographes connaissent déjà des catalogueurs (Lightroom Classic, darktable,
digiKam, Capture One, Photo Mechanic), pas ceux du moteur. Cette page dit quel mot correspond à quel champ du moteur, ce que
disent les catalogueurs, et ce qui reste ouvert. Version anglaise : [docs/en/GLOSSARY.md](../en/GLOSSARY.md).

Comment cela a été vérifié : le **manuel français de darktable 5.8** (pages des collections et des filtres de collection) a été
lu en entier pour les mots français ; les noms de **Lightroom Classic** viennent de résultats de recherche (les pages d'aide
d'Adobe ont refusé la lecture) ; ceux de **digiKam** viennent des résultats de recherche de sa documentation. **Capture One** (sa page d'aide sur l'outil de
filtres, lue en entier) et **Photo Mechanic Plus** (la page de ses champs de recherche, lue par une extraction) ont été vérifiés
en 0.12.0-beta.1 ; voir la section plus bas. Un mot marqué « non vérifié » vient de la mémoire et ne doit pas être pris pour un
constat. Quand les programmes divergent, le mot le plus courant l'emporte, et les mots français suivent
l'interface française des mêmes programmes.

## Champs

| Fenêtre (fr) | Fenêtre (en) | Moteur (`query`, `dimension`) | Ce que disent les catalogueurs |
|---|---|---|---|
| Boîtier | Camera | `camera` | darktable fr : « Boîtier » (vérifié). Lightroom fr : « Caméra » (résultat de recherche) |
| Objectif | Lens | `lens` | darktable fr : « Objectif » (vérifié) |
| Type de fichier | File type | `file_type` | darktable fr : « Extension » ; Lightroom : « File Type » (non vérifié) |
| Dossier | Folder | `folder` | darktable fr : « Dossier » (vérifié) |
| Date de capture | Capture date | `taken_at` (rapport), `year`, `month` | darktable fr : « Date de capture » (vérifié) |
| Note | Rating | `rating` | Lightroom fr : « Note » (résultat de recherche) ; darktable fr : « Étoile », « notation » |
| Drapeau : Sélectionnée, Rejetée | Flag: Picked, Rejected | `picked`, `rejected` | Lightroom fr : filtre « Marqueur », états « Marquées (sélectionnées) », « Non marquées », « Rejetées » (résultat de recherche) ; digiKam : « Pick Label » avec Pending, Rejected, Accepted |
| Retouchée | Edited | `edited` | darktable fr : « Historique » (modifié ou non) (vérifié) |
| Dématricée | Developed | `developed` | un sidecar d'un logiciel de développement existe (DxO, ART), ou une base dit qu'un raw a été ouvert dans son programme (darktable) ; pas un mot repris d'un autre programme |
| Dématricée dans, Retouchée dans | Developed in, Edited in | `developed_in`, `edited_in` | les programmes qui l'ont fait (« darktable », « dxo »...), « none » quand aucun ne l'a fait ou quand cela ne peut pas être établi avec certitude |
| Label couleur | Color label | `color_label` | darktable fr : « Label couleur » (vérifié) ; Lightroom fr : « Libellé » (résultat de recherche) ; digiKam : « Color Label » |
| Mot-clé | Keyword | `keyword` | darktable fr : « Mot-clé » (vérifié) |
| Focale | Focal length | `focal_length` | darktable fr : « Longueur focale » (vérifié) |
| Ouverture | Aperture | `aperture` | darktable fr : « Ouverture » (vérifié) |
| Vitesse d'obturation | Shutter speed | `shutter_speed` | darktable fr : « Exposition » pour le temps d'exposition (vérifié) |
| ISO | ISO | `iso` | darktable fr : « ISO » (vérifié) |
| Correction d'exposition | Exposure compensation | `exposure_compensation` | darktable fr : « Biais d'exposition » (vérifié) |
| Mode d'exposition | Exposure mode | `exposure_program` | darktable fr : « Programme d'exposition » (vérifié) ; EXIF : ExposureProgram |
| Style d'image | Picture style | `picture_style` | aucun champ de catalogueur trouvé ; le nom que donne chaque marque (Canon Picture Style, Nikon Picture Control) |
| Fichiers de la prise de vue | Files of the shot | `file_kind` | pas d'équivalent : RAW seul, JPEG seul, RAW + JPEG, JPEG jumeau d'un RAW |
| Type d'objectif | Lens kind | `lens_kind` | pas d'équivalent : focale fixe ou zoom, d'après les focales utilisées |
| Source des métadonnées | Metadata source | `source` | pas d'équivalent : d'où vient une valeur (le fichier, un sidecar, un programme) |
| Contexte, Sujet | Context, Subject | `context`, `subject` | mots de morfPhoto et de PhotoHub |

## Changé en 0.12.0-beta.1

- **« Date de prise de vue » devient « Date de capture »** (en anglais « Date taken » devient « Capture date ») : darktable et
  Lightroom disent tous deux « capture », et le mot français est celui du manuel de darktable.
- **« Étiquette de couleur » devient « Label couleur »** (darktable fr : « Label couleur »), comme le disent les photographes. Le
  pluriel est « Labels couleur ».

## Tranché : les mots où les catalogueurs divergent

Six mots où les programmes ne s'accordent pas, réglés pour la fenêtre :

- **Mode d'exposition** reste « Mode d'exposition » : c'est ce que disent les photographes, même si darktable, Lightroom et le
  nom EXIF disent « programme ».
- **Focale** reste « Focale », plus court dans un graphique et ce que dit chacun (darktable dit « Longueur focale »).
- **Étiquette de couleur** devient « Label couleur ».
- **Correction d'exposition** reste (darktable dit « Biais d'exposition »).
- **Boîtier** reste : c'est ce que disent les photographes, et les pages de morfredus.fr doivent le dire aussi (elles disent
  parfois « appareil »).
- **Drapeau** reste (Lightroom fr dit « Marqueur »). Confirmé.

## Vérifié face à Capture One et Photo Mechanic

Ce que disent les deux programmes, d'après leur propre documentation (interface anglaise seulement ; aucune interface française
n'a été lue) :

| Champ | Capture One | Photo Mechanic Plus |
|---|---|---|
| Boîtier | « Camera model » (un filtre à ajouter) | « Model » (pas dit que ce soit le boîtier) |
| Objectif | métadonnées d'objectif, pas de libellé exact lu | « Lens Used » |
| Focale | « Focal length » (un filtre à ajouter) | introuvable |
| Ouverture | introuvable | « Aperture (F-Stop) » |
| Vitesse d'obturation | introuvable | introuvable |
| ISO | introuvable | « ISO » |
| Mode d'exposition | introuvable | introuvable (« Exposure Compensation » existe) |
| Note | « Rating » (étoiles) | « Rating » |
| Label couleur | « Color tag » (les étiquettes ne sont lues qu'en anglais) | « Label » (et « Color Value ») |
| Drapeau | introuvable | « Tag Status » |
| Type de fichier | « Format » | « File Type » |
| Date | « Date » | « Capture Time » (année, mois, jour, heure) |
| Retouchée | introuvable | introuvable |

Aucun mot de la fenêtre ne change après ce contrôle : « Boîtier », « Objectif », « Note », « Label couleur », « Type de
fichier » et « Date de capture » sont ceux que la plupart des cinq programmes emploient. Deux choses à savoir :

- **Photo Mechanic appelle un drapeau un « tag »** (« Tag Status »), et Capture One n'a pas de drapeau dans ce qui a été lu
  (seulement des étoiles et des étiquettes de couleur). « Drapeau » reste, parce que Lightroom et digiKam le disent.
- **Capture One dit « Color tag »** là où les autres disent « label ». « Label couleur » reste : c'est le mot de Lightroom,
  digiKam, darktable et Photo Mechanic.

Reste ouvert : les libellés de Capture One pour l'ouverture, la vitesse d'obturation, le mode d'exposition et « retouchée »
(ses pages ne les nomment pas), et les mots français des deux programmes.
