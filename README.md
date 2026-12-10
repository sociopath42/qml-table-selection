# TableView QML + ItemSelectionModel intégré au modèle

> **Branche `sync-in-model`** : variante où la synchronisation est intégrée au modèle
> par héritage. La branche `main` utilise un objet externe (`SelectionRoleBinder`).

Démonstrateur Qt 6 / QML :

- `SelectableTableModel` (C++, hérite de `QAbstractTableModel`) **possède** un
  `QItemSelectionModel` (propriété `selectionModel`) et expose le rôle `checked`,
  `checkedCount` et `Q_INVOKABLE selectAll()` / `clearAll()` / `setAllChecked(bool)`.
- **Une seule source de vérité** : l'état « coché » d'une ligne *est* sa sélection.
  `data(checked)` lit la sélection, `setData(checked)` l'écrit, et chaque `selectionChanged`
  est republié en `dataChanged(checked)` (regroupé en blocs contigus : `selectAll()` = un
  seul signal). Pas de liste de booléens à resynchroniser, et les insertions/suppressions
  de lignes sont suivies automatiquement par `QItemSelectionModel`.
- `PersonModel` hérite de `SelectableTableModel` et ne gère que ses données métier.
- En QML : `TableView { selectionModel: personModel.selectionModel }`.

Clic sur une ligne → sélection basculée → case cochée ; case cochée → ligne sélectionnée ;
`selectAll()` → toutes les lignes cochées et sélectionnées.

![capture](capture.png)

## Comparaison avec `main`

| | `main` (binder externe) | `sync-in-model` (héritage) |
|---|---|---|
| État coché | stocké dans le modèle **et** dans la sélection, synchronisés | uniquement dans la sélection |
| Réutilisation | n'importe quel modèle existant, sans le modifier | le modèle doit hériter de `SelectableTableModel` |
| Plusieurs vues / sélections sur un même modèle | possible (un binder par sélection) | une seule sélection, celle du modèle |
| Reset du modèle | les cases cochées sont conservées (données) | tout est décoché (la sélection est vidée) |
| Code QML | `ItemSelectionModel` + `SelectionRoleBinder` | rien à déclarer |

## Compilation

```bash
cmake -S . -B build && cmake --build build && ./build/tableselectiondemo
```

Testé avec Qt 6.4, 6.8.3 et 6.12.1 (qmllint sans avertissement en 6.8 et 6.12).

## Tests unitaires (GoogleTest)

`tests/tst_selectabletablemodel.cpp` : 26 tests de `SelectableTableModel` (une dérivée de
test qui insère/supprime/réinitialise des lignes, et `PersonModel` en intégration) :
rôle → sélection, sélection → rôle, signaux émis (`dataChanged` regroupés,
`checkedCountChanged`), `selectAll`/`clearAll`, lignes insérées/supprimées, reset.
Chaque test est surveillé par `QAbstractItemModelTester` (Qt Test) : toute violation du
contrat `QAbstractItemModel` fait échouer le test.

```bash
cmake -S . -B build && cmake --build build && ctest --test-dir build --output-on-failure
```

GoogleTest est pris sur le système (`libgtest-dev`) ou, à défaut, téléchargé via `FetchContent`.
Désactiver les tests : `-DBUILD_TESTING=OFF`.
