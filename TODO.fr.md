# Sillage : à faire

Ce qui est prévu, sans ordre fixe. Version anglaise : [TODO.md](TODO.md).

## Une zone de recherche dans le panneau de filtres

Une catégorie qui a beaucoup de valeurs devient difficile à parcourir. Sous le nom d'une catégorie, une zone de recherche
où l'on tape le début d'un nom réduit la liste aux valeurs qui correspondent. Les valeurs affichées restent cochables, et
une valeur cochée le reste, et reste comptée dans le titre, quand la recherche la cache.

- Seulement pour les catégories qui peuvent avoir beaucoup de valeurs : boîtier, objectif et type de fichier. Pas pour celles
  qui n'ont que quelques valeurs fixes (type d'objectif, fichiers de la prise de vue, source des métadonnées, retouchée,
  note).
- Retenue et rejetée deviennent une seule catégorie nommée « Drapeau » (« Flag » dans l'interface anglaise de Lightroom), avec
  deux cases, « Sélectionnée » et « Rejetée », au lieu de deux catégories de deux valeurs chacune.

## Vocabulaire des catalogueurs

Les mots du programme devraient être ceux que les photographes connaissent déjà de Lightroom, darktable, digiKam, Capture One
et Photo Mechanic, pas des mots du moteur : « Drapeau », « Note », « Étiquette de couleur », « Mots-clés », « Retouchée »,
« Type de fichier », « Boîtier », « Objectif ». Un passage en revue de chaque libellé (filtres, graphiques, tableaux, page
Profil, aide, traductions françaises) face à ces programmes, et un glossaire dans les docs qui dit quel mot correspond à quel
champ du moteur. Quand les programmes divergent, le mot le plus courant l'emporte ; les mots français suivent l'interface
française des mêmes programmes.

## Filtres enregistrés

Un filtre qu'on peut enregistrer sous un nom, modifier, et appliquer en un clic : « Mes boîtiers », « Mes objectifs » et ainsi
de suite. L'usage principal est de n'analyser que le matériel réellement possédé, puisqu'une photothèque contient aussi des
photos faites avec du matériel prêté, ce qui fausse les statistiques d'une pratique.

- Le moteur reçoit déjà un `Filter` : un filtre enregistré est un `Filter` nommé et sérialisé (JSON), donc la fenêtre ne
  contient aucune logique et la ligne de commande et les intégrations peuvent s'en servir aussi.
- Où le garder reste ouvert : un filtre « Mes boîtiers » appartient à la personne, pas à un catalogue, mais ses valeurs
  viennent du catalogue.
- Une valeur qui n'est plus dans le catalogue (un boîtier disparu) doit être montrée, sans jamais faire planter la page.
- Dans la fenêtre : une liste en haut du panneau de filtres avec enregistrer, renommer et supprimer, et une entrée du menu
  Affichage.
- Un filtre dit quel matériel ou quel thème est regardé ; la période est un choix à part (les cases d'années), donc un
  filtre peut être enregistré avec une période, mais les deux restent deux notions.

## Gestion des contextes

Les contextes sont affichés aujourd'hui (la dimension `context`, lue dans les fichiers de contexte des dossiers) mais ne se
gèrent pas.

- Un onglet dédié pour les lister, les modifier et les créer, avec quelques vignettes des photos pour choisir le bon, comme
  dans PhotoHub.
- Dans les préférences, la liste des contextes disponibles, que la personne crée et modifie librement, avec une hiérarchie
  (parent et enfant).
- Le moteur apprend la hiérarchie : un filtre sur un parent inclut ses enfants.
- Deux choses restent séparées : la définition des contextes (nom, parent, hiérarchie) et l'affectation d'un contexte à un
  dossier. Les contextes reçoivent des identifiants stables si le format de morfPhoto le permet, pour que renommer l'un
  ne réaffecte rien.
- L'écriture se fait avec soin : le programme ne modifie jamais photos ni sidecars sans demande, et les fichiers de contexte
  des dossiers gardent le format de morfPhoto pour que les deux programmes se lisent.
- Les vignettes sont en lecture seule et gardées en cache, jamais à côté des photos ; un RAW utilise son aperçu embarqué.

## L'onglet Profil

- Des observations chiffrées et neutres (« ce zoom sert surtout à ses deux extrémités »), jamais un jugement sur la personne :
  quelques-unes qui disent vraiment quelque chose, pas beaucoup d'anecdotiques.
- Un profil par période, et la comparaison de deux périodes dans la page.
- Les sujets et les contextes dans la page.
- La balise du style d'image chez Canon n'est pas encore vérifiée.

## Corrections issues d'une relecture du code

Une relecture du moteur et des fournisseurs a trouvé le code soigné (toutes les requêtes SQL sont paramétrées, une marche
incomplète n'est jamais rapportée comme complète, le quoting Windows et les chemins longs sont gérés, l'interface C ne lève
rien à travers sa frontière) et a listé les points ci-dessous. Les points 3 et 4 ont été confirmés en lisant le code ; les
autres sont à confirmer avant de corriger.

1. **Erreurs d'écriture SQLite silencieuses** (le plus important). Dans `indexer.cpp` et `catalog.cpp`, presque aucun
   résultat d'écriture n'est vérifié : `begin()` dans `refreshContexts` et avant `markMissing`, `insertFile`, `updateFile` et
   `commit()`, et `error_` n'est jamais lu. Un disque plein ou une base verrouillée termine le passage en « done » avec des
   données manquantes et sans trace. Compter les écritures en échec dans le résultat du passage (`IndexResult`, `RunCounts`)
   et les journaliser.
2. **`addFolder` peut renvoyer un mauvais id.** Après un `INSERT` en échec, `sqlite3_last_insert_rowid()` garde la ligne de
   l'insertion précédente. Vérifier l'erreur avant de le lire, ici et dans `startRun` (et pour l'id de version du catalogue).
3. **Un nom de fichier avec un retour à la ligne peut casser le flux d'ExifTool sous POSIX.** Dans `session.cpp`, les
   arguments partent un par ligne (`payload += a + "\n"`), donc un fichier nommé `x\n-execute42\n` pourrait désynchroniser le
   protocole `-stay_open`. Refuser ces chemins, ou les échapper.
4. **`widen()` échoue en silence sous Windows.** Dans `process_win.cpp`, si `MultiByteToWideChar` échoue, `n` vaut 0 et le
   chemin devient une chaîne vide sans erreur. Pareil pour `wide()` de `scanner.cpp`. Renvoyer une erreur ou un optional.
5. **Une photo de boîtier inconnu passe les filtres de boîtier.** Dans `select()` (`analysis.cpp`), `excludedCameras` et
   `ownedCameras` ne s'appliquent qu'aux lignes dont le boîtier est connu, donc une photo sans boîtier passe « mes boîtiers
   seulement ». Cela contredit l'usage principal des filtres enregistrés (« n'analyser que le matériel possédé ») : à décider
   explicitement, et à dire dans la page.
6. **Les valeurs connues hors des plages sont invisibles.** `histogram()` compte une valeur connue dans `known` mais, si elle
   tombe dans aucune plage, elle n'apparaît nulle part dans `rows` : « 500 photos connues » à côté de plages qui en totalisent
   490. Ajouter une plage explicite « hors plage ».

Mineurs :

- `ChildProcess::read` sous Windows interroge avec `PeekNamedPipe` et `Sleep(2)` : simple, mais consomme un peu de processeur
  pendant les lectures ; un thread bloquant ou `CancelIoEx` serait plus propre.
- `probeAccessible` lance un thread détaché à chaque appel, qui reste bloqué si un lecteur réseau ne répond jamais : un
  plafond sur le nombre de ces threads serait prudent.
- `countFiles` liste chaque dossier une seconde fois avant l'indexation (pour une progression exacte) : sur un NAS en Wi-Fi,
  cela double le coût ; une option pourrait l'éviter.
- `Stmt` est préparé de nouveau à chaque appel : négligeable sur un poste de bureau, à garder en tête pour un import de
  millions de lignes.
- `medianOf` trie une copie ; `std::nth_element` serait linéaire (sans effet visible ici).

## Divers

- Les noms de mois et les nombres suivent la langue du système, pas celle choisie dans le programme. Trois choses à
  distinguer : la langue de l'interface, la locale des nombres et celle des dates et des noms de mois.
