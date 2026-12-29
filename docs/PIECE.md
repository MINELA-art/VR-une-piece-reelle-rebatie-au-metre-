# La pièce : le fournil de la boulangerie

## La personne servie
Le gérant de la boulangerie Merlo de Mbouda. La copie du fournil lui sert à essayer un réaménagement : rejouer une fournée poste par poste, mesurer la distance que son équipe parcourt entre le pétrin, la table et le four, puis déplacer tables et étagères pour la réduire.

## Le plan coté

Mesures prises au mètre ruban par l'équipe. Plan dessiné à l'échelle 1:25 : `docs/photos/Plan du fournil vue de dessus.jpeg`.

| Cote | Mesure (cm) |
|------|-------------|
| longueur du sol (mur gauche → mur droit) | 498 |
| largeur du sol (mur du fond → mur de la porte) | 400 |
| hauteur du plafond | 300 |
| largeur de la porte | 150 |
| hauteur de la porte | 250 |
| hauteur des deux fenêtres (murs gauche et droit) | 150 |
| hauteur du bas des fenêtres (allège) | 100 |
| largeur des fenêtres | 200  |
| pétrin : longueur × largeur | 110 × 70 |
| four : longueur × largeur | 180 × 120 |
| étagères : longueur × profondeur | 150 × 50 |
| distance pétrin → table | 120 |
| distance table → four | 150 |

Surface au sol : 19,9 m². Les deux fenêtres sont identiques, une sur le mur gauche et une sur le mur droit, centrées sur la largeur de leur mur.

### Repère de la scène

Origine au sol, dans le coin formé par le mur gauche et le mur de la porte. X vers le mur droit, Y vers le haut, Z vers le mur du fond (la scène utilise -Z vers le fond, convention NKXR). Un mètre dans la scène vaut un mètre dans le fournil. Les cotes sont lues par le programme dans `data/piece.txt`.

### Vérification dans la scène

Une règle virtuelle d'un mètre est posée au sol, à 30 cm du mur de la porte et 50 cm du mur gauche, graduée tous les 10 cm. Au lancement, le programme relit chaque cote dans la géométrie construite et affiche l'écart avec la mesure ; la tolérance est de 2 cm.

| Cote | Mesure (cm) | Dans la scène (cm) | Écart (cm) |
|------|-------------|--------------------|------------|
| longueur du sol | 498 | 498,0 | 0,0 |
| largeur du sol | 400 | 400,0 | 0,0 |
| hauteur du plafond | 300 | 300,0 | 0,0 |
| largeur de la porte | 150 | 150,0 | 0,0 |
| hauteur de la porte | 250 | 250,0 | 0,0 |
| hauteur des fenêtres | 150 | 150,0 | 0,0 |
| allège des fenêtres | 100 | 100,0 | 0,0 |
| règle virtuelle | 100 | 100,0 | 0,0 |

Valeurs relues par le programme le 16/12/2026 (journal `[cotes]`, 12 cotes vérifiées dont les deux fenêtres et leur largeur de 200 cm, 0 hors tolérance). La scène est construite depuis `data/piece.txt` : l'écart nul vérifie la construction, pas le relevé au mètre ruban.

## L'aspect des murs

Dans la scène (S5), les murs ont du carrelage blanc jusqu'à 210 cm, en carreaux de 20 × 30 cm, puis de l'enduit gris. Ces trois dimensions sont **estimées** d'après `porte-fermee.jpeg` et `mur-1.jpeg` : elles ne viennent pas du mètre ruban. Une fois mesurées, elles se corrigent dans `data/piece.txt` (`carreau_largeur`, `carreau_hauteur`, `carrelage_hauteur`).

## Les photos

Photos prises par l'équipe dans le fournil, en petit format, dans `docs/photos/`. Les vidéos vont dans la release.

| Photo | Ce qu'elle montre |
|-------|-------------------|
| `Plan du fournil vue de dessus.jpeg` | le plan coté, échelle 1:25 |
| `porte-fermee.jpeg` | la porte |
| `fenetre-1.jpeg` | une fenêtre et le plan de travail |
| `mur-1.jpeg` | un mur |
| `vue-coin-1.jpeg`, `vue-coin-2.jpeg`, `vue-coin-3.jpeg` | les coins de la pièce |
| `four_face1.jpeg`, `Four_cote.jpeg`, `poste-four.jpeg` | le four |
| `petrin-face.jpeg`, `petrin-face1.jpeg`, `petrin-cote.jpeg`, `poste-petrin.jpeg` | le pétrin |
| `poste-table.jpeg` | la table |
| `etagere-face.jpeg`, `etagere-cote.jpeg` | les étagères |
| `1.jpeg` à `18.jpeg` | relevés au mètre ruban et vues du fournil |

## Les éléments de la fournée

| Élément | Rôle dans le sujet |
|---------|--------------------|
| four | fixe |
| pétrin | fixe |
| table | déplaçable |
| étagères | déplaçables |
