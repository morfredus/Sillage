# Sillage : à faire

Ce qui est prévu, sans ordre fixe. Version anglaise : [TODO.md](TODO.md).

## Vocabulaire des catalogueurs

Commencé en 0.12.0-beta.1 : le glossaire ([docs/fr/GLOSSARY.md](docs/fr/GLOSSARY.md)) liste chaque libellé avec ce que disent le
manuel français de darktable et les résultats de recherche pour Lightroom et digiKam, et les six mots où les programmes
divergent sont tranchés. Reste : vérifier les libellés de la page Profil et des graphiques face à Capture One et Photo
Mechanic, qui n'ont pas été vérifiés, et dire « boîtier » sur les pages de morfredus.fr.

Les mots du programme devraient être ceux que les photographes connaissent déjà de Lightroom, darktable, digiKam, Capture One
et Photo Mechanic, pas des mots du moteur : « Drapeau », « Note », « Étiquette de couleur », « Mots-clés », « Retouchée »,
« Type de fichier », « Boîtier », « Objectif ». Un passage en revue de chaque libellé (filtres, graphiques, tableaux, page
Profil, aide, traductions françaises) face à ces programmes, et un glossaire dans les docs qui dit quel mot correspond à quel
champ du moteur. Quand les programmes divergent, le mot le plus courant l'emporte ; les mots français suivent l'interface
française des mêmes programmes.

## Filtres enregistrés : ce qui reste

Les filtres enregistrés sont dans le panneau et dans le menu Affichage, et un filtre qui nomme des valeurs que le catalogue
n'a pas le dit (0.12.0-beta.1). Reste à faire :

- Un moyen de garder volontairement un filtre avec sa période (aujourd'hui les deux listes d'années font partie du filtre
  enregistré dès qu'elles sont réglées).
- « Mes boîtiers » n'a pas d'option à part et n'en a pas besoin : un filtre sur une catégorie écarte déjà les photos sans valeur
  connue. Si un jour « mes boîtiers » doit servir à autre chose qu'un filtre (quels boîtiers comptent dans l'onglet Profil),
  la liste appartient aux réglages, remplie en cochant des boîtiers du catalogue.
- Où vivent les filtres est réglé pour l'instant (les réglages du programme, une liste pour tous les catalogues). Ouvert : un
  moyen de les partager entre deux ordinateurs.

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

- D'autres observations chiffrées et neutres seulement si elles disent vraiment quelque chose (cinq existent depuis la
  0.12.0-beta.1 : ouverture, bouts du zoom, saison, week-end, boîtier principal), jamais un jugement sur la personne.
- Deux périodes se comparent dans la page depuis la 0.12.0-beta.1. Reste ouvert : d'autres changements entre périodes seulement
  s'ils disent vraiment quelque chose (vitesse, style d'image, fichiers de la prise de vue), et une période qui n'est pas faite
  d'années entières (une saison, un voyage).
- La balise du style d'image chez Canon n'est pas encore vérifiée.

## Sidecars : collisions et état retouché de DxO

Une photo peut avoir un `.xmp` et un `.dop` côte à côte, et ils peuvent se contredire. Aujourd'hui la fusion prend un champ
chez le fournisseur le mieux classé qui le donne, et elle ne connaît pas la notion de conflit : le perdant se tait.

- **Les collisions entre le `.xmp` et le `.dop`** sont réglées depuis la 0.12.0-beta.1 : le sidecar écrit le plus récemment l'emporte,
  ou le seul programme que la personne croit (Préférences, Indexation). Reste ouvert : compter les désaccords et les montrer dans le
  rapport de qualité au lieu de les trancher sans trace ; il faut que le catalogue garde l'information, donc un changement de
  format à peser.
- **L'état retouché d'un `.dop`** est lu depuis la 0.12.0-beta.1 (`Settings.Overrides` non vide), et une note DxO de 0 ne
  cache plus les étoiles d'un autre sidecar. Reste la règle pour un vrai désaccord (4 étoiles dans l'un, 2 dans l'autre).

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

- Les noms de mois, les jours de la semaine et les nombres suivent maintenant la langue du programme (0.12.0-beta.1). Reste :
  un choix à part du format des nombres, pour qui veut des textes anglais avec des nombres français, si quelqu'un le demande.
