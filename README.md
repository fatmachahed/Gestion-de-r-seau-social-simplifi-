# SNS - Social Network Simplifié

## Description
Ce projet est un **système de gestion de réseau social simplifié** (SNS) en C.  
Il permet de gérer des **utilisateurs**, des **publications**, et les **relations entre amis**.  
L'interface graphique est réalisée avec **GTK** (`sns_gui.c`).  

Le projet utilise des fichiers pour stocker les données :
- `utilisateurs.bin` : stockage des utilisateurs  
- `publications.txt` : stockage des publications  
- `relations.txt` : stockage des relations entre amis  

Les structures et définitions principales se trouvent dans le fichier `sns.h`.

---

## Structure des fichiers

- `main.c` : contient les fonctions et procédures principales, y compris :
  - Gestion des fichiers `.txt` et `.bin`
  - Ajout et suppression des entités manipulées (listes chaînées, arbre, pile)  
- `sns_gui.c` : code de l’interface graphique avec GTK  
- `sns.h` : structures et définitions principales  
- `runner.bat` : script pour compiler et exécuter facilement le programme  

---

## Prérequis

- Compiler avec `gcc` ou un IDE compatible C  
- GTK 4 installé sur votre machine  
- Windows ou Linux compatible (adaptation du runner si Linux)  

---

## Compilation (exemple)

Depuis le terminal dans le dossier du projet :

```bash
gcc main.c sns_gui.c -o sns `pkg-config --cflags --libs gtk4`
