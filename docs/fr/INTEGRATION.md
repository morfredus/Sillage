# Une intégration réussie : Sillage dans morfPhoto et morfAnalytics

Cette page décrit le premier hôte qui embarque le moteur sans l'application : **morfPhoto** (un
service de catalogue photo toujours allumé) indexe et répond par le moteur, et **morfAnalytics** (un
site de statistiques) affiche les réponses. Elle sert de référence à tout hôte qui veut faire de même.
Les chiffres viennent d'une vraie photothèque de 26 253 photos sur un Raspberry Pi de 8 Go.

**Sillage a été pensé pour être embarqué, et cette intégration le prouve.** Le moteur n'a ni Qt, ni
réseau, ni processus à lui : un hôte le lie comme une bibliothèque et obtient l'indexation, les filtres
et les statistiques sans réécrire une seule règle. morfPhoto l'a fait avec une centaine de lignes de
colle (`SillageIndex.cpp`), et l'application de Sillage, la ligne de commande et l'hôte donnent
désormais les mêmes chiffres, parce qu'ils exécutent le même code.

## La forme

```
PhotoHub (client de bureau)  -- déclare les dossiers à suivre -->  morfPhoto (service, toujours actif)
                                                                     |  moteur lié (bibliothèques statiques)
                                                                     |  boucle d'indexation + POST /api/v1/analysis
                                                                     v
                                                  morfAnalytics (page) : envoie des filtres, affiche les réponses
```

- **Le moteur n'est pas un service.** L'hôte garde son processus, son port, son état et sa politique de
  redémarrage. Le moteur est un ensemble de bibliothèques statiques liées à l'hôte : pas de
  sous-processus, pas de sérialisation du catalogue, un seul processus.
- **L'hôte possède la boucle.** Il décide des dossiers à suivre et du moment de repasser ; le moteur
  fait une passe et rend la main. Une passe annulée garde ce qu'elle a lu et ne marque rien comme
  disparu : un redémarrage reprend là où elle s'est arrêtée.
- **Le relais tient en une route.** L'hôte transmet la requête JSON du moteur telle quelle
  (`POST /api/v1/analysis`) et renvoie la réponse telle quelle. Rien n'est réinterprété en chemin.
- **La page ne calcule rien.** Elle envoie des filtres et dessine ce qui revient.

## Ce qui est embarqué, exactement

| Élément | Dans l'hôte | Pas dans l'hôte |
|---|---|---|
| Sources du moteur (`core`, `providers`, `index`, `api`, `third_party`) | copie vendorisée dans l'arbre de l'hôte (`third_party/sillage`), rafraîchie par un script de synchronisation | l'application Qt (`app/`), les tests, l'exécutable `sillage-cli` |
| Bibliothèques liées | `sillage::index`, `sillage::api`, `sillage::sqlite` (et ce qu'elles tirent : cœur, parcours de dossiers, ExifTool, sidecars, contexte, JSON) | aucune n'est une bibliothèque partagée ni un service |
| Compilation | l'hôte ajoute les dossiers du moteur en `EXCLUDE_FROM_ALL` : seul ce qu'il lie est compilé | le `CMakeLists.txt` racine du projet n'est pas inclus, donc les options de l'application et des tests ne s'appliquent jamais |
| SQLite | la copie du système (`SILLAGE_SYSTEM_SQLITE=ON`) | l'amalgame compilé avec le projet (9 Mo, non copié) |
| Code indépendant de la position | activé, pour que le moteur puisse finir dans une bibliothèque de l'hôte | |

Le code de l'hôte qui parle au moteur tient en deux petits morceaux :

- **les bibliothèques d'autres logiciels** (facultatif) : `digikamDb`, `darktableDb` et `lightroomCatalog` dans les mêmes options,
  chacune en lecture seule ; voir [INDEXING.md](INDEXING.md) ;
- **une passe d'indexation** : ouvrir le catalogue en lecture-écriture, `migrate()`, remplir
  `IndexOptions` (racines, fournisseurs, binaire ExifTool, `full`, `trigger`, et les rappels `progress`
  et `cancelled`), appeler `runIndex`. Un état `interrupted` n'est pas une erreur : une source partie ou
  un arrêt demandé laisse la base saine ;
- **un appel d'analyse** : ouvrir le catalogue en lecture seule, `loadDataset`, confier le jeu de
  photos à un `Engine`, puis `Engine::call(json)` rend la réponse JSON. Le jeu de photos n'est rechargé
  que lorsque la révision du catalogue change, et une seule requête à la fois traverse le moteur (un
  mutex côté hôte).

## Pourquoi une bibliothèque et pas un second service

- **Ni second port, ni second statut, ni seconde politique de redémarrage** dans un système où chaque
  service possède déjà les siens.
- **Aucune copie du catalogue en chemin** : le moteur lit le fichier de base de l'hôte.
- **Un seul domaine de panne** : si l'hôte tourne, le moteur tourne.
- **La promesse de l'application reste entière.** L'application Sillage n'annonce rien et ne parle à
  personne d'autre que GitHub, pour la vérification de version. Une intégration par le réseau
  (annoncer l'application sur le réseau local, lire une photothèque à travers une passerelle) a été
  essayée puis abandonnée pour cette raison. Embarquer le moteur n'y touche pas : le moteur n'ouvre
  lui-même aucune connexion, toute exposition réseau revient à l'hôte, qui est déjà un service réseau.

## Garder la copie à jour

L'hôte vendorise le moteur et le reprend avec son script de synchronisation quand le moteur bouge (une
nouvelle opération, un nouveau filtre). La version de la copie est le contenu de son fichier `VERSION`,
que l'hôte peut afficher dans son propre statut. Rien ne lie les deux dépôts à l'exécution.

## Ce que l'hôte doit faire

1. **Lier les bibliothèques.** Embarquer les sources du moteur et compiler les bibliothèques `api`,
   `index` et le fournisseur SQLite avec l'hôte. Lier le SQLite du système (`SILLAGE_SYSTEM_SQLITE`)
   évite deux copies de SQLite dans un même processus.
2. **Lancer la passe d'indexation depuis sa propre boucle**, dans un fil, avec les rappels
   d'annulation et de progression des options d'indexation (voir [INDEXING.md](INDEXING.md)).
   Publier la progression dans l'état de l'hôte ; le temps restant s'estime à partir de la phase de
   comptage.
3. **Transmettre les requêtes d'analyse** au moteur et répondre avec sa réponse.
4. **Signaler aux clients qu'une nouvelle passe vaut la peine** : le catalogue garde le niveau de
   lecture avec lequel il a été construit, et l'hôte indique quand il est inférieur à celui que le
   moteur lit désormais.

## Les règles sur lesquelles les deux côtés se sont accordés

- Une note de 0 veut dire **non noté**, jamais zéro étoile. Une focale, une ouverture, une vitesse ou
  un ISO à 0 ou moins est **inutilisable**, jamais une mesure. La page applique les mêmes règles :
  les deux calculs comptent les mêmes photos.
- Les noms diffèrent selon le producteur (« Nikon D7200 » côté hôte, « D7200 » côté moteur). La page
  fait le rapprochement par suffixe et le signale quand un nom n'a pas de correspondance, au lieu de
  renvoyer zéro photo.
- Le moteur répond avec des chiffres et des étiquettes ; les mots montrés au lecteur appartiennent à
  la page.

## Ce que ça a coûté, et ce que ça a donné

| Mesure | Résultat |
|---|---|
| Lecture complète de 296 photos (ExifTool et sidecars sur un montage réseau) | moteur 31 s, ancien indexeur 38 s |
| Passe sans changement, 2 045 photos | 4,6 s, ancien indexeur 2,8 s |
| Appel d'analyse une fois le catalogue chargé | 2 à 40 ms (premier appel 2,6 s, pour le chargement) |
| Données de la page avant | 4 Mo et environ 4 s par chargement |
| Données de la page maintenant | environ 5 Ko, moins d'une seconde |

La première passe du moteur sur un catalogue écrit par un autre indexeur relit une fois les photos qui
ont des sidecars (1 h 30 à 2 h pour 26 000 photos). Les passes suivantes sont incrémentales.

## Comment cela a été vérifié

Chaque opération a été comparée au calcul qu'elle remplaçait, sur la vraie photothèque, avant de
mettre l'ancien code de côté :

- environ 3 500 cellules de matrice, des comparaisons de groupes, la carte à trois tailles de case,
  17 années de dérive et le tableau des mots-clés : aucun écart ;
- les pages Exploration et Tri et retouche entières, dans les deux modes, avec et sans filtre : même
  texte. Les seuls écarts sont le nombre de focales distinctes (le moteur arrondit au millième de
  millimètre) et un préfixe ajouté quand plusieurs postes sont fusionnés.

Deux défauts trouvés ainsi méritent d'être retenus : une passe complète relisait tous les sidecars
d'une photo inchangée (corrigé dans l'indexeur), et une focale de 0 mm tirait les médianes vers le bas
dans la page (corrigé par la règle « inutilisable » ci-dessus).

## Garder un chemin de retour

L'ancien calcul reste dans la page comme repli (plusieurs postes fusionnés, hôte plus ancien, moteur
qui ne répond pas) et l'ancien indexeur reste sélectionnable dans la configuration de l'hôte.
Sauvegarder le catalogue avant la première passe : le moteur migre le schéma de la base, dans un seul
sens.

## Ce qu'un autre hôte peut reprendre

Les opérations utilisées ici sont listées dans [API.md](API.md) : `histogram`, `matrix`, `summary`,
`compare`, `profile`, `quality`, `places`, `drift`, `timeline`, `overview`, `breakdown` et
`top_focals`, toutes avec les mêmes filtres. Un hôte qui suit les quatre étapes ci-dessus obtient les
mêmes pages et les mêmes chiffres.

## Suivre une montée de version : du moteur jusqu'à PhotoHub

Une intégration se juge aussi à la suite. Voici comment une fonction née dans Sillage est arrivée
jusqu'à l'écran d'un client qui ne lie pas le moteur : effacer les données des dossiers qu'on ne suit
plus, et retrouver les fichiers illisibles.

| Étage | Version | Ce qu'il apporte |
|---|---|---|
| Sillage (moteur) | 0.22.0-test.4 | `Catalog::deleteFolder`, `Catalog::purgeRemovedFolders`, la dimension `unreadable` |
| morfPhoto (hôte) | 0.31.0 | ces fonctions derrière son API HTTP |
| PhotoHub (client) | 0.27.0 | un menu « Dossiers » |

Les deux sont déployés et fonctionnent : morfPhoto sur un Raspberry Pi 4, PhotoHub sous Windows 11.

### Dans morfPhoto : reprendre la copie, puis brancher

1. **Reprendre le moteur** avec `scripts/sync-sillage` (`.sh` ou `.ps1`). La copie passe de
   0.17.0-test.5 à 0.22.0-test.4 ; `cmake/sillage.cmake` et les bibliothèques liées ne changent pas.
2. **Remplacer son propre effacement par celui du moteur.** morfPhoto avait sa requête SQL pour purger
   un dossier. Elle laisse la place à une dizaine de lignes (`eraseSillageFolders`) qui appellent
   `deleteFolder` ou `purgeRemovedFolders`. L'hôte y gagne l'effacement des contextes devenus
   orphelins et le compactage de la base. Il ne garde que le comptage des photos, fait avant.
3. **Ouvrir l'API sans la casser.** `POST /api/v1/purge` accepte un nouveau périmètre, `removed`.
   `GET /api/v1/folders?check_disk=1` ajoute le champ `gone`, et `GET /api/v1/photos/unreadable` est
   une route nouvelle. Un ancien client ne voit aucune différence.
4. **Laisser le niveau de lecture faire son travail.** Il passe à 8 : un catalogue existant se voit
   proposer une relecture complète, une fois, pour repérer les fichiers illisibles.

L'hôte garde ce qui lui appartient : il refuse une purge pendant une passe d'indexation, et il sonde
le disque avec un délai borné. La règle « disparu, et non pas hors d'atteinte » (le dossier parent
répond et n'est pas vide) vit aujourd'hui dans la fenêtre de l'application Sillage, pas dans le
moteur : morfPhoto l'a réécrite, en ignorant en plus les supports déclarés amovibles.

### Dans PhotoHub : uniquement l'API

PhotoHub ne lie pas le moteur et ne touche pas à la base. Son menu « Dossiers » rassemble :

- **Purger les dossiers non surveillés** : il demande les dossiers avec `check_disk=1`, confirme en
  une fois les dossiers retirés, puis un par un les dossiers disparus. Aucune demande de purge ne part
  avant la dernière réponse, donc « Annuler » laisse tout en place ;
- **Fichiers illisibles** : la liste du serveur, traduite en chemins locaux par les mappages déjà en
  place, avec la même fenêtre que les sidecars illisibles (devenue commune aux deux) ;
- **Dossiers retirés**, où l'on peut maintenant effacer les données d'un seul dossier.

Face à un morfPhoto plus ancien, la liste des fichiers illisibles dit qu'il faut le mettre à jour.

### Ce que l'exemple montre

La règle qui efface n'est écrite qu'une fois, dans le moteur. Chaque étage ajoute ce qu'il est seul à
savoir : morfPhoto l'état de son service et de ses disques, PhotoHub les mots et les confirmations.
Et la nouveauté se propage dans un ordre simple : le moteur, puis l'hôte, puis le client.
