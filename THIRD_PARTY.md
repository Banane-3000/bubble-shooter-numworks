# Elements tiers

- **Poppins Bold** (Indian Type Foundry) - licence **SIL Open Font License 1.1**
  https://github.com/itfoundry/poppins - https://openfontlicense.org
  Les glyphes de `src/font_data.h` sont des rasterisations de cette police (tailles 12, 20, 30 et 50 px),
  generees avec Python/Pillow. La police n'est pas redistribuee en tant que fichier de police.
- **NumWorks EADK / nwlink** - SDK officiel des applications externes NumWorks
  https://github.com/numworks/epsilon-sample-app-c - `eadk.h` et `nwlink` sont fournis par la chaine de build
  (non inclus dans ce depot). Le `Makefile` est celui de l'application d'exemple officielle,
  avec la liste des sources adaptee ; conservez-y la licence d'origine si elle en precise une.
- Aucun sprite, son ou texture externe : bulles, canon, icone et interface sont dessines par le code.
