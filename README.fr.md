<p align="center"><img src="assets/sillage-logo.svg" alt="Sillage - Analyse de photothèques" width="420"></p>

# Sillage - Analyse de photothèques

*Lire dans une autre langue : [English](README.md) · **Français** (ce document).*

[![Version](https://img.shields.io/badge/version-0.26.0--beta.1-blue)](CHANGELOG.md)
![C++](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus)
![Build](https://img.shields.io/badge/CMake-3.22+-064F8C?logo=cmake)
![License](https://img.shields.io/badge/License-GPL--3.0--only%20ou%20commerciale-blue)

**Sillage aide un photographe à relire sa propre pratique à partir des données de sa photothèque.**
Il va plus loin que compter des photos : boîtiers et objectifs, focales et réglages, évolution des
habitudes et du matériel au fil des années, ce qui a été développé, rejeté ou noté, et la complétude
réelle des métadonnées.

Il tient en deux parties qui ne se mélangent jamais, et **le moteur se prend sans l'application** :

- **le moteur**, en C++17 standard sans Qt et sans aucune interface, qui porte toutes les règles :
  lecture des métadonnées et des sidecars, fusion des sources, statistiques, filtres, comparaisons,
  qualité des données. Il se suffit à lui-même : il se compile, tourne et se teste sans Qt installé ;
- **l'application** (Qt 6 Widgets, Windows et Linux), qui est un client du moteur parmi d'autres (la
  ligne de commande et les logiciels qui l'embarquent sont les autres) : elle se contente de présenter
  ce que le moteur renvoie.

**Le moteur est fait pour être embarqué, quelle que soit l'interface.** Il n'a ni Qt, ni fenêtre, ni
réseau, ni processus à lui : un autre logiciel (un service, un serveur web, un outil de bureau) le lie
comme une bibliothèque et obtient l'indexation, les filtres et les statistiques sans réécrire une règle,
puis affiche les résultats à sa façon. Il s'appelle en C++, par l'API C, par messages JSON ou en ligne de
commande. L'application est une option de la compilation (`SILLAGE_BUILD_APP`, désactivée par défaut) :
`cmake --preset linux` ne construit que le moteur et ses tests. Ce n'est pas une promesse sur le papier : le moteur tourne dans **morfPhoto**, un service de catalogue
photo toujours allumé, qui indexe et répond par lui, et **morfAnalytics** dessine ses pages à partir
des réponses. Voir [docs/fr/INTEGRATION.md](docs/fr/INTEGRATION.md).

<p align="center"><img src="app/help/img/fr/counts.png" alt="La fenêtre principale de Sillage : filtres à gauche, comptage des photos par boîtier à droite" width="820"></p>

## Téléchargement

Les paquets sont sur la [page des releases](https://github.com/morfredus/Sillage/releases) : un installeur ou une archive
portable pour Windows, un `.deb` (x86-64 et ARM64) ou une AppImage pour Linux. Les paquets Linux sont signés ; la
vérification est expliquée dans [docs/fr/PACKAGING.md](docs/fr/PACKAGING.md). L'indexation d'une photothèque a besoin
d'[ExifTool](https://exiftool.org) (fourni dans les paquets Windows, recommandé par le `.deb`). Rien ne quitte l'ordinateur : la seule requête réseau est la recherche de nouvelle
version (activée par défaut, désactivable dans les préférences).

## État

**0.26.0-beta.1, une préversion.**

Ce qui existe aujourd'hui :

- **Le moteur** lit un jeu de données ou un catalogue et répond par C++, une interface C, du JSON et la ligne de
  commande `sillage-cli` : filtres, comptages, histogrammes, tableaux croisés, résumés de groupe et rapport de qualité
  des données. Ses résultats sont comparés à la page Photo de morfAnalytics.
- **L'indexation** : il lit seul des dossiers de photos (ExifTool, sidecars de darktable, XMP générique, Lightcraft, DxO
  PhotoLab, RawTherapee et ART, fichier de contexte de chaque dossier, et sur demande les bibliothèques de digiKam, darktable et Lightroom Classic, en lecture
  seule ; Lightroom pas encore vérifié sur un vrai catalogue) dans un catalogue que morfPhoto sait lire aussi.
- **L'application** (Qt 6 Widgets, anglais et français) ouvre un catalogue et propose des filtres, des comptages, un
  tableau croisé en carte de chaleur (focales réelles ou en équivalent 35 mm), un filtre par focale, des contextes tirés des mots-clés (dans leur onglet), un onglet Matériel qui montre à quoi sert chaque objectif (à quelles focales et dans quels contextes, sans conseiller ; plus les mots-clés sont renseignés, plus il est pertinent), un onglet Mise au point qui montre où le boîtier a visé dans le cadre, le rapport de qualité des données, la comparaison de deux groupes et la liste des fichiers retenus, avec l'ouverture
  de leur emplacement (aussi depuis les barres du profil). Elle indexe
  des dossiers dans un bandeau sous tous les onglets (une barre pour le passage entier, une pour le dossier en cours),
  avec un bouton « Mettre à jour l'index » pour ce qui est nouveau et un bouton « Tout réindexer ». Elle a des menus
  avec raccourcis clavier, une aide illustrée, un clic droit « Ajouter à Sillage » sur les dossiers et la recherche de nouvelle version. Elle ne calcule
  rien elle-même.

**Pour embarquer le moteur**, commencer par [docs/fr/QUICKSTART.md](docs/fr/QUICKSTART.md) et ses exemples.

Voir [docs/fr/APP.md](docs/fr/APP.md), [docs/fr/API.md](docs/fr/API.md), [docs/fr/INDEXING.md](docs/fr/INDEXING.md), [docs/fr/INTEGRATION.md](docs/fr/INTEGRATION.md) (une intégration réussie dans un service) et le [glossaire](docs/fr/GLOSSARY.md).

## Principes

- **Le photographe reste maître de ses données.** Photos et sidecars ne sont jamais modifiés. Aucune
  télémétrie, aucun cloud.
- **Une seule implémentation de chaque règle.** L'application, la ligne de commande et tout logiciel
  hôte utilisent le même moteur.
- **Léger à embarquer.** Le moteur n'a aucune dépendance, se compile sans Qt et ne prend que les
  données que l'hôte connaît déjà.
- **Honnête sur les données manquantes.** Une valeur est connue, manquante ou illisible, et les
  statistiques ne traitent jamais les deux dernières comme un zéro.

## Compilation

```bash
cmake --preset linux && cmake --build --preset linux      # ou --preset mingw sous Windows (MSYS2 UCRT64)
ctest --preset linux
```

## Licence

Le moteur d'analyse est proposé sous deux licences, au choix de l'utilisateur : **GPL-3.0-only** ou une
**licence commerciale**. L'application (la fenêtre) est sous GPL-3.0-only seulement. Les logiciels et produits gratuits ne doivent rien ; un logiciel vendu, en
achat unique ou par abonnement, prend la licence commerciale. Le détail est dans
[LICENSING.fr.md](LICENSING.fr.md).

## Contribuer

Voir [CONTRIBUTING.fr.md](CONTRIBUTING.fr.md). Signalement de faille : [SECURITY.fr.md](SECURITY.fr.md).
