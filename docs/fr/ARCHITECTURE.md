# Architecture

([English version](../en/ARCHITECTURE.md))

Cette page énonce la règle qui structure le code. La conception détaillée (modèle de données,
interfaces, opérations) y sera écrite au fil des jalons.

## Origine du moteur

Les règles métier du moteur ne sont pas nouvelles : elles viennent de deux projets existants du même auteur, et
le moteur en est la consolidation en un composant autonome.

- **De morfPhoto** : la lecture des sidecars et la fusion de leurs fournisseurs (darktable, XMP générique,
  Lightcraft, DxO PhotoLab), le rattachement des sidecars aux images, les règles qui décident quel fournisseur
  l'emporte pour chaque champ, et le format de jeu de données colonnaire qu'une application peut fournir.
  morfPhoto est le service qui indexe une photothèque ; son code Qt a été lu, ses règles conservées et
  réécrites en C++ standard sans Qt.
- **De morfAnalytics (page Photo)** : les statistiques elles-mêmes : filtres, comptages, histogrammes,
  croisements, résumés de groupe. Elles vivaient en JavaScript dans la page ; le moteur les calcule en C++.
- **Nouveau dans le moteur** : la valeur à trois états (connue, absente, inexploitable), le rapport de qualité
  des données, les interfaces publiques (C++, C, JSON, ligne de commande) et l'indépendance vis-à-vis de toute
  interface ou application hôte.

morfPhoto et morfAnalytics restent la référence : le moteur est vérifié contre eux (voir
[TESTING.md](TESTING.md) et [SIDECARS.md](SIDECARS.md)), et un résultat qui diffère du leur est un défaut à
expliquer, pas une fonctionnalité. Aucun code n'en est copié : les règles sont reprises, l'implémentation est
réécrite.

## Une règle

**Une seule implémentation de chaque règle métier, plusieurs façons de l'appeler.**

```
        app/ (Qt 6 Widgets)        cli/            logiciel hôte (C++, C, JSON)
                  \                  |                  /
                   +------- api/ (un seul dispatcheur d'opérations) -------+
                                     |
                              providers/ (facultatifs)
                                     |
                                  core/ (C++17, aucune dépendance)
```

- **core/** : le modèle de données et tous les calculs. C++17 standard, sans Qt, sans accès fichier ni réseau.
- **providers/** : d'où viennent les données (un jeu de données fourni par un hôte, des sidecars,
  l'EXIF, une bibliothèque locale). Chacun est facultatif et ne dépend que du core.
- **api/** : l'interface C++ typée, l'API C et les messages JSON, qui appellent tous un seul dispatcheur.
- **cli/** et **app/** : clients de l'api. `app/` est le seul endroit autorisé à utiliser Qt, et il ne calcule rien.

Les dépendances ne vont que vers le bas. La CI compile et teste le moteur sans Qt installé et
échoue si un include Qt apparaît hors de `app/`.

## Sidecars

Le moteur n'est lié à aucun logiciel. Un lecteur de sidecar est un fournisseur qui traduit un format en
champs communs (note, rejet, retouche, sélection, labels couleur, mots-clés, logiciel auteur), et le
moteur fusionne les fournisseurs champ par champ, dans l'ordre choisi par l'utilisateur. Les lecteurs prévus
en premier sont ceux que morfPhoto a déjà, pour que les résultats restent comparables : darktable, XMP
générique (le format de la plupart des catalogues et développeurs RAW), DxO PhotoLab, Lightcraft, et le XMP
embarqué dans le fichier image. Un autre format s'ajoute comme un fournisseur de plus, sans toucher aux
calculs, dès qu'un vrai fichier existe pour le lire. RawTherapee (`.pp3`) et ART (`.arp`) ont été ajoutés après les autres. Rien
dans le moteur ne nomme un logiciel particulier en dehors de son fournisseur.

Les bibliothèques que certains logiciels gardent dans une base (digiKam, darktable, Lightroom Classic) sont aussi des
fournisseurs. Leurs lecteurs sont dans le fournisseur SQLite (`providers/sqlite`) : chacun ouvre la base en lecture seule, la
charge une fois, et donne à la passe d'indexation ce qu'elle dit d'une photo, sous la même forme que la lecture d'un sidecar.
La lecture de la base d'un autre logiciel ne va jamais plus loin.

## Langues

L'application est bilingue (anglais et français) et ouverte à d'autres langues. Le moteur ne renvoie jamais
une phrase à lire : il renvoie des clés neutres (`true`, `8`, `xmp`) et des nombres, et l'interface les
traduit. Les textes vivent dans des fichiers de traduction, un par langue : ajouter une langue revient à
ajouter un fichier, sans toucher au code (catalogues de traduction Qt, `.ts`). Il en va de même pour tout
logiciel hôte : il affiche les clés dans sa propre langue. L'anglais est la langue source des textes.

## État

`core/` porte la valeur à trois états, le `Dataset` colonnaire, la lecture des dates et les calculs (filtre, comptage, histogramme, mesures, matrice croisée, résumé de groupe). `api/` est l'interface publique (`Engine` typé, dispatcheur JSON, interface C) et `cli/` la ligne de commande, cliente du dispatcheur. `providers/json-dataset` lit le dataset JSON de morfPhoto. `providers/sidecars` lit les sidecars des logiciels photo et les fusionne (voir [SIDECARS.md](SIDECARS.md)). `third_party/` contient l'analyseur JSON embarqué. Les autres dossiers sont ajoutés quand leur jalon commence.
