# Contribuer

## Les branches

| Branche | Rôle | Qui y pousse |
|---|---|---|
| `main` | Version stable, toujours compilable et testée | Personne directement : seulement par **pull request validée** |
| `developpement` | Travail commun en cours | Tous les membres du groupe |
| `<nom>/<sujet>` (facultatif) | Un travail plus long, par exemple `ia/solveur-python` | Son auteur |

**Le circuit :**

1. Partir de `developpement` à jour : `git switch developpement` puis `git pull`.
2. Travailler, avec des commits courts et clairs (voir plus bas). Pour un travail long, créer sa branche
   (`git switch -c ia/solveur-python`) et la fusionner ensuite dans `developpement`.
3. Pousser : `git push origin developpement` (ou sa branche).
4. Sur GitHub, ouvrir une **pull request de `developpement` vers `main`**, en expliquant ce qui change et comment
   c'est testé.
5. La pull request est **relue et validée par les mainteneurs** (fichier `.github/CODEOWNERS`) avant d'être fusionnée
   dans `main`. Les remarques se traitent par de nouveaux commits sur la même branche.

## Avant d'ouvrir une pull request

- [ ] Le projet compile **sans avertissement** (ils font échouer la construction de la logique).
- [ ] Tous les tests passent : `ctest --preset windows` (jeu complet) ou `ctest --preset logique` (logique seule).
- [ ] Le nouveau code a ses tests (doctest pour la logique, Qt Test pour l'application).
- [ ] Un nouveau texte affiché est traduit : `cmake --build --preset windows --target update_translations`, puis
      l'anglais dans `frontend/traductions/rasende_roboter_en.ts`.
- [ ] Aucun fichier de construction, d'éditeur ou d'archive n'est ajouté (`build/`, `.vscode/`, `*.zip` : voir
      `.gitignore`).

L'intégration continue (GitHub Actions) compile et teste la logique sous Linux sur chaque pull request.

## Les messages de commit

Une ligne de titre courte, au présent, qui dit ce que fait le commit ; puis, si utile, un paragraphe qui dit
**pourquoi**. Un commit fait une seule chose.

```
ia : solveur Python en recherche en largeur

Première version, sans heuristique : trouve la solution optimale des positions
de conformité jusqu'à 8 coups. Le protocole JSON suit ia/README.md.
```

## Conventions de code

- **Langue** : noms, commentaires et documents en français ; l'interface est traduite en anglais par Qt.
- **C++20**, sans dépendance pour la logique. La logique reste **pure** : pas d'entrée-sortie, pas d'horloge lue.
- **Aucune règle du jeu dans l'application** : elle passe par `PortJeu` ; l'IA passe par `PortSolveur`.
- **Les commentaires disent pourquoi**, pas ce que le code fait déjà lisiblement.
- **Les décisions** de conception se notent avec leur raison : `docs/logique/brainstorming.md` pour la logique,
  `docs/frontend/decisions-frontend.md` pour l'application.

## Pour le propriétaire du dépôt : protéger `main`

La règle « personne ne pousse directement sur `main` » se règle sur GitHub, par un administrateur du dépôt :
**Settings → Branches → Add branch ruleset** (ou *Add rule*) pour la branche `main` :

- *Require a pull request before merging*, avec *Require approvals* (1) et *Require review from Code Owners* ;
- *Require status checks to pass* : le contrôle « Logique (g++, Linux) » ;
- *Block force pushes* et *Restrict deletions*.
