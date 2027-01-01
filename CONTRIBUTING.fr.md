# Contribuer à Sillage

Merci de l'intérêt porté au projet. ([English version](CONTRIBUTING.md))

## Avant de commencer

- **Un bug, une idée, une question ?** Ouvrir une [issue](https://github.com/morfredus/Sillage/issues) (bugs, demandes de fonctionnalité, intégrations, nouvelles sources de métadonnées) ou une [discussion](https://github.com/morfredus/Sillage/discussions) (questions, idées).
- **Un changement important ?** En parler d'abord dans une issue, pour que personne ne travaille sur quelque chose qui ne sera pas intégré.
- Les issues et les pull requests peuvent être écrites en anglais ou en français.

## Périmètre

Sillage analyse une photothèque et restitue des chiffres. Ce n'est ni une visionneuse ni un logiciel de traitement. La suite prévue est dans [TODO.fr.md](TODO.fr.md), avec la version visée pour chaque nouveauté : avant de commencer l'une d'elles, le dire dans une issue. Le cap actuel est la 1.0.0-rc.1 : à partir de cette version, gel des fonctions, seules les corrections sont intégrées.

## Conditions de contribution

Sillage est proposé sous deux licences (voir [LICENSING.fr.md](LICENSING.fr.md)). Proposer la seconde exige le droit de rélicencier chaque ligne : **les contributions de code et de texte demandent donc un accord de contribution**. Cet accord n'est pas encore rédigé. D'ici là, ouvrir une issue ou une discussion et décrire le changement : les rapports de bug, les idées, les fichiers d'exemple anonymisés et les remarques de relecture sont bienvenus sans lui.

## Récupérer le code et compiler

```bash
cmake --preset linux && cmake --build --preset linux      # ou --preset mingw sous Windows (MSYS2 UCRT64)
ctest --preset linux
```

## Les règles qui structurent le projet

- **Le moteur n'a ni interface ni Qt.** Rien en dehors de `app/` n'inclut un en-tête Qt ; la CI le vérifie.
- **Aucune logique métier dans `app/`.** L'application collecte les paramètres, appelle le moteur et affiche son résultat. Aucune statistique n'y est calculée.
- **Une seule implémentation par règle.** Les interfaces C++, C, JSON et ligne de commande appellent le même code. Une règle écrite deux fois est un défaut.
- **Photos et sidecars ne sont jamais écrits**, sauf si une fonctionnalité le prévoit explicitement et que l'utilisateur le demande.
- **Une donnée manquante n'est pas un zéro.** Une valeur est connue, absente ou inexploitable, et les statistiques n'utilisent que la première.
- **Aucun réseau**, sauf la vérification de nouvelle version sur GitHub. C'est une promesse faite aux utilisateurs.
- **Le format du catalogue change par une nouvelle migration numérotée** (`providers/sqlite/src/schema.cpp`). Une migration existante ne se modifie jamais : un catalogue existant doit se mettre à niveau seul.

## Faire un changement

1. Forker le dépôt et créer une branche depuis la branche de développement en cours (`dev/X.Y.Z`, visible dans les branches du dépôt), ou depuis `main` si aucune n'est ouverte.
2. Garder le changement ciblé : un sujet par pull request.
3. Formater les fichiers C++ avec `clang-format -i` (règles dans `.clang-format` : 4 espaces, 100 colonnes ; `.editorconfig` couvre les autres fichiers). Les commentaires sont en anglais, et la compilation reste sans avertissement (`-Wall -Wextra -Wshadow -Wpedantic`, `SILLAGE_WERROR=ON` dans la CI).
4. Ajouter ou mettre à jour un test quand le moteur change : un cas qui échoue sans la correction en est la meilleure preuve.
5. Lancer `ctest` avant d'ouvrir la pull request ; le workflow GitHub compile aussi sous Linux et Windows.
6. Ajouter une ligne sous `## [Unreleased]` dans [CHANGELOG.md](CHANGELOG.md) (Added, Changed ou Fixed). Les numéros de version sont donnés par le mainteneur : ne pas modifier `VERSION`.
7. Mettre à jour la documentation en anglais et en français quand le comportement change. Sans écrire en français, le dire dans la pull request.

## Ajouter une donnée, un regroupement ou un filtre

Les endroits à parcourir, dans l'ordre du flux :

1. **Lecture** : la balise dans `providers/exiftool/src/exiftool.cpp`, avec son groupe explicite quand le nom change de sens
   d'une marque à l'autre (`Nikon:`, `Sony:`...). Demander de nouvelles balises oblige à augmenter `kReadLevel`
   (`providers/sqlite/include/sillage/catalog.h`), ce qui propose une réindexation : les regrouper.
2. **Catalogue** : `providers/sqlite` (nouvelle migration si le schéma change, puis `load_dataset.cpp`), et
   `providers/json-dataset` pour l'entrée JSON.
3. **Moteur** : `core/include/sillage/dataset.h`, `analysis.h` et `core/src/analysis.cpp`. Les tranches par défaut sont dans
   `buildDefaultRanges` ; les trois vues de la focale (réelle, équivalent 35 mm, après recadrage) partagent les mêmes bornes.
4. **API** : `api/src/dispatch.cpp`. Un nom publié ne change plus : les scripts et les filtres enregistrés en dépendent.
5. **Application** : `app/src/Labels.cpp` (libellé, liste des choix, `filterDims` pour le panneau : un regroupement n'est pas
   automatiquement un filtre) et `app/src/FilterPanel.cpp`.
6. **Textes** : traduction dans `app/i18n/sillage_fr.ts`, aide dans `app/help` (les deux langues), `docs/en` et `docs/fr`
   (API, APP, GLOSSARY).

Les mots suivent [le glossaire](docs/fr/GLOSSARY.md). Ce qui n'a été vérifié que sur certaines marques est écrit comme tel.

## À savoir

- **Fins de ligne.** Tout fichier texte est en LF (`.gitattributes`), sauf `.ps1` et `.bat` qui restent en CRLF. Les fichiers sont en UTF-8 sans BOM.
- **Chemins.** Les chemins sont des chaînes UTF-8 dans le moteur et convertis aux frontières. Tester avec des noms accentués ou inhabituels, sous Windows aussi.
- **Données d'exemple.** Ne jamais joindre à une issue de vraies données de photothèque ni des métadonnées privées. Anonymiser d'abord.

## Fichiers d'essai

Des fichiers originaux sont utiles pour lire les données propres à chaque boîtier (positions AF notamment). Photographier un sujet sans enjeu (un mur, un objet), avec le GPS coupé sur le boîtier, et envoyer le fichier tel que sorti de l'appareil : un logiciel qui le réenregistre peut perdre les données du fabricant. Les numéros de série du boîtier et de l'objectif restent dans le fichier : le savoir avant de le publier.
