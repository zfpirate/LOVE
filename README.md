# Rose I Love You

Une rose animée dessinée avec les mots « I LOVE YOU », en version native C++ et
en version web. La fleur est construite par calcul, sans modèle 3D préfabriqué.

## Essayer en ligne

La version web est hébergée gratuitement sur GitHub Pages :
[zfpirate.github.io/LOVE](https://zfpirate.github.io/LOVE/).

## Télécharger pour Windows

La dernière version Windows x64 est disponible dans les
[releases GitHub](https://github.com/zfpirate/LOVE/releases/latest).
Décompresse l'archive et lance `RoseILoveYou.exe` ; `raylib.dll` doit rester
dans le même dossier.

## Compiler la version native

- Windows 10/11
- Visual Studio 2022 avec le composant "Développement Desktop en C++"
- CMake
- raylib : la copie incluse dans `raylib-6.2_win64_msvc16` est utilisée automatiquement

Si le dossier raylib inclus n'est pas disponible, installe raylib avec vcpkg :

Dans PowerShell, depuis le dossier où se trouve vcpkg :

```powershell
.\vcpkg install raylib:x64-windows
```

Si vcpkg n'est pas encore installé, suis la documentation officielle :
https://github.com/microsoft/vcpkg

## Compiler

Ouvre PowerShell dans le dossier du projet et exécute :

```powershell
cmake -S . -B build
cmake --build build --config Release
```

Si raylib est installé avec vcpkg plutôt qu'inclus dans le projet, ajoute
`-DCMAKE_TOOLCHAIN_FILE="C:/chemin/vers/vcpkg/scripts/buildsystems/vcpkg.cmake"`
à la commande de configuration.

L'exécutable sera normalement dans :

```text
build/Release/RoseILoveYou.exe
```

### Exécutable Windows autonome

Le téléchargement du site fournit un exécutable x64 qui contient raylib et
le runtime C++. Pour le reconstruire avec Visual Studio 2022 et CMake :

```powershell
cmake -S . -B build-standalone -A x64 -DROSE_STANDALONE=ON -DBUILD_TESTING=OFF
cmake --build build-standalone --config Release
```

Cette configuration récupère les sources de raylib 6.2 à la première compilation.

### Commandes de la version native

- `C` : changer les couleurs entre bleu, vert et vert/bleu
- `T` : changer le style entre progressif, ensemble et par couches
- `SPACE` : pause/reprise de l'ouverture de la rose
- `R` : recommencer l'animation
- `+` / `-` : zoomer / dézoomer, en gardant la plante dans le cadre
- Souris : faire tourner la vue ; molette : zoom
- `ESC` : fermer

## Version web

Le site autonome se trouve dans `docs/` et est publié directement par GitHub
Pages depuis la branche `main`. Il ne nécessite ni compilation ni dépendance
externe.

## Crédits

Les tracés japonais de la version native sont adaptés de KanjiVG par Ulrich
Apel, sous licence [CC BY-SA 3.0](https://creativecommons.org/licenses/by-sa/3.0/).
