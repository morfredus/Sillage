# L'application

`app/` est un programme Qt 6 Widgets, client du moteur. Elle affiche des données et pose des questions ; tout
calcul appartient au moteur. C'est le seul dossier autorisé à inclure Qt, et il ne se compile que sur demande.

## Compilation

```
cmake --preset mingw-app      # Windows, MSYS2 UCRT64
cmake --preset linux-app      # Linux
cmake --build --preset <le même nom>
```

Qt 6.4 ou plus récent, avec Widgets et les outils Linguist. Le moteur et ses tests n'en ont pas besoin.

## Utilisation

Ouvrir un catalogue par Fichier, Ouvrir un catalogue (un fichier écrit par `sillage-cli index` ou par morfPhoto),
en choisir un dans Fichier, Ouvrir un catalogue récent, ou donner son chemin en ligne de commande. Le dernier
catalogue se rouvre au démarrage suivant. Fichier, Nouveau catalogue demande un nom et un emplacement et ouvre la
fenêtre de choix des dossiers sur le nouveau fichier ; un nom qui existe est ouvert, jamais écrasé : un catalogue ne fait que
s'enrichir. Choisir la
dimension de regroupement ; le graphique montre les vingt valeurs les plus fréquentes et une barre pour toutes
les autres. Sous le graphique, la légende donne combien de photos ont l'information, ne l'ont pas, ou portent
une valeur impossible à lire.

## Indexer depuis la fenêtre

Indexation, Ajouter et indexer des dossiers (Ctrl+I) ouvre la fenêtre qui choisit ce qui est lu dans un catalogue, pour
la même passe que `sillage-cli index`. Elle propose le catalogue en cours (ou n'importe quel fichier, créé s'il manque),
liste les dossiers que le catalogue surveille déjà, permet d'en ajouter, et propose les sources de sidecars
(darktable, XMP, DxO PhotoLab, Lightcraft, RawTherapee, ART), les bibliothèques de digiKam, darktable et Lightroom Classic et le programme ExifTool (la fenêtre dit s'il est trouvé).
Les trois bibliothèques se présentent de la même façon : darktable est cherché dans son dossier de configuration (`library.db`), Lightroom Classic dans `Images/Lightroom` (le catalogue `.lrcat` écrit le plus récemment). La ligne de digiKam est trouvée dans la configuration de digiKam (une base SQLite seulement) et reste décochée tant que la personne ne la
coche pas : la base (`digikam4.db`) est alors lue, en lecture seule, comme une source de plus (voir [INDEXING.md](INDEXING.md)) ; le
fichier peut aussi être choisi à la main. Elle ne
lance rien elle-même : Démarrer la ferme et confie la demande au bandeau du bas de la fenêtre principale.

Ce bandeau est sous tous les onglets, donc une passe est toujours en vue quel que soit l'onglet affiché. Il lance la
passe dans son propre fil, si bien que les onglets restent utilisables : la passe liste d'abord les dossiers
(« Comptage des photos... ») pour que son total soit exact dès la première photo, puis deux barres avancent après
chaque photo : le passage entier, avec le compte « X / N photos traitées », et le dossier en cours, qui repart à zéro à
chaque dossier. Arrêter termine la passe après la photo en main ; ce qui a été lu est gardé et rien n'est marqué
disparu. Quand la passe se termine, la fenêtre principale recharge le catalogue et le bandeau donne les photos vues,
nouvelles, mises à jour, disparues et en erreur. Fermer la fenêtre pendant une passe l'arrête d'abord. Une seconde passe
ne peut pas démarrer pendant qu'une autre tourne.

Deux boutons du bandeau (et le menu Indexation) lancent une passe sur les dossiers que le catalogue surveille déjà, avec
les sources de sidecars et le programme ExifTool retenus par la dernière fenêtre, sans en ouvrir aucune :

- Mettre à jour l'index (Ctrl+U) lit seulement ce qui est nouveau ou modifié.
- Tout réindexer (Ctrl+Maj+U) relit toutes les photos, après confirmation.

Une photo compte comme « mise à jour » quand son fichier a changé, ou quand l'un de ses sidecars a changé, ou la liste des
sources de sidecars : la passe relit le sidecar et le dit, donc une retouche faite dans un logiciel de développement se voit
dans le bandeau (« 1 mise à jour »). Préférences, Indexation, « Mettre à jour l'index au démarrage du programme » (décochée
par défaut) lance la même passe en tâche de fond une seconde après l'ouverture de la fenêtre, sur le catalogue ouvert quand il
a des dossiers surveillés : rien ne s'ouvre, rien n'est demandé, le bandeau montre la progression, et les onglets restent
utilisables. La même section choisit quel sidecar compte quand deux d'une photo se contredisent : le plus récemment écrit (par
défaut), ou un programme cru dès qu'il énonce le champ (un catalogueur principal ; la bibliothèque d'un des trois programmes peut l'être). Cela s'applique à la prochaine mise à jour
de l'index.

Sans catalogue ouvert, ou sans dossier surveillé, les deux ouvrent la fenêtre qui choisit les dossiers.

## Graphiques

Les graphiques sont du code QPainter, sans composant graphique propre à tester. `layoutBars` décide de la place
de chaque barre et `paintBars` la dessine sur n'importe quel peintre : un test dessine dans une image et lit ses
pixels. Les couleurs viennent de la palette de la fenêtre. Qt Charts n'est pas utilisé : il n'a pas de carte de
chaleur, dont la matrice croisée a besoin, et une seule couche de dessin garde un seul aspect et une seule façon
de montrer les valeurs manquantes.

## Catalogues : où ils vivent

Un nouveau catalogue est proposé dans un dossier `catalog` à côté du programme quand ce dossier est inscriptible
(installation portable : le programme et ses données voyagent ensemble), sinon dans le dossier de données personnel
du système. L'emplacement se change dans les préférences ; « Par défaut » revient à suivre le programme. Le catalogue
par défaut, `sillage.db`, est celui sur lequel travaille une demande venue de l'extérieur (voir « Menu du clic droit »)
quand aucun n'est ouvert.

## Menus et préférences

- **Fichier** : Nouveau catalogue (Ctrl+N), Ouvrir un catalogue (Ctrl+O), Ouvrir un catalogue récent, Exporter le
  tableau en CSV (Ctrl+E), Exporter le profil en PDF (Ctrl+Maj+E), Afficher le catalogue dans son dossier, Quitter (Ctrl+Q). Le même Quitter est un bouton à icône (sans texte, son info-bulle le
  nomme) en haut à droite de la barre de menus, dans le style des autres programmes de la famille.
- **Indexation** : Mettre à jour l'index (Ctrl+U), Tout réindexer (Ctrl+Maj+U), Ajouter et indexer des dossiers (Ctrl+I),
  Dossiers surveillés.
- **Affichage** : les neuf onglets (Ctrl+1 à Ctrl+9, l'entrée de l'onglet affiché est cochée), Panneau des filtres
  (Ctrl+F, retenu pour le démarrage suivant, absent sur l'onglet de comparaison, qui a ses propres conditions),
  Réinitialiser les filtres (Ctrl+R), Filtres enregistrés (les filtres gardés sous un nom).
- **Réglages** : Préférences (Ctrl+,), et Contextes depuis les mots-clés (la même fenêtre, ouverte sur son onglet Contextes ; un catalogue doit être ouvert).
- **Aide** : Aide (F1), Rechercher des mises à jour, À propos.

Une entrée qui ne peut pas encore agir est grisée : Dossiers surveillés, Afficher le catalogue dans son dossier et
Réinitialiser les filtres et Filtres enregistrés demandent un catalogue ouvert, et les entrées d'Indexation attendent la fin d'une passe en cours.

## La fenêtre des préférences

`PreferencesDialog` est une fenêtre à onglets par thème, dans cet ordre : Langue et apparence (langue, apparence, police),
Indexation (l'emplacement des nouveaux catalogues, la mise à jour de l'index au démarrage, le programme ExifTool, et les sources de la bibliothèque : les lecteurs de sidecars, les bibliothèques des autres programmes et la source qui compte, les mêmes choix que dans la fenêtre d'indexation),
Contextes (les règles de mots-clés), Mises à jour (la recherche de nouvelle version) et Gestionnaire de fichiers (l'entrée du
clic droit, masqué là où elle n'est pas gérée). Chaque choix est un contrôle simple gardé avec OK ; Annuler ne garde rien et
rend la police précédente.

## Matériel

L'onglet **Matériel** (`GearView`) met en page l'opération `gear` du moteur, une ligne par objectif, sous cinq
avertissements fixes : les objectifs seulement, aucun conseil, seulement ce que les photos montrent, un pic sur une focale
fixe ou en butée de zoom n'est pas un choix libre, et plus les mots-clés sont renseignés, plus les contextes ont de sens.
Une ligne en gras dit sur combien de prises de vue les contextes reposent. La fenêtre ne calcule rien.

## Mise au point

L'onglet **Mise au point** (`AfView`) dessine l'opération `af_map` du moteur : un cadre pour les photos horizontales, un pour
les verticales, puis les boîtiers et les modes de zone AF. La fenêtre ne calcule rien. Voir [AF_POINTS.md](AF_POINTS.md).

## Contextes depuis les mots-clés

L'onglet **Contextes** des préférences (`ContextRulesEditor`) édite les règles de mots-clés. Il édite un `ContextRules` (voir
`API.md`) et montre ce que le moteur répond : aucun chiffre n'est calculé dans la fenêtre. **Réglages, Contextes depuis les
mots-clés** ouvre les préférences sur cet onglet.

- La liste de gauche est celle des règles, dans l'ordre (une photo reçoit le contexte de la première règle que l'un de ses
  mots-clés satisfait). Ajouter, Retirer, Monter et Descendre la modifient ; un double clic renomme un contexte.
- Les mots-clés de la règle sélectionnée se choisissent dans une liste déroulante (une fenêtre volante avec une zone de recherche,
  une case « seulement les mots-clés qu'aucune règle ne liste encore » et une case par mot-clé, du plus utilisé au moins utilisé avec
  le nombre de photos). Elle reste ouverte pendant qu'on coche et se ferme quand le pointeur va ailleurs. La liste vient de
  `Engine::keywordUsage`, et chaque ligne dit quel autre contexte a déjà le mot-clé.
- Le panneau de droite montre les contextes trouvés avec leurs photos, les photos sans contexte, les photos aux mots-clés
  qu'aucune règle ne liste et celles qui correspondent à plusieurs règles : `count` sur le contexte et le `keyword_rules` de
  `quality`. La fenêtre essaie les règles en cours d'écriture sur un moteur à elle, donc le catalogue ouvert n'est pas touché avant OK.
- Un choix en haut dit quelle source passe en premier quand un fichier de contexte de dossier (`.morfphoto.json`) et les règles
  donnent chacun un contexte.
- OK de la fenêtre des préférences garde les règles dans les réglages (la clé `contexts/rules`, le texte JSON de
  `contextRulesToJson`) quand elles ont changé, et la fenêtre principale les donne au moteur, puis les filtres et chaque onglet
  sont affichés de nouveau. Un contexte sans nom est refusé avant que rien soit gardé. Les règles sont lues à chaque démarrage : elles valent
  pour chaque catalogue ouvert.

## Nouvelles versions

Activé par défaut, et désactivable dans les préférences : c'est la seule requête que le programme fait, un simple GET qui
ne porte rien sur la personne ni sur les photos. Tant qu'il l'est, il interroge les
releases GitHub du projet une fois par jour, quelques secondes après le démarrage, et ne le dit que si une version
plus récente existe, avec ses notes de version dans la langue du programme. Deux boutons : « Voir la version » (par défaut, la page qui porte
les notes, les sommes de contrôle et les signatures) et « Télécharger pour cet ordinateur », qui ouvre dans le navigateur le
fichier fait pour cette machine (installeur ou archive portable sous Windows, .deb ou AppImage sous Linux, x86-64 ou ARM64) ;
le programme ne télécharge rien lui-même. Le fichier est choisi d'après la façon dont le programme a été installé, et quand on
ne peut pas le dire (une compilation de la personne, une architecture sans ce fichier) seule la page est proposée.
Une seconde case annonce aussi les bêtas et les candidates. Aide, Rechercher des mises à jour interroge tout de suite
et répond toujours. La requête est un simple GET portant le nom et la version du programme, rien sur la personne ni sur
les photos. Le choix de la release et la comparaison des numéros de version vivent dans le moteur (`sillage::updates`),
testés sans réseau.

## Menu du clic droit

Avec la case cochée dans les préférences (décochée, elle retire l'entrée, les deux s'appliquant avec OK), un clic droit sur un dossier propose « Ajouter à Sillage ». Il lance
`sillage --add-folder CHEMIN...` : quand le programme tourne déjà, la demande est transmise à la fenêtre ouverte (une
socket locale, une fenêtre par personne) et le second lancement se termine ; la fenêtre passe devant et ouvre la fenêtre
d'indexation avec les dossiers ajoutés à la liste, prête à démarrer. Sans catalogue ouvert, celui par défaut est créé ou
ouvert. Sous Windows l'entrée est écrite pour l'utilisateur courant (`HKEY_CURRENT_USER\Software\Classes`) dans le menu
d'un dossier et dans celui de son arrière-plan. Sous Linux, un script pour Nautilus et un menu de service pour Dolphin
sont écrits dans les dossiers de l'utilisateur. Retirer l'entrée retire exactement ce qui a été écrit.

## Aide et captures d'écran

L'aide (F1) est une page HTML par langue, `app/help/help_<code>.html`, embarquée dans le programme, avec les captures
de `app/help/img/<code>/`. Une langue sans page montre l'anglaise. Un clic sur une capture l'ouvre en grandeur réelle
dans sa propre fenêtre : la fenêtre d'aide reste petite. Les captures sont faites par le programme lui-même
à partir d'un catalogue inventé : rien d'une vraie photothèque n'y apparaît.

```
python tools/demo-catalog/make-demo-catalog.py demo.db --cli build/cli/sillage-cli
sillage demo.db --help-shots app/help/img
```

Le catalogue inventé contient aussi des recadrages, pour que les parties du profil sur la focale après recadrage aient quelque chose à montrer. La seconde commande est un outil de développement : elle ouvre les fenêtres dans chaque langue, les enregistre et se
termine, avec ses propres réglages pour ne pas toucher ceux de la personne qui la lance. Un test vérifie que chaque
rubrique existe dans chaque page et que chaque image visée par une page existe, dans la langue de cette page.

## Langues

Les textes sources sont en anglais. Une langue est un fichier, `app/i18n/sillage_<code>.ts`, embarqué dans le
programme ; la liste de langues des préférences montre les fichiers trouvés, chacun sous son propre nom (la traduction de « English »
dans le contexte `Languages`). Pour en ajouter une, copier `sillage_fr.ts`, traduire les entrées et recompiler.
Le moteur ne renvoie jamais une phrase, seulement des clés neutres (`true`, `8`, `xmp`), et la fenêtre les
transforme en mots : aucune traduction ne peut changer un résultat.

La langue est enregistrée avec les autres réglages du programme et suit celle du système par défaut. Les noms de mois, les jours de
la semaine et les nombres (séparateur de milliers, virgule décimale, signe pourcent) suivent la langue du programme, pas celle du
système, et changent avec elle sans redémarrage : l'anglais sur un système français donne « Aug » et « 1,240 ».

Les textes de Qt lui-même (le choix d'un dossier, Oui, Non, Annuler, Enregistrer...) utilisent la traduction que Qt fournit
pour la même langue, `qtbase_<code>.qm`. Chaque paquet l'embarque pour chaque langue du programme : à côté du programme
sous Windows (`translations/qt_<code>.qm`, les mêmes textes tels que `windeployqt` les écrit), dans `/usr/share/sillage/translations/` pour le .deb et dans l'AppImage. Une langue sans ce
fichier fonctionne quand même, seuls ces textes restent en anglais. Quelques textes de la fenêtre de fichiers que le
français de Qt n'a pas sont dans `sillage_fr.ts` (contextes `QFileDialog` et `QFileSystemModel`).

## Apparence et version

Préférences, Apparence : suivre le système (par défaut), clair ou sombre. Le choix s'applique tout de suite et est
conservé. Il fonctionne de la même façon sur toutes les plateformes, avec le style Fusion et une palette propre au
programme ; suivre le système redonne l'aspect avec lequel le programme a démarré. Les graphiques se dessinent avec la
palette, donc ils suivent.

Préférences, Police : une famille (la liste écrit chacune dans sa propre police ; seules sont listées celles qui savent
afficher du texte latin) et une taille, appliquées à tout le programme avec `QApplication::setFont` dès qu'on en choisit
une, donc chaque fenêtre, les graphiques et les tableaux suivent sans redémarrage et la fenêtre des préférences sert
elle-même d'aperçu. Annuler, ou fermer la fenêtre, redonne la police d'avant ; OK la garde (`font/family` et `font/size` dans
les préférences). La première entrée, « Police du système », et une taille égale à celle du système sont enregistrées comme
« aucun choix », donc quelqu'un qui n'y touche pas continue de suivre le système. Dans le thème sombre, le programme dessine
lui-même les cases à cocher (`DarkStyle` dans `Theme.cpp`, un `QProxyStyle` au-dessus de Fusion) : Fusion en dessine le bord
comme la couleur de la fenêtre assombrie, ce qui sur une fenêtre sombre est la couleur de la case et faisait disparaître les
cases du panneau de filtres.

La barre de titre montre la version à côté du nom : « Sillage 0.10.0 » pour une version finale, et pour une bêta ou
une candidate aussi le build, « Sillage 0.10.0-beta.5 (build 1a2b3c4d) ». La fenêtre À propos donne toujours le build.
Le build est le hash court du commit dont le programme est issu, lu à la configuration de CMake (`-DSILLAGE_BUILD=...` le
fixe à la main, et une compilation hors d'un dépôt git dit « unknown ») ; `sillage-cli --version` l'affiche aussi.

## Filtres

Le panneau de gauche liste, pour chaque catégorie, les valeurs que contient le catalogue avec le nombre de
photos de chacune. Cocher des valeurs garde les photos qui en ont une dans chaque catégorie cochée ; les deux
listes d'années bornent les années (chacune liste les années que contient le catalogue, et sa première ligne, « toutes », veut dire sans limite). Le panneau ne
sélectionne rien lui-même : il construit un `Filter` du moteur que la fenêtre lui transmet, de sorte que les
comptages, le graphique, le tableau et le nombre de photos sélectionnées de la barre d'état viennent de la même
sélection. Effacer les filtres décoche tout.

Trois catégories, Boîtier, Objectif et Type de fichier, peuvent compter des dizaines de valeurs : chacune commence donc
par une zone de recherche. Taper une partie d'un nom (les majuscules ne comptent pas) réduit la liste, et les valeurs
qui restent se cochent comme d'habitude. Une valeur cochée puis cachée par la recherche reste cochée, et le titre de la
catégorie la compte toujours. Ce qui a été tapé survit à un changement de langue, et Effacer les filtres vide aussi les
zones. Sélectionnée et Rejetée forment une seule catégorie, « Drapeau », avec une case chacune, comme dans les
catalogueurs. Les deux cases sont toujours là, même quand aucune photo du catalogue ne porte encore le drapeau. « État du fichier » a une seule case, elle aussi toujours là, « Fichier illisible » : les fichiers qu'ExifTool n'a pas pu lire du tout
(sa balise `Error`, ou un texte sous une extension de photo), que le catalogue garde avec `exif_ok = 0`. Un simple avertissement
(un JPEG tronqué) ne compte pas. L'onglet Fichiers donne alors leurs chemins. Les catégories que la personne a
ouvertes restent ouvertes quand la liste est reconstruite, après une passe d'indexation par exemple.

La liste en haut du panneau garde les filtres qu'une personne conserve sous un nom (« Mes boîtiers », « Boîtiers prêtés »,
« Mes boîtiers en 2015 et 2018 »). **Enregistrer...** garde le filtre tel qu'il est sous un nom (avec une question avant de
remplacer un filtre du même nom), choisir un nom l'applique, **Renommer...** et **Supprimer** modifient celui qui est choisi.
Un filtre enregistré est le JSON du moteur (`filterToJson` et `filterFromJson`, la même `query` que dans l'[API](API.md)),
gardé dans les réglages du programme, donc le même pour tous les catalogues. Un filtre enregistré est aussi listé dans **Affichage, Filtres enregistrés**, qui l'applique depuis n'importe quel onglet.

Une valeur que le catalogue ouvert ne contient pas (un boîtier vendu dont les photos ont été retirées, une année sans photo) est
laissée de côté à l'application du filtre, et un message la nomme, pour que la personne sache que le filtre n'est pas entier. Le
reste du filtre est appliqué.

« Mes boîtiers » n'a pas besoin d'option à part : un filtre sur une catégorie ne garde que les photos dont la valeur est
connue, donc cocher les boîtiers qu'on possède et enregistrer le filtre écarte déjà les photos des boîtiers prêtés et les
photos sans boîtier dans leurs métadonnées. Quand un boîtier est acheté, le cocher aussi et enregistrer de nouveau sous le même
nom (Enregistrer... demande avant de remplacer l'ancien).

## Fichiers

Les fichiers que gardent les filtres : nom, dossier, date, boîtier et objectif, triables par n'importe quelle colonne. Un double-clic (ou Entrée) ouvre le dossier avec le fichier sélectionné (l'Explorateur sous Windows, le Finder sous macOS, le gestionnaire de fichiers par D-Bus sous Linux, sinon le dossier seul) ; un clic droit copie le chemin. Un fichier absent est signalé, pas ouvert. **Exporter le tableau en CSV** écrit la liste telle qu'affichée.

Un clic sur une barre du profil ouvre l'onglet sur les prises de vue de cette barre (un RAW et son JPEG n'en font qu'une, le RAW est listé), jusqu'à un changement de filtre ou un appui sur « Afficher tous les fichiers filtrés ». Chaque barre porte un test sur une ligne (`Bar::keeps`) qui redit le comptage du moteur ; `test_profileview` vérifie que chaque barre retrouve autant de lignes qu'elle en affiche, donc un changement de comptage dans `analysis.cpp` se répercute aussi là.

Le moteur ne connaît aucun chemin : `loadDataset` remet à l'hôte un chemin par ligne du jeu de données (`LoadResult::paths`), lu dans le catalogue. L'indexation ne change pas et aucun catalogue n'est à relire.

## Tableau croisé

Choisir les lignes, les colonnes et ce que montre chaque case : le nombre de photos, la médiane d'une focale,
d'une ouverture, d'un ISO ou d'une vitesse, la note moyenne, ou la part de photos retouchées, rejetées, sélectionnées
ou avec mots-clés. Les mots-clés et les labels couleur ne peuvent pas servir d'axe, car une photo peut en
porter plusieurs. La couleur d'une case suit sa valeur par rapport à la plus grande du tableau. Une case hachurée
veut dire qu'aucune de ses photos n'a l'information, ce qui n'est pas la même chose que zéro ; la légende donne
combien de photos n'ont pas pu être placées parce qu'une valeur d'axe manquait ou était illisible. Survoler
une case donne ses photos. La carte est du code QPainter comme le graphique en barres : `layoutHeat` place les
cases et `paintHeat` les dessine sur n'importe quel peintre, donc un test vérifie les deux dans une image.

## Profil

La pratique du photographe sur une seule page défilante : rythme (années, mois, jours de la semaine, heures, jours avec une
prise de vue), technique (médianes, focales les plus utilisées, leur concentration, répartitions de l'ouverture, de la
vitesse, des ISO et de la correction), habitudes (mode d'exposition, focale fixe ou zoom, RAW, JPEG ou les deux, style
d'image boîtier par boîtier), matériel avec ses années d'utilisation, et développement. Chaque chiffre vient de
l'opération `profile` du moteur (`ProfileView` ne fait que le disposer en texte et en graphiques à barres), et chaque
répartition dit sur combien de prises de vue elle repose. La page ne qualifie jamais la personne : une courte note le dit,
et le moteur rend des chiffres, pas des adjectifs. « Ce que disent les chiffres » liste jusqu'à cinq observations, chacune
avec le nombre de prises de vue sur lequel elle repose et aucune sur moins de 30 : l'ouverture la plus utilisée, la part des
prises de vue d'un zoom aux deux bouts de sa plage, les trois mois consécutifs les plus chargés, la part de prises de vue le
week-end et le boîtier principal. Ce sont les `observations` de l'opération `profile` (un genre et des chiffres ; la fenêtre
écrit la phrase). Les sujets et les contextes des dossiers ont leurs propres graphiques quand le catalogue en contient.

« Comparer deux périodes » (une case en haut, décochée par défaut) montre la page pour deux plages d'années côte à côte :
les listes contiennent les années du catalogue, la période A commence à l'année la plus ancienne et la période B à la plus
récente, et l'ordre dans lequel les deux années d'une plage sont choisies n'a pas d'importance. Un tableau met côte à côte
les chiffres qui s'y prêtent (prises de vue, médianes, boîtier, objectif et mode d'exposition les plus utilisés, parts
retouchée et rejetée, note moyenne), et dessous les changements que le moteur énonce entre elles (l'opération
`profile_changes`) : une médiane qui diffère, un élément le plus utilisé qui a changé, une part retouchée ou dématricée qui a bougé de
cinq points ou plus, chacun seulement quand les deux périodes reposent sur au moins 30 prises de vue. Les autres filtres du
panneau (boîtier, objectif, drapeau...) s'appliquent aux deux périodes ; la page dessous reste le profil de la sélection du
panneau. Le mode d'exposition, le style d'image et la correction sont lus dans
les balises brutes d'ExifTool gardées dans le catalogue, donc un catalogue indexé avec une version plus ancienne doit être
réindexé en entier pour les remplir. Les fichiers d'une prise de vue (RAW, JPEG ou les deux) se déterminent au chargement
du jeu de données, d'après les noms de chaque dossier.

« Comparer les contextes » (une seconde case sous la première, décochée au départ, active quand le catalogue contient des
contextes) montre l'opération `profile_by_context` : d'abord une phrase avec les trois cas (fichiers avec un contexte, sans
contexte, avec un contexte illisible) et les fichiers qui correspondent à plus d'une règle de mots-clés, puis un tableau avec
une colonne pour toute la sélection et une par contexte (les cinq qui ont le plus de prises de vue ; une note dit combien sont
laissés de côté), et dessous, pour chaque contexte, les changements que le moteur énonce par rapport au reste des prises de
vue. La fenêtre met les chiffres en mots et ne décide rien : elle ne dit jamais ce qu'est un contexte.

## Qualité des données

Une ligne par champ du rapport du moteur (date de capture, boîtier, objectif, focale, ouverture, ISO, vitesse,
latitude, longitude, note, rejetée, retouchée, sélectionnée, dématricée, mots-clés, labels couleur, source des
métadonnées) : combien de photos sélectionnées ont l'information, combien ne l'ont pas et combien portent une
valeur impossible à lire, avec la part connue. Manquante et illisible restent séparées volontairement : une
valeur manquante est une information qu'aucun fichier ne donne (ni la photo, ni un sidecar), une valeur illisible est
là mais son fichier ne se lit pas ou n'est pas conforme, ce qui est un défaut à regarder (elle est écrite en rouge). Le
moteur les nomme `absent` et `unusable`. Sous le tableau, chaque groupe de champs (prise de vue, lieu, développement)
dit combien de photos ont tous leurs champs connus et combien n'en ont aucun. « Développement » est le groupe de ce qu'une personne a fait
ensuite : note, rejet, retouche, sélection, développement, mots-clés, labels couleur et source des métadonnées. « Dématricée »
dit qu'un sidecar d'un logiciel de développement (DxO, ART) existe, « Retouchée » dit que la personne a changé des réglages :
deux faits différents, et « Retouchée » reste inconnue pour ART. « Retouchée » est vrai
dès qu'un sidecar d'un programme connu dit que la photo a été retouchée, et sa part (aussi sur les onglets Comptages et
Comparaison) est calculée sur les photos où elle est connue ; un programme qui ne le dit pas (DxO PhotoLab) la laisse inconnue
plutôt que fausse. L'onglet suit les filtres du panneau de gauche.

## Comparaison

Deux groupes, chacun avec ses propres conditions, résumés côte à côte. Le panneau de gauche est caché sur cet
onglet, parce que chaque groupe a le sien : les filtres des autres onglets ne s'appliquent pas ici. Les deux
résumés viennent du même calcul du moteur, donc une différence est une différence entre les photos. Une mesure
qu'aucune photo d'un groupe n'a se lit « aucune donnée » et n'est jamais écrite zéro ; l'infobulle d'une valeur
dit sur combien de photos du groupe elle repose.
