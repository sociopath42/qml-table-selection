# TableView QML + ItemSelectionModel synchronisé sur un rôle du modèle

Démonstrateur Qt 6 / QML :

- `PersonModel` (C++, `QAbstractTableModel`) expose un rôle booléen `checked` et les fonctions
  `Q_INVOKABLE selectAll()` / `clearAll()` / `setAllChecked(bool)` (un seul `dataChanged`).
- `ItemSelectionModel` (composant Qt standard) est branché sur `TableView.selectionModel` :
  les délégués reçoivent `selected` (ligne en bleu).
- `SelectionRoleBinder` (petit `QObject` générique, aucune sous-classe du framework) garde
  la sélection et le rôle synchronisés dans les deux sens, en regroupant les lignes en plages.

Clic sur une ligne → sélection basculée → case cochée ; case cochée → ligne sélectionnée ;
`selectAll()` → toutes les lignes cochées et sélectionnées.

![capture](capture.png)

## Compilation

```bash
cmake -S . -B build && cmake --build build && ./build/tableselectiondemo
```

Testé avec Qt 6.4, 6.8.3 et 6.12.1 (qmllint sans avertissement en 6.8 et 6.12).

## Tests unitaires (GoogleTest)

`tests/tst_selectionrolebinder.cpp` : 32 tests de `SelectionRoleBinder`, sans moteur QML
(un modèle de test qui contrôle précisément les signaux, `QStandardItemModel`, et `PersonModel`
en intégration) : synchro initiale, sélection → rôle, rôle → sélection, regroupement en plages,
filtrage des rôles, reset/insertion de lignes, changement ou destruction des objets liés.

```bash
cmake -S . -B build && cmake --build build && ctest --test-dir build --output-on-failure
```

GoogleTest est pris sur le système (`libgtest-dev`) ou, à défaut, téléchargé via `FetchContent`.
Désactiver les tests : `-DBUILD_TESTING=OFF`.
