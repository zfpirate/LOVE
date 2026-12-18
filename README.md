# Rose "I Love You" — C++ / raylib

La tête de la rose est composée de répétitions du texte `I Love You`.
Les positions des mots sont calculées sur des surfaces de pétales mathématiques.
Aucun modèle 3D de rose n'est utilisé. La tige est dessinée séparément.

## Prérequis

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

## Commandes

- `SPACE` : pause/reprise de l'ouverture de la rose
- `R` : recommencer l'animation
- `+` / `-` : zoomer / dézoomer, en gardant la plante dans le cadre
- Souris : faire tourner la vue ; molette : zoom
- `ESC` : fermer

## Note

C'est une première version procédurale : les mots sont des textes 2D orientés et
projetés depuis des positions 3D sur les pétales. Ils ne sont pas encore des
lettres extrudées en véritables volumes 3D. Cette méthode permet d'obtenir une
rose formée visuellement par les mots sans modèle de fleur préfabriqué.
