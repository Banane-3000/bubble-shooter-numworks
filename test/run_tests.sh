#!/bin/sh
# Tests sur PC (aucune calculatrice necessaire). Usage : sh test/run_tests.sh
set -e
cd "$(dirname "$0")/.."
echo "== 1. logique du jeu (60 000 tirs, ASan/UBSan) =="
gcc -O1 -fsanitize=address,undefined -Wall -Wextra -o /tmp/bs_logic test/test.c src/game.c && /tmp/bs_logic
echo "== 2. rendu partiel == rendu complet (6 000 images) =="
gcc -O1 -fsanitize=address,undefined -Wall -Wextra -Itest -Isrc -o /tmp/bs_dirty test/dirty.c src/render.c src/game.c && /tmp/bs_dirty
echo "== 3. compilation de main.c contre un eadk.h factice =="
gcc -Wall -Wextra -fsyntax-only -Itest -Isrc src/main.c src/render.c src/game.c && echo OK
