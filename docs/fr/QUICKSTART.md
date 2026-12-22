# Embarquer Sillage dans votre application

([English version](../en/QUICKSTART.md))

**Sillage - Analyse de photothèques** est un moteur qui analyse **des informations sur des photos** : quand elles ont été prises, avec quel boîtier et
quel objectif, à quels réglages, avec quels mots-clés et quelles notes. Vous lui donnez ces informations, vous posez des
questions, il rend des chiffres. Il n'a jamais besoin des images, il n'a ni fenêtre, ni réseau, ni Qt.

Pas besoin de connaître l'application Sillage ni un autre logiciel pour suivre cette page. Chaque exemple est un petit
fichier de [`examples/`](../../examples), compilé et lancé par les tests.

**La licence d'abord.** Le moteur est sous GPL-3.0-only, ou sous licence commerciale pour un logiciel qui ne peut pas
suivre la GPL (un produit vendu ou par abonnement doit une contribution). Ce texte est encore un brouillon : lisez
[LICENSING.fr.md](../../LICENSING.fr.md) avant de bâtir un produit dessus.

## Essayer en cinq minutes

Il faut un compilateur C++17, CMake 3.22 ou plus récent et Git.

```sh
git clone https://github.com/morfredus/Sillage.git
cd Sillage
cmake -S . -B build
cmake --build build
ctest --test-dir build -R example --output-on-failure
```

`ctest -V -R example_01` montre ce qu'affiche un exemple.

## Le mettre dans votre projet

Voici tout le `CMakeLists.txt` nécessaire ([examples/host](../../examples/host) est le projet complet) :

```cmake
set(SILLAGE_BUILD_TESTS OFF CACHE BOOL "")
include(FetchContent)
FetchContent_Declare(sillage GIT_REPOSITORY https://github.com/morfredus/Sillage.git GIT_TAG v0.21.0-beta.1)
FetchContent_MakeAvailable(sillage)

target_link_libraries(mon_appli PRIVATE sillage::api)
```

| Lier | Pour |
|---|---|
| `sillage::api` | analyser des photos que vous décrivez vous-même (le cœur seul) |
| `sillage::sqlite` | lire aussi un catalogue fait par Sillage |
| `sillage::index` | laisser aussi Sillage parcourir des dossiers et lire les photos (il faut [ExifTool](https://exiftool.org)) |
| `sillage_c` | appeler le moteur depuis le C, ou tout langage qui sait appeler du C |

Si votre programme utilise déjà SQLite, ajoutez `set(SILLAGE_SYSTEM_SQLITE ON CACHE BOOL "")` : deux copies de SQLite
dans un même processus se cassent mutuellement leurs verrous de fichiers.

## Votre premier programme

```cpp
#include <iostream>
#include "sillage/engine.h"

int main() {
    sillage::Engine engine;
    engine.loadDatasetJson(R"({"count": 3,
        "dictionaries": {"camera": ["Boîtier A", "Boîtier B"]},
        "columns": {"camera": [0, 0, 1], "iso": [100, 800, null]}})");

    for (const auto& row : engine.count({}, sillage::Dim::Camera).rows)
        std::cout << row.label << ": " << row.count << "\n";
}
```

La vie d'un `Engine` est toujours la même : on le crée, on lui donne un jeu de données (`load` ou `loadDatasetJson`),
on pose autant de questions qu'on veut. Charger de nouveau remplace les données. Il n'y a rien à fermer. Un même moteur
n'est pas fait pour être appelé par deux fils d'exécution à la fois : protégez-le par un mutex, ou prenez-en un par fil.

## Choisir son exemple

| Je veux... | Exemple |
|---|---|
| voir le programme le plus court | [01_hello.cpp](../../examples/01_hello.cpp) |
| transmettre les métadonnées que mon programme a déjà | [02_from_your_data.cpp](../../examples/02_from_your_data.cpp) |
| filtrer, tracer des histogrammes et des tableaux croisés | [03_filters_and_tables.cpp](../../examples/03_filters_and_tables.cpp) |
| décrire des habitudes et leur évolution | [04_profile.cpp](../../examples/04_profile.cpp) |
| relayer des requêtes JSON (page web, autre processus) | [05_json.cpp](../../examples/05_json.cpp) |
| faire des mots-clés des contextes comme « Voyages » | [06_contexts.cpp](../../examples/06_contexts.cpp) |
| lire un catalogue de l'application Sillage | [07_read_catalog.cpp](../../examples/07_read_catalog.cpp) |
| laisser Sillage lire un dossier de photos | [08_index_folder.cpp](../../examples/08_index_folder.cpp) |
| l'appeler depuis le C | [09_c_api.c](../../examples/09_c_api.c) |
| l'appeler depuis Python | [10_python.py](../../examples/10_python.py) |
| ne rien compiler dans mon langage : lancer un processus | [data/requests.jsonl](../../examples/data/requests.jsonl), ci-dessous |

## Sans C++ : la ligne de commande

`sillage-cli` lit une requête JSON par ligne et écrit une réponse par ligne. Tout langage capable de lancer un processus
peut s'en servir.

```sh
sillage-cli serve --stdio --dataset examples/data/photos.json < examples/data/requests.jsonl
```

```json
{"v":1,"id":"3","op":"histogram","dim":"aperture"}
{"v":1,"id":"7","op":"summary","query":{"filters":{"camera":["Fujifilm X100VI"],"year":{"from":2023,"to":2024}}}}
```

Le fichier de requêtes donne un exemple de la plupart des opérations ; [API.md](API.md) les décrit toutes.

## Décrire ses photos en JSON

Un tableau par champ, une case par photo, tous de longueur `count`. Les champs texte contiennent le rang d'un mot dans
`dictionaries`. [data/photos.json](../../examples/data/photos.json) est un petit fichier complet.

Les colonnes courantes sont `taken_at` (`"2024-06-01 08:20:00"`, heure locale sans fuseau), `camera`, `make`, `lens`,
`focal_length`, `aperture`, `iso`, `shutter_speed_s` (en secondes), `rating` et `keywords` (une liste de rangs). Toutes
sont facultatives.

## Trois règles qui évitent les surprises

Une valeur inconnue vaut `null`, jamais `0`. Une statistique ne compte que les photos où l'information est connue, et
dit combien (`known`, `total`) : affichez ce nombre à côté de votre chiffre.

Un filtre sur un champ ne garde que les photos dont la valeur est connue.

Le moteur rend des chiffres et des clés courtes, jamais des phrases. Les mots montrés au lecteur sont les vôtres.

## Aller plus loin

[API.md](API.md) liste toutes les opérations et tous les champs, [INDEXING.md](INDEXING.md) explique la lecture des
dossiers et [INTEGRATION.md](INTEGRATION.md) raconte comment le moteur a été embarqué dans un vrai service. Les schémas
JSON formels ne sont pas encore publiés ; dites-le si vous en avez besoin.

## Racontez-moi

Si vous essayez d'intégrer Sillage dans votre projet, votre retour m'intéresse beaucoup. Rien ne vous engage à
l'utiliser : même une tentative ratée m'apprendrait quelque chose. Écrivez dans les
[Discussions](https://github.com/morfredus/Sillage/discussions).
