# La base de catalogue

Le moteur peut garder ce qu'il apprend d'une bibliothèque dans une base SQLite. Le schéma est celui de
morfPhoto, version 8 (`PRAGMA user_version`), table pour table et colonne pour colonne : une base faite par
morfPhoto se lit telle quelle, et une base faite ici peut être lue par morfPhoto. Rien n'est à convertir, et une
seconde indexation de la bibliothèque n'est pas nécessaire quand une base morfPhoto existe déjà.

## Ce qu'elle contient

`folders` (ce qui est surveillé), `files` (une ligne par fichier : lieu, taille, date, valeurs de prise de vue
comme ExifTool les a données, état présent ou disparu), `index_runs` et `index_errors` (l'historique des passes
et leurs échecs), `folder_contexts` (le contexte et le sujet d'un répertoire), et la bibliothèque :
`library_files`, `library_versions`, `library_keywords`, `library_sidecars` (une ligne par sidecar, lisible ou
non). Les valeurs sont stockées brutes : 49, 50 et 51 mm restent 49, 50 et 51, et un RAW et son JPEG sont deux
lignes. Une valeur inconnue est NULL, jamais zéro.

## L'ouverture

`Database::open` ouvre en lecture seule (le fichier n'est jamais modifié, pas même par une migration) ou en
lecture-écriture, ce qui crée le fichier s'il manque. `migrate` applique chaque version manquante dans l'ordre,
chacune dans sa propre transaction avec le nouveau numéro scellé à l'intérieur : un échec laisse la base entière
à la version précédente. Une base plus récente que ce que le programme connaît est refusée plutôt que mal lue.

## Le jeu de données depuis une base

`loadDataset` transforme les photos analysables d'une base en jeu de données du moteur : les photos présentes
et hors d'un dossier sorti des analyses, par ordre chronologique, dates inconnues en dernier. La lecture passe
par la même requête que l'export de jeu de données de morfPhoto, donc les deux donnent le même jeu.

- Un NULL est **absent**, jamais un zéro. Une date incompréhensible est **inexploitable**.
- Les labels et les mots-clés ne sont connus que si le sidecar de la version principale les porte : une liste
  vide est un « aucun » connu, pas un inconnu.
- La position de l'EXIF de l'image l'emporte ; celle d'un sidecar ne comble qu'un manque, et `gps_source` dit
  laquelle.
- L'empreinte (nom en minuscules, taille et date de prise de vue, jamais le chemin) est un FNV-1a 64 bits, le
  même que celui de morfPhoto, pour dédoublonner des jeux venus de plusieurs machines. La mise en minuscules suit
  les correspondances Unicode simples des alphabets latin, grec et cyrillique.
- Une base antérieure à la version 8 se charge sans les colonnes de la bibliothèque, et un avertissement le dit.

## Comment c'est vérifié

`test_sqlite` remplit une base à la main (un dossier sorti, un fichier disparu, une date inexploitable, une
bibliothèque à une version, une position de sidecar en repli) et vérifie chaque règle ci-dessus. Un contrôle
manuel (`tools/dataset-diff`) compare le jeu de données lu depuis une vraie base morfPhoto avec celui que
morfPhoto a exporté en JSON depuis la même base : 26 203 photos, chaque cellule de chaque colonne et son état,
aucune différence.

SQLite est compilé avec le projet (`third_party/sqlite`, version 3.55.0, domaine public) : rien n'est à installer
et toutes les plateformes font tourner la même version. Un hôte qui charge déjà SQLite dans le même processus (morfPhoto,
via Qt) configure avec `-DSILLAGE_SYSTEM_SQLITE=ON` pour lier la copie du système : deux copies dans un processus se
retirent mutuellement les verrous de fichier POSIX à la fermeture d'une connexion, ce qui casse le verrouillage d'une base
partagée.
