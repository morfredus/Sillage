# sillage

*Lire dans une autre langue : [English](README.md) · **Français** (ce document).*

[![Version](https://img.shields.io/badge/version-0.10.0--beta.1-blue)](CHANGELOG.md)
![C++](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus)
![Build](https://img.shields.io/badge/CMake-3.21+-064F8C?logo=cmake)
![License](https://img.shields.io/badge/License-GPL--3.0--only%20ou%20commerciale-blue)

**sillage aide un photographe à relire sa propre pratique à partir des données de sa photothèque.**
Il va plus loin que compter des photos : boîtiers et objectifs, focales et réglages, évolution des
habitudes et du matériel au fil des années, ce qui a été développé, rejeté ou noté, et la complétude
réelle des métadonnées.

Il tient en deux parties qui ne se mélangent jamais :

- **le moteur**, en C++17 standard sans Qt, qui porte toutes les règles : lecture des métadonnées et
  des sidecars, fusion des sources, statistiques, filtres, comparaisons, qualité des données ;
- **l'application** (Qt 6 Widgets, Windows et Linux), qui se contente de présenter ce que le moteur
  renvoie.

Le même moteur s'appelle en C++, par l'API C, par messages JSON ou en ligne de commande : un autre
logiciel peut tout embarquer sans réécrire une seule règle.

> **État : moteur, application et paquets (0.10.0-beta.1).** Le moteur lit un jeu de données ou un catalogue, filtre,
> compte, construit des histogrammes, des croisements, des résumés de groupe et un rapport de qualité
> des données, et répond par C++, une interface C, du JSON et la ligne de commande `sillage-cli`. Ses
> résultats sont comparés à la page Photo de morfAnalytics. Il indexe seul des dossiers de photos
> (ExifTool, sidecars de darktable, du XMP générique, de Lightcraft, de DxO PhotoLab et de RawTherapee, fichier de contexte
> de chaque dossier) dans un catalogue que morfPhoto sait lire aussi. L'application (Qt 6 Widgets, anglais
> et français, compilée sur demande) ouvre un catalogue et propose des filtres, des comptages et des
> histogrammes, un tableau croisé en carte de chaleur, le rapport de qualité des données et la comparaison de
> deux groupes, et indexe des dossiers de photos depuis sa fenêtre ; elle a une aide illustrée, une recherche de nouvelle version (désactivée par défaut) et un clic droit « Ajouter à sillage » sur les dossiers ; elle ne calcule rien elle-même. Voir [docs/fr/APP.md](docs/fr/APP.md), [docs/fr/API.md](docs/fr/API.md) et
> [docs/fr/INDEXING.md](docs/fr/INDEXING.md).

## Principes

- **Le photographe reste maître de ses données.** Photos et sidecars ne sont jamais modifiés. Aucune
  télémétrie, aucun cloud.
- **Une seule implémentation de chaque règle.** L'application, la ligne de commande et tout logiciel
  hôte utilisent le même moteur.
- **Léger à embarquer.** Le moteur n'a aucune dépendance, se compile sans Qt et ne prend que les
  données que l'hôte connaît déjà.
- **Honnête sur les données manquantes.** Une valeur est connue, absente ou inexploitable, et les
  statistiques ne traitent jamais les deux dernières comme un zéro.

## Compilation

```bash
cmake --preset linux && cmake --build --preset linux      # ou --preset mingw sous Windows (MSYS2 UCRT64)
ctest --preset linux
```

## Licence

sillage est proposé sous deux licences, au choix de l'utilisateur : **GPL-3.0-only** ou une
**licence commerciale**. Les logiciels et produits gratuits ne doivent rien ; un logiciel vendu, en
achat unique ou par abonnement, prend la licence commerciale. Le détail est dans
[LICENSING.fr.md](LICENSING.fr.md).

## Contribuer

Voir [CONTRIBUTING.fr.md](CONTRIBUTING.fr.md). Signalement de faille : [SECURITY.fr.md](SECURITY.fr.md).
