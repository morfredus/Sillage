# API

Le moteur a une seule liste d'opérations et un seul dispatcheur. Les trois façons de l'appeler
donnent les mêmes réponses, octet pour octet (un test le vérifie à chaque compilation) :

| Forme | Pour | Point d'entrée |
|---|---|---|
| C++ | hôtes écrits en C++ | `sillage::Engine` (`api/include/sillage/engine.h`), appels typés et `call(json)` |
| C | hôtes dans n'importe quel autre langage | `sillage.h` : `sillage_create`, `sillage_call`, `sillage_free_string`, `sillage_destroy` |
| Ligne de commande | scripts, hôtes qui lancent un processus | `sillage-cli`, une requête JSON par ligne avec `serve --stdio` |

L'interface C fait passer toutes les opérations par une seule fonction : ajouter une opération ne
change jamais l'en-tête. Seul le contrat JSON ci-dessous évolue, avec son propre numéro de version.

## Requête et réponse

Une requête est un objet JSON, une réponse est un objet JSON, sur une seule ligne en flux.

```json
{"v":1, "id":"7", "op":"histogram", "dim":"lens",
 "query":{"filters":{"rejected":["false"], "year":{"from":2020}}}}
```
```json
{"v":1, "id":"7", "ok":true,
 "result":{"total":2210, "known":1840, "absent":370, "unusable":0,
           "rows":[{"key":"XF35mmF2","count":912}, {"key":"XF16-55","count":501}]}}
```

- `v` est la version du contrat (1). Une requête sans `v` vise la version courante ; une autre valeur
  est refusée avec `unsupported_version`.
- `id` est renvoyé tel quel (n'importe quelle valeur JSON), pour que l'hôte associe réponses et requêtes.
- Un échec est `{"ok":false, "error":{"code":..., "message":...}}`. Codes : `bad_json`, `bad_request`,
  `unsupported_version`, `unknown_op`, `no_dataset`, `bad_dataset`. Rien ne lève d'exception à travers l'interface.
- Chaque chiffre vient avec son dénominateur. Une valeur qu'aucune photo de l'ensemble ne possède est
  `null`, jamais `0` : une statistique ne compte que les photos où l'information est connue, et dit combien.

## La requête (`query`)

`query` est facultative (sans elle : toutes les photos).

| Champ | Sens |
|---|---|
| `filters` | un nom de dimension et une liste de choix : un OU dans une dimension, un ET entre dimensions |
| `filters.year` | une liste d'années, ou une période `{"from":2020,"to":2022}` |
| `filters.place` | `{"step": 0.1, "cells": [[lat_index, lon_index], ...]}` : des cases de la grille comme les nomme `places` ; une photo sans position ne passe jamais |
| `filters.<dimension numérique>` | une liste de plages `{"min":33,"max":60}`, bornes incluses |
| `excluded_cameras`, `owned_cameras` | boîtiers écartés de la pratique, boîtiers possédés ; une photo sans boîtier connu n'est jamais écartée par l'un ni l'autre |
| `drop_unknown_camera` | `true` avec `owned_cameras` : les photos sans boîtier connu sont écartées aussi, donc seules restent les photos d'un boîtier possédé (`false` par défaut) |

Un filtre sur une dimension ne garde que les photos dont la valeur est connue : une photo sans boîtier connu ne passe jamais
`filters.camera`, quels que soient les choix. C'est ainsi que s'écrit « mes boîtiers » dans la fenêtre (les boîtiers sont
cochés, et le filtre est enregistré). `owned_cameras` est un autre mécanisme, gardé pour les résultats de morfAnalytics : il
écarte les photos des autres boîtiers mais garde celles sans boîtier connu, sauf si `drop_unknown_camera` dit le contraire.

Les choix sont des libellés (texte, entiers, `true` ou `false`) : une requête écrite pour un jeu de
données se lit pareil sur un autre. Un filtre mal orthographié est une erreur, jamais un filtre vide.

Dimensions : `camera`, `lens`, `file_type`, `folder`, `context`, `subject`, `year`, `month`, `rating`,
`rejected`, `picked`, `edited`, `developed`, `source`, `color_label`, `keyword`, `exposure_program`, `picture_style`, `file_kind`,
`lens_kind`, `make`, `unreadable` (`true` quand le fichier entier n'a pas pu être lu ; un jeu de données JSON la donne dans une colonne booléenne du même nom). Dimensions numériques : `focal_length`, `focal_length_effective` (la focale réelle multipliée par le zoom du recadrage), `focal_length_35` (l'équivalent 35 mm), `aperture`, `iso`, `shutter_speed`, `exposure_compensation`. Les plages de focales par défaut se suivent sans trou, de « ≤15 mm » à « ≥1000 mm ».

## Opérations

| `op` | Champs | Résultat |
|---|---|---|
| `describe` | - | `api_version`, `engine_version`, `loaded`, `rows`, les dimensions, mesures et opérations |
| `load` | `dataset` (la forme colonnaire) | `rows`, `warnings` ; un jeu refusé laisse le précédent en place |
| `count` | `query` | `total`, et par dimension combien de photos ont l'information |
| `histogram` | `query`, `dim`, `ranges` facultatif | `total`, `known`, `absent`, `unusable`, `outside` (valeurs connues dans aucune tranche), `rows` de `{key, count}` (avec `min`, `max` pour les tranches numériques) |
| `matrix` | `query`, `rows`, `cols`, `measure` facultatif, `rows_ranges`, `cols_ranges` (tranches propres `{min, max, label}` pour un axe numérique) | `rows`, `cols`, `cells[ligne][colonne]` de `{photos, value, known, total}`, `classified`, `unclassified` |
| `summary` | `query` | médianes, taux, note moyenne, et focales, objectifs, mots-clés, logiciels, labels les plus fréquents |
| `compare` | `query_a`, `query_b` | `a` et `b`, deux résumés calculés de la même façon |
| `profile` | `query` | la pratique du photographe, voir plus bas |
| `profile_changes` | `query_a`, `query_b` | `changes` : ce qui a bougé dans la pratique de `query_a` à `query_b`, voir plus bas |
| `profile_by_context` | `query` | le profil de la sélection et un par contexte, avec ce qui distingue chacun du reste, voir plus bas |
| `af_map` | `query` | où le boîtier a placé la zone AF |
| `gear` | `query` | à quoi sert chaque objectif, voir plus bas |
| `quality` | `query` | `photos`, `fields` (`field`, `group`, `known`, `absent`, `unusable`, `known_rate`), `groups` (`group`, `fields`, `complete`, `empty`) et `keyword_rules` (voir plus bas) |
| `places` | `query`, `step` facultatif (degrés, 0,1 par défaut) | `step`, `total`, `located` (photos à la position connue), `cells` de `{lat_index, lon_index, photos}`, les plus fournies d'abord ; une case est le carré de la grille dont le coin sud-ouest est `index * step` |
| `drift` | `query` | `years` (croissant) de `{year, photos, average_rating, edited_rate, rejected_rate, keyword_known}` (chaque taux ou moyenne avec `value`, `known`, `total`) et `keywords` : les dix plus utilisés, chacun avec `photos` et `per_year` aligné sur `years` |
| `overview` | `query` | `photos`, `first` et `last` jour, `cameras`, `lenses`, `focal_lengths` (combien de différentes), `exif_usable` (boîtier connu avec au moins un réglage) `incomplete` (une focale, une ouverture ou un ISO manque) et `with_library` (un sidecar ou un XMP parle de la photo) |
| `breakdown` | `query`, `dim`, `limit` facultatif (15) | `total` (combien de valeurs) et `rows` de `{key, photos, average_rating, edited_rate, rejected_rate}` (chacun avec `value`, `known`, `total`), les plus fréquentes d'abord |
| `top_focals` | `query`, `limit` facultatif (12) | `rows` de `{key: "35 mm", count, min, max}` : les focales les plus utilisées, au millimètre entier |
| `timeline` | `query` | `first_year`, `last_year` et `cameras`, les plus utilisés d'abord, chacun avec `shots`, `years` (celles où il a servi), `first` et `last` mois (`AAAA-MM`) |
| `set_context_rules` | `rules` | `rules` : combien ; les règles de mots-clés du moteur sont remplacées (marche sans jeu de données), un texte refusé ne change rien |
| `context_rules` | - | les règles que le moteur détient, sous la forme que prend `set_context_rules` |
| `keyword_usage` | `query` | `rows` de `{keyword, photos, context}` : les mots-clés des photos tels qu'écrits, du plus utilisé au moins utilisé, avec le contexte que les règles donnent à chacun (vide quand aucune règle ne le liste) |

Mesures : `count`, `median_focal_length`, `median_aperture`, `median_iso`, `median_shutter_speed`,
`median_focal_length_35`, `median_exposure_compensation`, `average_rating`, `edited_rate`, `developed_rate`, `rejected_rate`, `picked_rate`, `keyword_rate`. Les taux vont de 0 à 1.

`keyword` et `color_label` ne peuvent pas être un axe de matrice : une photo tomberait dans plusieurs cases.

### Profil

`profile` décrit une pratique à partir des métadonnées des photos retenues, en un seul passage et avec le même
comptage que toute autre opération. Un RAW et son JPEG jumeau (`file_kind` `jpeg_of_pair`), comme une copie enregistrée par digiKam à partir d'un autre fichier (`derived`), sont une seule prise de
vue, comptée une fois (quand les filtres ne gardent que la copie, c'est elle qui la représente) ; `photos` est la taille de la sélection et `shots` ce qui reste. Chaque
statistique donne les photos sur lesquelles elle repose (`known`, `total`) ; une valeur que personne n'a est `null`,
jamais 0.

- **Développement** : `developed_rate`, `edited_rate`, `rejected_rate`, `picked_rate`, `average_rating`.
- **Technique** : `median_focal_length`, `median_focal_length_35`, `median_aperture`, `median_shutter_speed`,
  `median_iso`, `median_exposure_compensation` ; `top_focal_lengths_35` (millimètres entiers, équivalent 35 mm) ;
  répartitions dans les plages par défaut, plages vides omises : `focal_lengths`, `apertures`, `shutter_speeds`,
  `isos`, `exposure_compensations`.
- **Concentration** : `top_focal_share` (part des prises de vue faites aux trois focales les plus utilisées) et
  `focal_lengths_used` (combien pèsent au moins 2 % des prises de vue).
- **Habitudes** : `exposure_program` (`manual`, `program`, `aperture_priority`, `shutter_priority`, `creative`,
  `action`, `portrait`, `landscape`), `lens_kind` (`prime` ou `zoom`, d'après les focales auxquelles l'objectif a servi,
  à partir de trois prises de vue), `file_kind` (`raw`, `jpeg`, `raw+jpeg`), `picture_style` (tel que le boîtier le
  nomme) et `styles_by_camera`, les styles les plus utilisés des six boîtiers les plus utilisés.
- **Rythme** : `by_year` (croissant), `by_month` (`1` à `12`), `by_weekday` (`mon` à `sun`) et `by_hour` (`00` à `23`),
  avec leurs cases vides conservées pour qu'un mois calme se lise comme un trou ; `active_days` et
  `shots_per_active_day` (la médiane).
- **Matériel** : `cameras` et `lenses`, les huit plus utilisés, chacun avec `shots`, `first_year` et `last_year`.
- **Focales réellement utilisées** : `focal_by_lens` et `focal_by_camera`, les huit ayant le plus de prises de vue, avec `label`,
  `shots`, `known` (celles qui ont une focale), `lowest`, `median`, `highest` (équivalent 24 × 36, `null` si aucune n'est connue),
  `top` (les cinq millimètres entiers les plus utilisés) et `ranges` (les focales usuelles du format, comptées comme `focal_lengths`).
- **Focales par marque** : `focal_by_make`, les huit marques ayant le plus de prises de vue, chacune avec ses douze couples
  boîtier et objectif les plus utilisés (groupés par boîtier), avec `make`, `camera`, `lens`, `shots`, `known`, `lowest`,
  `median`, `highest` et `top` (les trois millimètres entiers les plus utilisés), équivalent 24 × 36. Les prises de vue sans
  boîtier ou sans objectif sont écartées.
- **Le recadrage fait par la personne** (lu dans les sidecars d'ART, RawTherapee, darktable, DxO et Lightcraft, voir SIDECARS.md) :
  `median_focal_length_effective` et `median_focal_length_35_effective` (les focales multipliées par le zoom `1 / racine(part gardée)` ;
  une prise de vue sans recadrage connu garde sa focale réelle), `focal_lengths_effective` (les focales réelles par plage, recadrage
  compté), `crop_known` (les prises de vue dont un sidecar dit le recadrage, « pas de recadrage » compris) et `cropped` (parmi elles,
  celles qui gardent moins que le cadre). Dans un jeu de données JSON la colonne est `crop_share` (de 0 à 1, 1 = pas de recadrage).
- **Focales calculées et estimées** : `focal_computed` et `focal_estimated`, combien des prises de vue avec un équivalent 24 × 36
  connu en ont un que le boîtier n'a pas écrit (calculé par ExifTool d'après le facteur de recadrage, ou estimé par Sillage), et les
  deux mêmes comptes `computed` et `estimated` dans chaque ligne de `focal_by_lens`, `focal_by_camera` et `focal_by_make`. Une
  focale, une ouverture, une vitesse ou un ISO de 0 ou moins est illisible, jamais connu.
- **Sujets et contextes** : `subjects` et `contexts`, comptés comme n'importe quelle catégorie, sur les prises de vue.
- **Observations** : `observations`, une liste de chiffres que la pratique montre, chacun avec `kind`, `subject`, `value`,
  `share` (0 à 1), `expected` (la part si les prises de vue étaient réparties uniformément, 0 quand cette référence n'a pas de
  sens) et `shots` (ce sur quoi la part est comptée). Un chiffre n'est pas donné en dessous de 30 prises de vue ; un genre est
  absent quand ses données manquent. Les genres : `aperture` (`value` est l'ouverture la plus utilisée, au dixième),
  `zoom_ends` (`subject` est le zoom aux plus nombreuses prises de vue, `share` la part faite dans les 15 % extrêmes de la
  plage de focales où il a servi, à chaque bout ; 30 % si l'usage était uniforme), `season` (`value` est le premier des trois
  mois consécutifs aux plus nombreuses prises de vue, de 1 à 12, décembre enchaîne sur janvier ; `expected` 25 %), `weekend`
  (la part faite un samedi ou un dimanche ; `expected` 2/7) et `main_camera` (`subject` est le boîtier aux plus nombreuses
  prises de vue, `value` le nombre de boîtiers qui en portent au moins 5 %). Le moteur rend des chiffres, jamais des phrases :
  les mots appartiennent au programme qui les montre.

### Changements de profil

`profile_changes` compare la pratique dans deux ensembles de prises de vue, en général deux périodes (`query_a` est la plus
ancienne, `query_b` la plus récente ; chacune est une `query` avec ses propres filtres, par exemple deux plages de `year`).
Il rend `changes`, une liste dans un ordre fixe de ce qui a bougé, chacun avec `kind`, `before`, `after`, `subject_before`,
`subject_after`, `shots_before` et `shots_after` (ce sur quoi le chiffre est compté). Un changement n'est listé que si les
deux côtés reposent sur au moins 30 prises de vue et que le chiffre a bougé. Les genres : `focal_length` (équivalent 35 mm),
`aperture` et `iso` (la médiane, dans `before` et `after`, quand elle diffère), `main_camera`, `main_lens` et
`exposure_mode` (le plus utilisé, dans `subject_before` et `subject_after`, quand il a changé ; `shots_*` sont ses prises de
vue) et `edited` (la part de prises de vue retouchées, de 0 à 1, quand elle a bougé de cinq points ou plus). La liste est
vide quand rien n'a assez bougé, ou qu'un côté a trop peu de prises de vue. Tous les autres chiffres sont le `profile` de
chaque requête.

Le moteur ne qualifie jamais un tempérament : il rapporte ce que montrent les métadonnées et laisse la lecture à la
personne. Le mode d'exposition, le style d'image et la correction viennent des données de prise de vue des fichiers ;
un catalogue indexé avant qu'elles soient demandées doit être réindexé en entier pour les remplir.

### Points de mise au point

`af_map` (`Engine::afMap` en C++) renvoie `shots`, `located` (prises de vue avec une position), `columns`, `rows`,
`landscape` et `portrait` (chacun `shots` et `cells`, ligne par ligne depuis le coin haut gauche), `median_size` (part du
cadre couverte par la zone, ou nul), `modes` `{mode, shots}` et `cameras` `{camera, shots, located}`.

### Matériel

`gear` (`Engine::gear` en C++, `sillage-cli gear`) renvoie `photos`, `shots`, `shots_with_lens`, `shots_with_context` (parmi
les prises de vue avec un objectif) et `lenses`, les plus utilisés d'abord. Les prises de vue sont comptées comme dans
`profile`. Chaque objectif a `lens`, `shots`, `zoom`, `first_year`, `last_year`, `last_month`, `shortest`, `longest` et
`most_used` (focales réelles, en millimètres entiers), `at_shortest` et `at_longest` (part des prises de vue exactement à
ces deux focales, zooms seulement, `value` nul sous 30 prises de vue), `average_rating`, `edited_rate`, `rejected_rate`,
`crop_known`, `cropped`, `with_context` et `contexts`, chacun `{context, shots, context_shots}` : `context_shots` compte
les prises de vue de ce contexte, tous objectifs confondus. Rien ici n'est un conseil, et seuls les objectifs vus dans les
photos apparaissent.

### Profil par contexte

Une photothèque peut contenir plusieurs pratiques côte à côte, et un seul profil pour toutes n'en décrit aucune.
`profile_by_context` (`Engine::profilesByContext` en C++, `sillage-cli profile-by-context`) rend, pour la sélection de
`query` :

- `all` : le `profile` de toute la sélection ;
- `with_context`, `without_context` et `unreadable_context` : combien de fichiers de la sélection ont un contexte, n'en ont
  pas (absent) et en ont un qui n'a pas pu être lu (inexploitable), pour qu'aucun chiffre ne paraisse plus exact que les
  données ;
- `ambiguous` : combien de fichiers correspondent aux mots-clés de plus d'une règle (ils portent le contexte de la
  première) ; 0 quand aucune règle n'a été appliquée ;
- `contexts` : une entrée par contexte, celui qui a le plus de prises de vue en premier et les égalités dans l'ordre des
  noms, chacune avec `context` (le nom), `profile` (le `profile` de ses fichiers) et `against_rest` : ce qui a bougé du reste
  de la sélection (`before`) à ce contexte (`after`), sous la forme de `profile_changes` et avec la même règle (énoncé
  seulement quand les deux côtés reposent sur au moins 30 prises de vue).

Le moteur ne dit jamais ce qu'est un contexte, professionnel ou personnel par exemple : les noms viennent des fichiers de
dossier ou des règles de mots-clés écrites par la personne. Les autres filtres de la requête s'appliquent à chaque profil.

### Qualité

`quality` dit, pour les photos retenues, ce que chaque champ contient vraiment, dans les trois états
d'une valeur : `known` (connue), `absent` (personne ne l'a donnée) et `unusable` (donnée mais illisible).
Pour chaque champ, les trois nombres font `photos`, et `known_rate` est `known` sur `photos` (de 0 à 1, 0 sans photo) : la part
est calculée par le moteur, une fenêtre ne fait que l'écrire. Les champs arrivent dans un ordre fixe, en trois groupes :

- `shooting` : `taken_at`, `camera`, `lens`, `focal_length`, `aperture`, `iso`, `shutter_speed_s` ;
- `place` : `latitude`, `longitude` ;
- `development` : `rating`, `rejected`, `edited_any`, `picked`, `developed`, `keywords`, `color_labels`, `source`.

Pour chaque groupe, `complete` compte les photos qui ont tous les champs du groupe et `empty` celles
qui n'en ont aucun. Dans `development`, une photo vide est une photo dont aucun sidecar ni catalogue ne
dit rien ; une note de 0 veut dire « non noté » et se lit comme absente, jamais comme une note de zéro. Cela sert à dire sur combien de
photos repose une statistique avant de l'afficher.

### Les contextes depuis les mots-clés

La dimension `context` peut suivre les mots-clés que les photos portent déjà, par des règles que l'hôte donne au moteur. Une
règle dit « ces mots-clés donnent ce contexte » ; une photo reçoit le contexte de la première règle (dans l'ordre de la
liste) que l'un de ses mots-clés satisfait, donc une photo a un seul contexte et rien n'est compté deux fois. Les mots-clés
restent une dimension à part. Un mot-clé se compare sans tenir compte de la casse, des accents ni des espaces (`Street`,
`street`, `Rue`/`rue`), et son orthographe n'est jamais changée.

```
{"version": 1, "priority": "keywords",
 "rules": [{"context": "Déplacements", "keywords": ["Voyage", "Vacances", "Week-end"]},
           {"context": "Rue", "keywords": ["street photography", "rue"]}]}
```

- `priority` dit quelle source donne le contexte quand les deux en ont un : `keywords` (par défaut) ou `folder`, le fichier de
  contexte du dossier (`.morfphoto.json`). L'autre source remplit les photos dont la première ne dit rien. Sans règle, le
  contexte est celui des fichiers de dossier.
- Les règles sont gardées par le moteur d'un chargement à l'autre et remplacées en bloc. L'hôte les range dans sa
  configuration ; `contextRulesToJson` et `contextRulesFromJson` écrivent et lisent ce texte en C++.
- Une photo aux mots-clés inconnus (ou dont un sidecar était illisible) n'a pas de contexte venant des mots-clés, et une photo
  dont aucun mot-clé n'est listé par une règle non plus : ce n'est pas une erreur, elle garde ses mots-clés. `quality` dit
  combien il y en a, dans `keyword_rules` : `active`, `with_keywords` (photos qui portent des mots-clés), `unassociated` (parmi
  elles, combien n'ont aucun mot-clé qu'une règle liste) et `ambiguous` (combien ont des mots-clés de plusieurs règles : la
  première règle leur a donné leur contexte).
- `keyword_usage` est ce qu'il faut à une fenêtre pour bâtir les règles : les mots-clés du catalogue, combien de photos portent
  chacun, et le contexte que chacun donne.

## Ligne de commande

```
sillage-cli histogram --dataset photos.json --dim lens --filter rejected=false --from 2020
sillage-cli matrix --dataset photos.json --rows year --cols file_type --measure median_iso
sillage-cli summary --dataset photos.json --filter focal_length=33:60
sillage-cli quality --dataset photos.json --from 2020
sillage-cli keyword-usage --catalog catalogue.db --context-rules regles.json
sillage-cli serve --stdio --dataset photos.json
sillage-cli count --catalog catalogue.db
sillage-cli index catalogue.db --root D:/Photos --folder D:/Photos/2024 --provider xmp
```

`--catalog` lit les photos directement dans un catalogue (celui de Sillage ou de morfPhoto) au lieu d'un jeu de données JSON.
`--context-rules FICHIER` donne les règles de mots-clés (un fichier JSON, voir plus haut) à toute commande d'analyse.
`index` n'est pas une opération du moteur : il remplit un catalogue (voir `INDEXING.md`) et affiche ses compteurs. Il peut aussi lire
les bibliothèques d'autres logiciels (`--digikam`, `--darktable`, `--lightroom`, voir `INDEXING.md`).

Chaque commande construit une requête et affiche le `result` ; `--raw` affiche la réponse entière.
Code de sortie 0 en cas de succès, 1 quand le moteur répond par une erreur, 2 pour une erreur d'usage.
Sous Windows les tubes sont binaires : un message se termine par un saut de ligne, jamais par un
retour chariot suivi d'un saut de ligne.

## Pas encore là

`apply_delta` et `index` (voir l'étude d'architecture) ne sont pas
implémentées. Les schémas JSON des requêtes et réponses restent à publier.
