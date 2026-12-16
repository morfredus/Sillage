# Licence

([English version](LICENSING.md))

> **Brouillon.** Cette politique n'a pas encore été relue par un juriste et le texte de la licence
> commerciale n'est pas publié. D'ici là, demander avant de s'y appuyer pour un produit vendu.

Les deux licences ci-dessous s'appliquent au **moteur d'analyse** (`core/`, `providers/`, `index/`, `api/` et la ligne de
commande), la partie qu'un autre programme peut inclure. **L'application** (`app/`, la fenêtre) n'est pas proposée sous la
licence commerciale : elle est sous GPL-3.0-only seulement.

Le moteur est proposé sous deux licences, au choix de l'utilisateur :

1. **GPL-3.0-only** : le texte du fichier [LICENSE](LICENSE). Libre d'usage, d'étude, de modification
   et de partage, avec la condition habituelle qu'un logiciel qui inclut Sillage soit lui aussi
   distribué sous GPL.
2. **Une licence commerciale**, pour les logiciels qui ne peuvent pas ou ne veulent pas suivre la GPL.

Les fichiers source portent `SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial`.

## Qui doit quoi

| Votre logiciel | Licence | Contrepartie |
|---|---|---|
| Utilise l'application Sillage telle quelle | GPL | aucune |
| Gratuit et open source, compatible GPL (par exemple sous AGPL) | GPL | aucune |
| Gratuit, sous licence permissive (MIT, Apache 2.0) | licence commerciale, accordée gratuitement | aucune |
| Gratuit mais fermé | licence commerciale, accordée gratuitement sur demande | aucune |
| **Vendu** (achat unique) ou **proposé par abonnement** | licence commerciale | prix unique ou redevance dégressive, voir [COMMERCIAL-LICENSE.fr.md](COMMERCIAL-LICENSE.fr.md) |
| Usage personnel, interne, pédagogique ou de recherche | GPL | aucune |

La contrepartie est due dès que l'utilisateur final doit payer pour accéder à une fonctionnalité qui
inclut le moteur, directement ou par un palier payant. Les cas limites (dons, publicité, édition
gratuite avec option payante, service d'hébergement payant autour d'un logiciel gratuit) se règlent
au cas par cas : demander.

## Appeler le moteur depuis un programme séparé

La GPL s'applique aux logiciels qui incluent Sillage dans leur propre programme (bibliothèque C++,
API C). Un programme qui lance seulement la ligne de commande ou échange du JSON avec un processus
Sillage séparé n'est, selon l'interprétation courante, pas visé par cette condition. La licence
commerciale reste disponible pour qui veut une certitude ou un autre arrangement.

## Contact

Écrire via le profil GitHub [morfredus](https://github.com/morfredus).
