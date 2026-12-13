# Sillage : à faire

Ce qui est prévu, sans ordre fixe. Version anglaise : [TODO.md](TODO.md).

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
- Le moteur a l'option `drop_unknown_camera` pour « mes boîtiers seulement » : un filtre de matériel enregistré doit la
  poser, et la page dit si les photos sans boîtier connu sont gardées.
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

## Reste d'une relecture du code

Une relecture du moteur et des fournisseurs a trouvé le code soigné. Ses points principaux (écritures dans le catalogue
échouées sans trace, id de ligne périmé après un `INSERT` en échec, chemin qui ne se convertit pas sous Windows, valeurs
connues hors des plages, photos sans boîtier qui passent « mes boîtiers seulement ») sont corrigés en 0.11.0-beta.3. Un nom
de fichier avec un retour à la ligne était déjà refusé avant d'arriver à ExifTool (`exifPathProblem`). Ce qui reste :

- `ChildProcess::read` sous Windows interroge avec `PeekNamedPipe` et `Sleep(2)` : simple, mais consomme un peu de processeur
  pendant les lectures ; un thread bloquant ou `CancelIoEx` serait plus propre.
- `probeAccessible` lance un thread détaché à chaque appel, qui reste bloqué si un lecteur réseau ne répond jamais : un
  plafond sur le nombre de ces threads serait prudent.
- `countFiles` liste chaque dossier une seconde fois avant l'indexation (pour une progression exacte) : sur un NAS en Wi-Fi,
  cela double le coût ; une option pourrait l'éviter.
- `Stmt` est préparé de nouveau à chaque appel : négligeable sur un poste de bureau, à garder en tête pour un import de
  millions de lignes.
- `medianOf` trie une copie ; `std::nth_element` serait linéaire (sans effet visible ici).

## Mesures de référence

Sillage 0.11.0-beta.2 sur un Lenovo Legion 5 (82JY, 17ACH6H) : AMD Ryzen 7 5800H (8 cœurs, 16 threads), 32 Go de RAM, deux SSD
NVMe (WD Black SN750 SE 1 To et SN770 2 To), Windows 11. Une base pour comparer les points de performance.

- La photothèque : 1 203 dossiers, 62 930 fichiers, dont 26 203 photos.
- Scan : 22 min 52 s.
- Les photos sont sur le disque local C: du Legion, lues directement.
- La même photothèque a pris environ 7 h avec morfPhoto sur un Raspberry Pi 4 : l'indexation tourne sur le Pi et lit les photos
  de C: par le réseau, ce qui s'ajoute au matériel moins performant (les deux durées ne comparent donc pas les programmes à
  conditions égales).
- La réindexation est différentielle et quasi immédiate : moins de 1 min quand un gros dossier est ajouté.
- L'ouverture de Sillage et la lecture du catalogue sont immédiates. Les filtres répondent instantanément.

## Divers

- Les noms de mois et les nombres suivent la langue du système, pas celle choisie dans le programme. Trois choses à
  distinguer : la langue de l'interface, la locale des nombres et celle des dates et des noms de mois.
