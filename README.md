# Bubble Shooter pour NumWorks

Un Bubble Shooter complet pour les calculatrices **NumWorks** (application externe `.nwa`, écran 320×240), écrit en C avec le SDK EADK : canon orientable, rebonds sur les murs, grille hexagonale, combos, menus animés, sans aucune ressource externe (tout est dessiné par le code).

> *English:* a complete Bubble Shooter for NumWorks calculators (external `.nwa` app, 320×240 screen, C + EADK). Aim with the arrow keys (or 4/6), shoot with OK (or 5), pop groups of 3+ bubbles, drop the ones that lose their link to the ceiling, chain combos. Build instructions below.

![Titre](docs/title.png) ![Jeu](docs/game.png)
![Menu](docs/menu.png) ![Aide](docs/help.png) ![Records](docs/records.png)

## Le jeu

Tire des bulles colorées depuis le canon en bas de l'écran. Quand ta bulle touche d'autres bulles, elle se colle à la grille hexagonale.

- **3 bulles identiques ou plus connectées** : elles éclatent (flash, anneau, particules).
- **Bulles détachées du plafond** : elles tombent et rapportent des points bonus.
- **Rebonds** : la bulle rebondit sur les murs latéraux ; un tracé pointillé et un cercle fantôme montrent où elle va se coller.
- **Passes (bulles argentées)** : un tir qui ne fait rien consomme une passe (colonne de droite). Sans passe, un tir raté fait descendre une **nouvelle rangée**, puis les passes sont remises.
- **Défaite** : une bulle qui franchit la ligne rouge. **Victoire** : plus aucune bulle (niveau suivant, avec davantage de rangées et de couleurs).
- **Combos** : enchaîner des éclatements fait monter un multiplicateur (jusqu'à ×4) ; un tir raté le remet à ×1.

### Modes

| Mode | Couleurs | Rangées au départ | Passes |
|---|---|---|---|
| Facile | 4 | 4 | 6 |
| Normal | 5 | 5 | 5 |
| Difficile | 6 | 6 | 4 |
| Infini | 5 | 4 | 5 (la grille se recharge quand tu la vides, sans fin) |

Chaque niveau ajoute une rangée de départ (8 maximum) ; une couleur supplémentaire à partir du niveau 4 et une passe en moins à partir du niveau 3.

### Score

`10 × bulles éclatées` + bonus pour les gros groupes, `20 × bulles tombées` + bonus, le tout multiplié par le combo.

## Commandes

| Action | Touches |
|---|---|
| Viser à gauche / à droite | ← → ou **4** / **6** |
| Tirer / valider | **OK**, **EXE** ou **5** |
| Menu : monter / descendre | ↑ ↓ |
| Pause / retour | **Back** |

La rotation du canon est continue : lente au début pour viser finement, elle accélère si tu maintiens la flèche (la vitesse repart de zéro au relâchement).

## Compiler

Prérequis : `arm-none-eabi-gcc`, `make`, Node.js (nwlink est téléchargé par `npx`).

Linux / WSL (Ubuntu) :
```
sudo apt update
sudo apt install -y make gcc gcc-arm-none-eabi libnewlib-arm-none-eabi nodejs npm
git clone https://github.com/TON_PSEUDO/bubble-shooter-numworks.git bubble-shooter-numworks
cd bubble-shooter-numworks
make build
```
Le fichier produit est `output/app.nwa` (le nom dépend du Makefile). Pour l'installer :

1. Branche la calculatrice en USB.
2. Ouvre https://my.numworks.com/apps dans **Chrome ou Edge**.
3. Importe le `.nwa`, puis envoie-le vers la calculatrice (« Connecter » → NumWorks Calculator).

`make run` installe directement l'application si la calculatrice est branchée.

## Tests (sur PC)

```
sh test/run_tests.sh
```
1. **Logique** : 60 000 tirs aléatoires sur les 4 modes avec AddressSanitizer/UBSan (aucun crash, aucun vol infini, invariants de grille).
2. **Rendu** : le rendu par zones modifiées est comparé pixel à pixel au rendu complet sur 6 000 images.
3. **Compilation** de `main.c` contre un `eadk.h` factice (`test/eadk.h`, uniquement pour les tests).

`test/snap.c` génère des captures d'écran (fichiers `.ppm`) du rendu directement sur PC.

## Organisation du code

| Fichier | Rôle |
|---|---|
| `src/main.c` | boucle principale, états (titre, modes, records, aide, jeu, pause, fin), entrées, temps réel |
| `src/game.c/.h` | logique : grille hexagonale, tir, collisions, groupes, bulles flottantes, score, combos, niveaux |
| `src/render.c/.h` | rendu logiciel : sprites sphères lissés, texte, menus, canon, animations |
| `src/font_data.h` | glyphes lisses précalculés (Poppins Bold), en flash |
| `src/game_tables.h` | sinus/cosinus des 101 angles de tir (15° à 165°, pas de 1,5°) |

Points techniques :
- Entiers uniquement (virgule fixe 8.8, tables trigonométriques), pas d'allocation dynamique.
- Rendu par **bandes de 16 lignes** composées en RAM (aucun clignotement) ; seules les **zones modifiées** (en hauteur et en largeur) sont recomposées et envoyées à l'écran.
- Vitesse de la bulle et de la visée calculée sur le **temps réel**, indépendante du nombre d'images par seconde.
- Les bulles sont des sphères calculées au lancement (dégradé, lumière rebondie, reflets, bords lissés, ombre portée).

## Limites connues

- Les **records ne sont pas sauvegardés** : ils sont remis à zéro à la fermeture de l'application.
- **Pas de son** (les NumWorks n'ont pas de haut-parleur utilisable par les applications).
- Écrit pour l'écran 320×240 commun aux NumWorks ; le code ne dépend d'aucun modèle précis, mais n'a été testé sur aucune calculatrice réelle par l'auteur du README (à compléter avec tes essais).
- Les performances (fluidité) dépendent du matériel réel ; les tests automatiques tournent sur PC.

## Licence et crédits

Code sous licence MIT (voir `LICENSE`). Police Poppins (SIL OFL 1.1) et SDK NumWorks : voir `THIRD_PARTY.md`.
