# Contribuer à Sillage

Merci de l'intérêt porté au projet. ([English version](CONTRIBUTING.md))

## Avant de commencer

- **Un bug, une idée, une question ?** Ouvrir une [issue](https://github.com/morfredus/Sillage/issues) (bugs, demandes de fonctionnalité, intégrations, nouvelles sources de métadonnées) ou une [discussion](https://github.com/morfredus/Sillage/discussions) (questions, idées).
- **Un changement important ?** En parler d'abord dans une issue, pour que personne ne travaille sur quelque chose qui ne sera pas intégré.
- Les issues et les pull requests peuvent être écrites en anglais ou en français.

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

## Faire un changement

1. Forker le dépôt et créer une branche depuis la branche de développement en cours (`dev/X.Y.Z`, visible dans les branches du dépôt), ou depuis `main` si aucune n'est ouverte.
2. Garder le changement ciblé : un sujet par pull request.
3. Formater les fichiers C++ avec `clang-format -i` (règles dans `.clang-format` : 4 espaces, 100 colonnes ; `.editorconfig` couvre les autres fichiers). Les commentaires sont en anglais, et la compilation reste sans avertissement (`-Wall -Wextra -Wshadow -Wpedantic`, `SILLAGE_WERROR=ON` dans la CI).
4. Ajouter ou mettre à jour un test quand le moteur change : un cas qui échoue sans la correction en est la meilleure preuve.
5. Lancer `ctest` avant d'ouvrir la pull request ; le workflow GitHub compile aussi sous Linux et Windows.
6. Ajouter une ligne sous `## [Unreleased]` dans [CHANGELOG.md](CHANGELOG.md) (Added, Changed ou Fixed). Les numéros de version sont donnés par le mainteneur : ne pas modifier `VERSION`.
7. Mettre à jour la documentation en anglais et en français quand le comportement change. Sans écrire en français, le dire dans la pull request.

## À savoir

- **Fins de ligne.** Tout fichier texte est en LF (`.gitattributes`), sauf `.ps1` et `.bat` qui restent en CRLF. Les fichiers sont en UTF-8 sans BOM.
- **Chemins.** Les chemins sont des chaînes UTF-8 dans le moteur et convertis aux frontières. Tester avec des noms accentués ou inhabituels, sous Windows aussi.
- **Données d'exemple.** Ne jamais joindre à une issue de vraies données de photothèque ni des métadonnées privées. Anonymiser d'abord.
