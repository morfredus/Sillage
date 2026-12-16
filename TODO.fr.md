# Sillage : à faire

Ce qui est prévu, sans ordre fixe. Version anglaise : [TODO.md](TODO.md).

## Prochainement, venu du forum (0.14.0-beta.4 et après)

Dans l'ordre annoncé au forum, sans dates :

1. **Marque du boîtier** : faite en 0.14.0-beta.4 (catégorie Marque, filtre Boîtier à deux niveaux). La marque se lit devant le modèle dans
   les tableaux et les graphiques depuis la 0.15.0-beta.1.
2. **Objectifs en double** : les écarts d'écriture (casse, espaces, format des nombres) sont regroupés depuis la 0.14.0-beta.4
   (`lensKey`). Reste : un objectif nommé autrement par le LensID et par le LensModel, ou avec la marque devant. Attendre un vrai `exiftool -G1 -a -s` d'un RAW et
   de son JPEG exporté avant de décider quoi regrouper.
3. **Numéros de série** (boîtier, objectif) comme indice supplémentaire quand ils existent, jamais comme clé obligatoire. Ils
   demandent de relire les balises `SerialNumber` et `LensSerialNumber`. Fait en 0.15.0-beta.1 : les balises sont lues
   (niveau de lecture 2) et deux noms d'objectif qui partagent un numéro de série sont un seul objectif. Reste : le numéro du
   boîtier n'est que gardé (deux boîtiers du même modèle ne sont pas séparés).
4. **Export CSV** : fait en 0.14.0-beta.4 pour les comptages, le tableau croisé, la qualité des données et la comparaison,
   avec le format international ou français dans les préférences. Le profil est une page, pas un tableau : il a son propre
   rapport PDF (même version). Reste : un autre choix de séparateur si quelqu'un le demande.
5. **Nombre de déclenchements**, avec prudence : la valeur est figée dans le fichier au moment de la prise de vue (MakerNotes,
   champ propre à chaque marque, pas écrit par tous les boîtiers, et certains ne comptent que l'obturateur mécanique). Si elle
   vient, elle sera montrée comme « relevée sur la dernière photo connue de chaque boîtier », là où elle existe, jamais comme le
   compteur du boîtier.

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

## Les contextes depuis les mots-clés

Fait depuis la 0.13.0-beta.1 : la dimension `context` suit des règles de mots-clés ordonnées (la première qui correspond
l'emporte, un contexte par photo, casse et accents ignorés, le fichier de contexte du dossier ou les règles en premier selon un
réglage), le moteur et toutes les interfaces donnent la même réponse, le rapport de qualité compte ce que les règles laissent
de côté, et l'écran **Réglages, Contextes depuis les mots-clés** édite les règles (liste déroulante des mots-clés du catalogue
avec recherche, triée par fréquence, une case « seulement les mots-clés qu'aucune règle ne liste », le résultat du moteur affiché
au fil des changements), désormais l'onglet Contextes de la fenêtre des préférences (à onglets par thème depuis la
0.13.0-beta.1). Les règles vivent dans la configuration de l'utilisateur, jamais à côté des photos.

Reste à faire :

- **Des vignettes pour vérifier une règle** : quelques photos du contexte qu'elle donne, en lecture seule, gardées dans un cache
  et jamais à côté des photos ; un RAW utilise son aperçu intégré.
- **Le nom de la nouvelle dimension** : à décider, pour ne pas la confondre avec le contexte de morfPhoto (7 valeurs) tant que
  les deux existent. La compatibilité avec morfPhoto reste à valider ; quelqu'un qui utilise Sillage a peu de chances d'utiliser
  aussi morfPhoto et morfAnalytics, ce n'est donc pas une contrainte de conception.
- **Une hiérarchie** (un contexte parent) seulement si l'usage la justifie : le fichier de règles porte un numéro de version pour cela.
- **Import et export des règles** en fichier JSON : fait en 0.15.0-beta.1 (boutons Importer et Exporter de l'onglet Contextes).
- Regrouper `Street Photography` et `Street` reste la décision de la personne (une règle liste les deux) ; pas de regroupement automatique.

## L'onglet Profil

- D'autres observations chiffrées et neutres seulement si elles disent vraiment quelque chose (cinq existent depuis la
  0.12.0-beta.1 : ouverture, bouts du zoom, saison, week-end, boîtier principal), jamais un jugement sur la personne.
- Deux périodes se comparent dans la page depuis la 0.12.0-beta.1. Reste ouvert : d'autres changements entre périodes seulement
  s'ils disent vraiment quelque chose (vitesse, style d'image, fichiers de la prise de vue), et une période qui n'est pas faite
  d'années entières (une saison, un voyage).
- La balise du style d'image chez Canon n'est pas encore vérifiée.

## Plusieurs pratiques dans une photothèque

Un photographe n'a peut-être pas une pratique mais plusieurs qui cohabitent (une professionnelle et une personnelle, par
exemple), et un profil global les moyenne en un profil qui ne correspond à aucune. Les contextes deviennent un outil de l'onglet
Profil, pas une façon de classer les photos.

- Fait depuis la 0.13.0-beta.1 : les trois niveaux. L'opération `profile_by_context` donne le profil global, un profil par
  contexte et ce qui distingue chaque contexte du reste des prises de vue (les médianes de focale, d'ouverture et d'ISO, le
  boîtier, l'objectif et le mode d'exposition les plus utilisés, la part retouchée), et l'onglet Profil a la case **Comparer
  les contextes** (un tableau, une colonne par contexte, et les changements dessous). Reste : les vitesses et les styles d'image
  dans la comparaison, un contexte comparé à un autre choisi et pas seulement au reste, et une page qui distingue les contextes
  sans le tableau.
- Le moteur ne décide jamais qu'un contexte est « professionnel » ou « personnel » à partir des seuls mots-clés : la personne
  écrit les règles.
- Trois cas se distinguent, pour que les chiffres ne paraissent pas plus précis que les données : les photos explicitement
  contextualisées, les photos sans contexte identifiable (aucun mot-clé, ou aucun qu'une règle liste), et les photos au contexte
  ambigu (mots-clés de plusieurs règles : comptées par le rapport de qualité depuis la 0.13.0-beta.1). Un profil dit sur
  combien de photos il repose et combien sont laissées de côté.
- Une découverte possible : une pratique que la personne ne soupçonnait pas (quelqu'un qui se pense photographe de paysage peut
  trouver une grande pratique de rue dans ses données). Des observations neutres seulement, comme partout dans l'onglet Profil.
- À explorer avant de figer l'architecture de l'onglet Profil.

## Sidecars : collisions et état retouché de DxO

Une photo peut avoir un `.xmp` et un `.dop` côte à côte, et ils peuvent se contredire. Aujourd'hui la fusion prend un champ
chez le fournisseur le mieux classé qui le donne, et elle ne connaît pas la notion de conflit : le perdant se tait.

- **Les collisions entre le `.xmp` et le `.dop`** sont réglées depuis la 0.12.0-beta.1 : le sidecar écrit le plus récemment l'emporte,
  ou le seul programme que la personne croit (Préférences, Indexation). Reste ouvert : compter les désaccords et les montrer dans le
  rapport de qualité au lieu de les trancher sans trace ; il faut que le catalogue garde l'information, donc un changement de
  format à peser.
- **L'état retouché d'un `.dop`** est lu depuis la 0.12.0-beta.1 (`Settings.Overrides` non vide), et une note DxO de 0 ne
  cache plus les étoiles d'un autre sidecar. Reste la règle pour un vrai désaccord (4 étoiles dans l'un, 2 dans l'autre).
- **L'état retouché d'un `.arp` d'ART** reste inconnu, et l'essai du 2026-12-13 dit pourquoi. Le forum d'ART (en français) a répondu
  qu'un `.arp` existe dès que la photo a été ouverte, donc sa présence ne dit rien. Sur une photo raw (ART 1.26.12), le fichier juste
  après l'ouverture, après une compensation d'exposition de +1, puis après son retour à 0 se compare ainsi : ouvert contre modifié
  diffère de 20 clés, dont une est la modification (`Exposure.Compensation`) et 19 sont des valeurs qu'ART calcule lui-même une fois
  l'image traitée (le recadrage, la balance des blancs, le débruitage de chrominance, la courbe de tons calée sur l'histogramme, le mode
  du profil d'objectif) ; modifié contre remis à zéro diffère d'une seule clé. Aucun drapeau, compteur ni version ne marque donc une
  retouche, et une remise à zéro ne laisse aucune trace.
  Décision du 2026-12-13 : « retouchée » reste inconnue pour ART. Une règle « un réglage que la personne ajuste s'écarte de sa valeur
  par défaut » demanderait une table des valeurs par défaut pour chaque version d'ART et des essais avec de nombreuses retouches, et
  elle se tromperait avec le profil par défaut propre à une personne : elle ne vaut pas d'être devinée. À rouvrir seulement si ART
  écrit un jour une marque explicite.
- **Dématricée et retouchée, deux états distincts** (décision du 2026-12-13, venue d'une réponse du forum d'ART : un `.arp`
  existe dès que la photo a été ouverte). *Dématricée* dit qu'un sidecar d'un logiciel de développement existe ; *retouchée* dit que
  la personne a changé des réglages. La première se lit pour tous, la seconde seulement là où l'information existe (DxO, darktable,
  Lightcraft), et reste inconnue pour ART. Dans le profil, « Je développe X % de mes photos » et « Je retouche beaucoup ou peu »
  sont deux chiffres, jamais fondus l'un dans l'autre.
  - Fait dans la 0.14.0-beta.1 : `developedState` (sidecars) donne vrai pour un `.dop` ou un
    `.arp`, faux quand les sidecars lus ne viennent d'aucun logiciel de développement, inconnu sinon ; le champ `developed` du jeu
    de données, la dimension `developed`, la mesure `developed_rate`, la ligne « Dématricée » du profil, le champ de qualité
    `developed`. Rien à réindexer : la valeur se déduit de `library_sidecars` au chargement.
  - **Non vérifié, donc inconnu** : les fichiers de darktable, de RawTherapee (`.pp3`) et de Lightcraft. On ne les compte comme
    « dématricée » qu'après avoir vérifié quand le sidecar naît (à l'ouverture, ou après un premier réglage) ; d'ici là une photo
    qui n'a que ceux-là reste inconnue, ni vraie ni fausse.
  - Reste : l'état dans la comparaison des contextes et dans les changements du profil, et dans le résumé. L'aide, le glossaire,
    les pages API et application et le CHANGELOG le disent depuis la 0.14.0-beta.1 ; les filtres, les comptages et les axes le
    proposent déjà.
  - **Une piste pour l'état retouché d'ART, mise de côté** (suggérée sur le forum d'ART le 2026-12-13) : comparer le `.arp` aux
    profils par défaut livrés avec ART ; une égalité exacte veut dire seulement ouverte, une différence veut dire retouchée. Pas
    faite, pour trois raisons. Un `.arp` n'est jamais identique tel quel à un profil livré : ART calcule lui-même environ 19 clés à
    partir de l'image (recadrage, balance des blancs, débruitage de chrominance, courbe de tons, mode du profil d'objectif), donc la
    comparaison devrait les ignorer, ce qui est une liste à entretenir. Elle demande les profils par défaut de chaque version d'ART,
    et le profil par défaut propre à une personne ne serait dans aucune. Et Sillage ne lit que des sidecars : lire le dossier de
    configuration d'ART le lie à un seul ordinateur et casse sur une photothèque lue depuis un NAS. Un « retouchée » faux est pire
    qu'un inconnu. À rouvrir seulement en option, pour les photos dont le profil de départ est connu, en montrant le nombre de
    photos sur lequel elle repose.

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

## Intégration morfSystem : abandonnée

Pas prévue et à ne pas relancer : la seule connexion réseau de Sillage est la vérification de nouvelle version sur GitHub, et cette
promesse faite aux utilisateurs est tenue. La première étape est gardée pour mémoire sur la branche `dev/morf-integration` (voir le
CHANGELOG).

## Divers

- Les noms de mois, les jours de la semaine et les nombres suivent maintenant la langue du programme (0.12.0-beta.1). Reste :
  un choix à part du format des nombres, pour qui veut des textes anglais avec des nombres français, si quelqu'un le demande.
