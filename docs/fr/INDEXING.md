# La passe d'indexation

`runIndex` met le catalogue à jour d'après les dossiers surveillés. Il orchestre les fournisseurs (le parcours des
dossiers, ExifTool, les lecteurs de sidecars, le catalogue) et n'applique aucune règle photographique qui lui soit
propre : les règles sont celles de morfPhoto, pas à pas, pour que les deux programmes puissent indexer la même
bibliothèque dans la même base.

## Une passe

Pour chaque dossier actif, dans l'ordre :

1. **Vérifications** : le dossier est sous sa racine autorisée ; la racine est joignable (réponse dans un délai).
2. **Parcours** : les images et les fichiers sidecar sont listés. Un fichier hors des racines autorisées est
   ignoré.
3. **Lecture** : un fichier neuf est lu par ExifTool puis inséré. Un fichier connu est relu quand sa taille ou sa
   date a changé (toujours, en mode complet) ; sinon il est seulement marqué vu. Un fichier dont la lecture échoue
   est compté et journalisé, et garde ses anciennes valeurs : un accroc n'efface jamais ce qui est connu.
4. **Bibliothèque** (quand des fournisseurs sont donnés) : les sidecars de chaque image sont appariés par le nom, et
   relus seulement quand l'empreinte de leurs noms, tailles et dates a changé, ou quand l'image elle-même a changé
   (une passe complète relit toutes les images mais pas les sidecars qui n'ont pas bougé : chacun coûte un aller-retour
   sur un partage réseau). Le XMP embarqué vient de la réponse d'ExifTool déjà stockée, sans seconde lecture de l'image.
5. **Fichiers disparus** : un fichier qui n'est plus listé est marqué disparu, sauf sur un disque amovible (son
   absence est normale).

## Ce qu'elle ne fait jamais

- **Marquer des fichiers disparus après un parcours partiel.** Si la source disparaît en cours de passe, ou si le
  système de fichiers échoue, le dossier est laissé tel quel et la passe se termine « interrompue ». Idem pour une
  racine injoignable dès le départ.
- **Annoncer une passe terminée alors que le catalogue a refusé des écritures.** Une écriture qui échoue (disque
  plein, catalogue verrouillé par un autre programme) est comptée, et la passe se termine « incomplète » avec
  `writeFailures` et le nombre d'erreurs relevé ; après 25 échecs elle abandonne, car lire le reste pour rien pourrait
  prendre des heures. Une passe qui ne peut même pas s'enregistrer dans le catalogue se termine « échouée » et ne lit rien.
- **Garder la base verrouillée pendant qu'ExifTool travaille.** Les écritures vont par lots (200 fichiers ou une
  seconde), et un lot est fermé autour de chaque lecture lente : un autre programme peut écrire entre deux fichiers.
- **Modifier une photo ou un sidecar.** La passe ne fait que les lire.

## Arrêter une passe

`IndexOptions::cancelled` est demandée avant chaque dossier et avant chaque fichier ; quand elle rend vrai, la passe
s'arrête, se termine « interrompue », garde ce qu'elle a lu et ne marque rien disparu (une partie d'un dossier ne dit
rien du reste). Le bouton Arrêter de l'application s'en sert. La passe suivante reprend là où les données s'arrêtent.

## La progression

La passe liste chaque dossier une fois avant de lire quoi que ce soit (phase `counting`, avec les dossiers listés
jusque-là), donc le total du passage entier est exact dès le premier fichier et ne bouge plus ; le listage coûte bien
moins que les lectures. Ensuite, en phase `indexing`, le rappel reçoit le dossier en cours avec son propre compte
(`folderFilesSeen` sur `folderFilesTotal`, à zéro à chaque dossier) et les fichiers traités du passage entier sur le
total. Le compteur avance après chaque fichier lu par ExifTool, pas tous les quelques fichiers : un partage lent ne
paraît jamais bloqué.

## L'empreinte de la bibliothèque

La bibliothèque d'une photo n'est relue que si son empreinte change : SHA-1 des fournisseurs utilisés et du nom, de
la taille et de la date de chaque sidecar apparié, écrit comme morfPhoto l'écrit. Une base faite par l'un des deux
programmes est donc comprise par l'autre, et un nouveau fournisseur ou un sidecar touché est remarqué.

## La bibliothèque propre de digiKam

digiKam garde notes, étiquettes et tags dans sa base (`digikam4.db`, SQLite), et ne les écrit dans les fichiers que si la personne le lui
a demandé. Avec `digikamDb` dans les options d'indexation (`--digikam FICHIER` en ligne de commande), la base est lue, **en lecture
seule**, comme une source de plus de la bibliothèque photo, sous le fournisseur `digikam` : note (`-1` et `0` veulent tous deux dire
non noté), rejeté et choisi (d'après les étiquettes de choix), étiquettes de couleur (rouge, jaune, vert, bleu et magenta, que le moteur
appelle violet ; orange, gris, noir et blanc n'ont pas de place dans les cinq couleurs du moteur), mots-clés (l'arbre des tags, joint
par ` | `, une personne nommée comprise, les tags propres à digiKam et les visages sans nom écartés) et la position.

- **Quelle photo est laquelle.** La base garde la collection et le chemin dans la collection ; le moteur refait le chemin complet et le
  rapproche, sans tenir compte de la casse, des fichiers des dossiers suivis. digiKam écrit la collection relativement à son disque
  (`/Users/moi/Pictures` est `C:/Users/moi/Pictures` sous Windows). Le disque est trouvé grâce au point de montage que l'identifiant de la collection indique (un partage réseau
  l'indique toujours), sinon en essayant les lecteurs un à un (Windows) ou les disques montés (`/mnt`, `/media`, `/media/<utilisateur>`,
  `/run/media/<utilisateur>`, `/Volumes`). Une collection introuvable est
  signalée dans `IndexResult::warnings` et ses photos sont simplement inconnues de digiKam ; `digikamRoots`
  (`--digikam-root DE=VERS`) la place à la main.
- **Qui l'emporte.** Les sidecars d'abord, digiKam comble ce qu'ils ne disent pas ; un sidecar qui dit des étiquettes ou des mots-clés,
  même une liste vide, cache ceux de digiKam. `preferredSidecar = "digikam"` (`--prefer digikam`) met digiKam en premier.
- **Relu quand digiKam change.** Ce que la base dit d'une photo entre dans l'empreinte de sa bibliothèque.
- **Pas lu.** Titres et légendes, droits d'auteur, historique des versions, visages et corbeille (les images dont l'état n'est pas
  « visible » sont ignorées). Une base MySQL n'est pas lue : seulement le fichier SQLite.
- **Vérifié** sur une vraie base (DBVersion 17, 26 257 images) : sur un album dont digiKam avait aussi écrit les XMP, la bibliothèque lue
  dans la base (`--prefer digikam`) et celle lue dans les XMP donnent la même note, le même rejet, le même choix, les mêmes
  étiquettes et les mêmes mots-clés pour les 74 photos.

## Les bibliothèques de darktable et de Lightroom Classic

Elles se traitent comme celle de digiKam : lues **en lecture seule**, sur demande, comme des sources de plus. Les sidecars passent
d'abord et la base comble ce qu'ils ne disent pas ; `--prefer darktable-db` ou `--prefer lightroom` inverse cela. Ce que la base dit
d'une photo entre dans son empreinte : un changement est relu à la passe suivante.

| | darktable | Lightroom Classic |
|---|---|---|
| Option | `darktableDb` (`--darktable library.db`) | `lightroomCatalog` (`--lightroom CATALOGUE.lrcat`) |
| Fournisseur | `darktable-db` | `lightroom` |
| Note et rejet | oui | oui |
| Drapeau « sélectionnée » | n'existe pas | oui |
| Labels couleur | oui | les noms des jeux par défaut en français, anglais, allemand, espagnol et italien ; un autre nom reste inconnu |
| Mots-clés | oui, noms lus dans `data.db` à côté de `library.db` ; ceux de darktable sont écartés | oui, en arbre |
| Position | oui | oui |
| Recadrage | oui, le même décodage que dans un sidecar | oui, sauf s'il est redressé (angle non nul) : inconnu |
| « Retouchée » | oui, comme darktable le dit lui-même | inconnu |
| Copies | les duplicata sont des versions | les copies virtuelles sont des versions |

- **Fermer le programme.** darktable et Lightroom gardent leur base verrouillée tant qu'ils tournent. La passe ne démarre alors pas, avec
  un message qui le dit. Continuer sans la base effacerait des photos ce qu'elle leur avait donné.
- **Dossiers déplacés.** Les deux bases notent des chemins complets. Un dossier absent de la machine est signalé ;
  `--darktable-root DE=VERS` et `--lightroom-root DE=VERS` remplacent le début du chemin.
- **Pas lu.** Titres, légendes, droits d'auteur, collections.
- **Vérifié** pour darktable sur une base créée par darktable 4.6.1.
- **Pas encore vérifié** pour Lightroom Classic sur un vrai catalogue. Adobe ne documente pas cette base : les tables lues sont celles
  qu'utilisent d'autres programmes qui lisent des catalogues. Tout ce qui dépasse les images et leurs dossiers est facultatif, et une
  table différente de l'attendu est signalée.

## Contexte d'un dossier

Chaque dossier de photos peut contenir un `.morfphoto.json` (contrat `morfphoto-context/2`) : le genre de sortie
(contexte) et ce qu'elle montre (sujet), avec en option un motif et une description. La passe le lit quand il est
nouveau ou que sa date a changé, et l'oublie quand il a disparu. `schema` et `context` sont obligatoires, `subject`
aussi à partir du schéma 2 : s'il manque, le fichier est invalide et une erreur `context` est journalisée. Une valeur
hors vocabulaire (7 contextes, 6 sujets) est conservée telle quelle, en majuscules, et journalisée comme
avertissement : elle n'est jamais convertie. Un schéma plus récent est lu au mieux. Le fichier reste la vérité ; le
catalogue n'en garde qu'une copie reconstructible.

## En ligne de commande

```
sillage-cli index catalogue.db --root D:/Photos --folder D:/Photos/2024 --provider darktable --provider xmp
sillage-cli count --catalog catalogue.db
```

`index` crée ou migre le catalogue, ajoute les dossiers donnés avec `--folder` (ils sont retenus pour la passe
suivante), lance une passe et imprime ses compteurs en JSON ; la progression va sur la sortie d'erreur. Sans
`--folder`, les dossiers déjà présents dans le catalogue sont réindexés. `--prefer NOM` croit un lecteur de sidecar quand deux se
contredisent (sinon le plus récemment écrit l'emporte ; voir [SIDECARS.md](SIDECARS.md)). `--full` relit tous les fichiers,
`--exiftool FICHIER` désigne le binaire. `--catalog` permet aux commandes d'analyse de lire les photos directement
dans un catalogue fait par Sillage ou morfPhoto, sans jeu de données JSON entre les deux.

Les bibliothèques d'autres logiciels sont données par leur fichier, chacune avec son option `-root` pour les dossiers déplacés :

```
sillage-cli index catalogue.db --root D:/Photos --folder D:/Photos --digikam digikam4.db
sillage-cli index catalogue.db --darktable library.db --darktable-root /ancien/disque=/media/moi/disque
sillage-cli index catalogue.db --lightroom "Lightroom Catalog.lrcat" --prefer lightroom
```

Une bibliothèque donnée une fois n'est pas retenue : la redonner à chaque passe, sinon les photos sont relues sans elle.

## Pas encore couvert

La surveillance des dossiers : une passe se lance quand on la demande.

## Comment c'est vérifié

`test_indexer` exécute toute la passe avec un vrai ExifTool sur de minuscules JPEG : première passe, rien de relu à
la seconde, un fichier modifié, un fichier disparu puis revenu, le mode complet, une source injoignable, des
dossiers choisis, les racines autorisées, la bibliothèque éteinte, ExifTool absent. Un contrôle manuel
(`tools/index-diff`) indexe une année d'une vraie bibliothèque et compare le jeu de données avec l'export de
morfPhoto des mêmes photos : 1 237 photos appariées par empreinte, chaque cellule et chaque état identiques.
