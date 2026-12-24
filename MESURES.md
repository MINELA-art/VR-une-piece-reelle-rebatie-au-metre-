# Mesures

Chaque chiffre avec sa machine, sa méthode et sa date. Aucune mesure inventée ou empruntée.

## Machines

| Membre | Machine | CPU | GPU | RAM | OS | Pilote |
|---|---|---|---|---|---|---|
| Ornela | ordinateur portable | Intel Core i7-9750H 2,60 GHz | NVIDIA GeForce GTX 1650 (+ Intel UHD 630) | 16 Go | Windows 11 Pro | NVIDIA 30.0.14.7212 |
| William | Dell Latitude 5580 | Intel Core i7-7820HQ 2,90 GHz | NVIDIA GeForce 940MX | 16 Go | Windows 10 Pro 10.0.19045 | |

## Temps d'image (semaine 1)

Mesuré par le programme (`src/piece/TempsImage`) : moyenne, minimum et maximum sur 1000 images après 100 images de chauffe, écrits dans la console et dans `mesures/temps_image.txt`.

| Membre | Machine | Méthode | Date | Temps d'image moyen |
|--------|---------|---------|------|---------------------|
| Ornela | i7-9750H / GTX 1650, Vulkan | programme, 1000 images après 100 de chauffe, synchronisation verticale active | 16/12/2026 | 16,108 ms (min 14,843, max 17,097) |
| William | i7-7820HQ / GeForce 940MX, Release | programme, 1000 images après 100 de chauffe, synchronisation verticale active | 17/12/2026 | 15,581 ms (min 7,512, max 22,361) |

Le temps d'image d'Ornela inclut l'attente de la synchronisation verticale (écran à 60 Hz) : il mesure la cadence, pas le coût du calcul.

## Lisibilité du panneau (S3)

Hauteur des lettres du panneau à l'écran (œil gauche, fenêtre 1600 × 800, moitié par œil), écrite par le programme au lancement, lancé sur la machine d'Ornela avec l'outil d'IA (`[panneau] lettres de ... px`). Tête figée par `NK_XR_SIM_POSE` face au panneau (lettres de 6,5 cm).

| Date | Membre | Machine | Distance au panneau | Hauteur des lettres |
|---|---|---|---|---|
| 16/12/2026 | Ornela | i7-9750H / GTX 1650, Vulkan | 1,02 m | 37,5 px |
| 16/12/2026 | Ornela | i7-9750H / GTX 1650, Vulkan | 2,00 m | 18,6 px |
| 16/12/2026 | Ornela | i7-9750H / GTX 1650, Vulkan | 3,49 m | 10,6 px |

## Prédiction de pose : active / inactive

| Date | Membre | Machine | Prédiction | Méthode | Résultat |
|---|---|---|---|---|---|

## Coût de la stéréo (S4)

Mesuré le 21/12/2026 sur la machine d'Ornela, lancé avec l'outil d'IA. « Dessin CPU » : le temps des appels à Rendu et à Panneau pour une image (NkChrono, `src/piece/TempsImage`). « Total » : toute l'image, présentation comprise.

| Date | Membre | Machine | Mesure | Mono (ms) | Stéréo (ms) | Méthode |
|---|---|---|---|---|---|---|
| 21/12/2026 | Ornela | i7-9750H / GTX 1650, OpenGL | dessin CPU | 0,0772 | 0,1315 (× 1,70) | protocole S4 ci-dessous, `--optim 0` |
| 21/12/2026 | Ornela | i7-9750H / GTX 1650, OpenGL | total | 2,2159 | 2,2043 | idem |
| 21/12/2026 | Ornela | i7-9750H / GTX 1650, OpenGL | lignes dessinées par image | 213 | 240 | idem |

**Protocole S4.** Construction Release, synchronisation verticale coupée, fenêtre 1600 × 800 demandée (1598 × 792 obtenue), tête figée près de la porte, face au fond. Chaque lancement donne la médiane de 1000 images après 100 de chauffe ; 3 lancements par configuration, en alternance ; le chiffre retenu est la médiane des 3. Les 3 lancements sont dans `mesures/stereo_mono.txt`, `mesures/stereo_stereo.txt` et `mesures/optim_apres.txt`. Pour refaire une mesure (PowerShell) :

```
$env:NK_XR_SIM_POSE="0,-15,2.49,1.70,-0.30"; $env:NK_GFX_BACKEND="opengl"
Build\Bin\Release-Windows\Piece\Piece.exe --images 1101 --vsync 0 --discret 1 --yeux 2 --optim 0 --mesure mesures/essai.txt
```

**Lecture.**
- La deuxième vue coûte 0,054 ms de calcul par image. Elle ne double pas le dessin : la vue unique couvre toute la fenêtre, avec un champ horizontal plus large qu'un œil, donc 213 lignes contre 120 par œil.
- Le total ne montre pas ce coût : environ 2 ms partent dans la présentation, dont les variations sont plus grandes que 0,054 ms.

**Essais écartés.** Avec Vulkan (l'API par défaut) et la synchronisation coupée, le seul lancement essayé a perdu la carte graphique (`VK_ERROR_DEVICE_LOST`) ; avec la synchronisation, aucun problème. Avec DirectX 11, l'écran a bridé la plupart des lancements à 16 ms, et le temps CPU devenait instable. D'où OpenGL pour cette mesure.

## Optimisation avant / après (S4)

Chaque sommet est projeté une fois par œil, au lieu d'une fois par arête, et ce qui sort du champ est écarté sans découpe (DECISIONS.md, S4). Stéréo, même programme, `--optim 0` puis `--optim 1`, même protocole S4, machine d'Ornela (i7-9750H / GTX 1650, OpenGL).

| Date | Membre | Mesure | Avant (ms) | Après (ms) | Écart |
|---|---|---|---|---|---|
| 21/12/2026 | Ornela | dessin CPU, lignes | 0,1077 | 0,0480 | − 55 % |
| 21/12/2026 | Ornela | dessin CPU, tout (lignes + panneau) | 0,1315 | 0,0722 | − 45 % |
| 21/12/2026 | Ornela | total de l'image | 2,2043 | 2,2408 | pas de gain visible |

240 lignes par image avant et après ; à une autre pose figée, les captures des deux versions sont identiques au pixel près. Le gain est réel sur le calcul, mais petit devant les 2 ms de présentation : la cadence ne change pas.

## S4 sur la machine de William

Dell Latitude 5580 (i7-7820HQ / GeForce 940MX), OpenGL, construction Release, même protocole S4 que ci-dessus : tête figée, synchronisation verticale coupée, 3 lancements par configuration, en alternance ; le chiffre retenu est la médiane des 3. Les lancements sont dans les fichiers `mesures/s4_23P100_*.txt`.

### Coût de la stéréo

| Date | Membre | Mesure | Mono (ms) | Stéréo (ms) | Méthode |
|---|---|---|---|---|---|
|  24/12/2026 | William | dessin CPU |0,8221  |  1,3487 (× 1,64)| `--yeux 1` puis `2`, `--optim 0` |
| 24/12/2026 | William | total | 8,2797 | 8,0685 | idem |

### Le trajet au sol, avant / après

Le même trajet fabriqué (`--essai-trajet 1`), en stéréo : avant, un segment par image enregistrée (`--trace brut`) ; après, la ligne des points gardés (`--trace lisse`).

| Date | Membre | Mesure | Avant : brut | Après : lissé |
|---|---|---|---|---|
| 24/12/2026 | William | dessin CPU, lignes (ms) | 6,3148 | 0,8195 |
| 24/12/2026 | William | total de l'image (ms) | 12,7218 | 7,9179 |
| 24/12/2026 | William | lignes dessinées par image | 3249 |  373 |
|  24/12/2026| William | longueur du trajet (m), pour 14,46 m vrais | 19,18 | 14,39 |

## Précision de la pièce (cotes réelles / cotes dans la scène)

Voir docs/PIECE.md.

