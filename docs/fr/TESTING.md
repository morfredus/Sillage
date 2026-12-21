# Tests

Chaque test est un exécutable qui renvoie 0 quand toutes ses vérifications tiennent (aucun
framework). `ctest` les lance tous, sous Windows et Linux, sans Qt.

## Les bibliothèques d'autres logiciels

`test_digikam` et `test_darktable_lightroom` lisent de petites bases fabriquées par le test, puis lancent une passe d'indexation
(qui demande ExifTool). Les tables de darktable sont celles d'une vraie bibliothèque ; celles de Lightroom ne viennent pas d'un
vrai catalogue : ce test prouve le lecteur, pas que Lightroom écrit son catalogue ainsi.

## Non-régression contre la page Photo de morfAnalytics

Le moteur doit donner les mêmes chiffres que la page qu'il remplace. `test_characterization` le
vérifie avec des données publiables :

| Fichier | Rôle |
|---|---|
| `tests/characterization/synthetic-dataset.json` | 600 photos inventées (boîtiers, objectifs, mots-clés), avec des valeurs manquantes exprès. Produit par `tools/oracle/make-synthetic.js` avec une graine fixe. |
| `tests/characterization/cases.json` | Les questions : 28 scénarios de filtre, 9 paires d'axes avec 7 mesures, 4 résumés de groupe. |
| `tests/characterization/golden.json` | Les réponses du code d'origine de la page, en chiffres seulement. |
| `tests/characterization/test_characterization.cpp` | Pose les mêmes questions au moteur et compare tout. |

Le test lit `golden.json` et n'exécute jamais de JavaScript : compiler et tester n'exigent pas Node.

### Rafraîchir les résultats attendus

Nécessaire seulement si la page change volontairement, ou si une question est ajoutée à
`cases.json` :

```
node tools/oracle/make-synthetic.js
node tools/oracle/run-oracle.js <chemin de morfAnalytics>/src/pages/PhotoPage.cpp
```

`run-oracle.js` lit le source de la page dans le dépôt indiqué, en extrait les fonctions utiles par
leur nom et les exécute telles quelles sur le jeu synthétique. Le code de la page n'est **pas**
copié dans ce dépôt, seuls les chiffres qu'il a produits y entrent. Une vraie photothèque n'est
jamais utilisée ici : elle contient des positions et des noms de fichiers qui ne doivent pas entrer
dans un dépôt.

### Ce que la comparaison tolère

- **Clés neutres.** La page affiche des libellés français (`retouchée`, `août`, `4 ★`) ; le moteur
  renvoie des clés neutres (`true`, `8`, `4`) et laisse la rédaction à l'interface. L'oracle traduit
  les libellés de la page en clés neutres avant d'écrire `golden.json`.
- **Les nombres** concordent à `1e-9` près en relatif (une médiane ou une moyenne n'est pas
  additionnée dans le même ordre).
- **Les ex aequo d'un classement.** Deux libellés de même effectif arrivent dans un ordre arbitraire
  dans la page (ordre d'apparition). Le test vérifie l'effectif de chaque rang, et que le libellé
  rendu a bien cet effectif. Le moteur départage toujours les ex aequo de la même façon, sur toute
  machine (par valeur).
- **Une note de 0.** Le moteur la lit comme « non noté », donc absente ; la page la compte comme une
  note. C'est la seule différence voulue entre les deux : l'oracle applique la règle du moteur aux
  données qu'il donne à la page (toute note 0 devient manquante), pour que les deux répondent à la
  même question.

### Vérifier que le test peut échouer

Changer un chiffre de `golden.json` (par exemple `"selected":600` en `601`) : le test doit nommer
le scénario et échouer. Relancer ensuite `run-oracle.js` pour restaurer le fichier.
