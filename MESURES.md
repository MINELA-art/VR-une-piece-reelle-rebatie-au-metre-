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

Mesuré par le programme (`src/piece/Tete.cpp`, option `--prediction 0|1`). À chaque image, la pose qui sert à dessiner est comparée à la pose que le simulateur NKXR donne pour l'instant où cette image s'affiche : centre de la tête (mm) et direction du regard (degrés). Avec la prédiction, la pose est demandée pour cet instant ; sans, pour l'instant d'affichage de l'image d'avant. Le résultat est écrit dans `logs/app.log` (ligne `[tete] ecart de pose`) ; l'écart moyen porte sur les images où il n'est pas nul.

- **Effet :** tête tournée à la main avec la souris pendant 1200 images, synchronisation verticale active ; le mouvement n'est donc pas le même d'un lancement à l'autre. L'angle est calculé (acos) sur des vecteurs en simple précision : deux regards identiques donnent jusqu'à environ 0,04° de bruit, et un écart plus petit ne veut rien dire.
- **Coût :** protocole S4 (tête figée par `NK_XR_SIM_POSE`, OpenGL, synchronisation coupée, médiane de 1000 images après 100 de chauffe, 3 lancements par cas en alternance, médiane des 3). Les lancements sont dans `mesures/s2_23P100_prediction1.txt` et `mesures/s2_23P100_prediction0.txt`. Dans les deux cas, l'étape « tête » comprend aussi la pose demandée en plus pour la mesure de l'écart.

| Date | Membre | Machine | Prédiction | Méthode | Résultat |
|---|---|---|---|---|---|
| 24/12/2026 | William | Dell Latitude 5580 (i7-7820HQ / GeForce 940MX) | inactive | effet : tête tournée à la souris, 1200 images (tête en mouvement sur 957) | regard : 2,282° de retard en moyenne, 12,423° au plus ; position : 0,00 mm (la souris tourne la tête sans la déplacer) |
| 24/12/2026 | William | Dell Latitude 5580 (i7-7820HQ / GeForce 940MX) | active | effet : même méthode (tête en mouvement sur 639) | regard : 0,018° en moyenne, 0,047° au plus, soit le bruit du calcul : aucun écart mesurable ; position : 0,00 mm |
| 24/12/2026 | William | Dell Latitude 5580 (i7-7820HQ / GeForce 940MX), OpenGL | active | coût : tête figée, protocole S4 | total 8,0870 ms (3 lancements : 8,08 à 8,35) ; dessin CPU 0,7686 ms ; tête 0,1390 ms ; 240 lignes |
| 24/12/2026 | William | Dell Latitude 5580 (i7-7820HQ / GeForce 940MX), OpenGL | inactive | coût : idem | total 8,0237 ms (3 lancements : 7,60 à 8,48) ; dessin CPU 0,7668 ms ; tête 0,1396 ms ; 240 lignes |

**Lecture.** Sans prédiction, l'image montre la pièce là où la tête regardait une image plus tôt : 2,3° de retard en moyenne, plus de 12° quand la tête tourne vite. Avec la prédiction, ce retard disparaît. La prédiction ne coûte rien de visible : l'écart entre les deux cas (0,06 ms sur le total) est plus petit que la variation d'un lancement à l'autre.

## Coût de la stéréo (S4)

Mesuré le 21/12/2026 sur la machine d'Ornela, lancé avec l'outil d'IA. « Dessin CPU » : le temps des appels à Rendu et à Panneau pour une image (NkChrono, `src/piece/TempsImage`). « Total » : toute l'image, présentation comprise.

| Date | Membre | Machine | Mesure | Mono (ms) | Stéréo (ms) | Méthode |
|---|---|---|---|---|---|---|
| 21/12/2026 | Ornela | i7-9750H / GTX 1650, OpenGL | dessin CPU | 0,0772 | 0,1315 (× 1,70) | protocole S4 ci-dessous, `--optim 0` |
| 21/12/2026 | Ornela | i7-9750H / GTX 1650, OpenGL | total | 2,2159 | 2,2043 | idem |
| 21/12/2026 | Ornela | i7-9750H / GTX 1650, OpenGL | lignes dessinées par image | 213 | 240 | idem |
| 26/12/2026 | Ornela | i7-9750H / GTX 1650, OpenGL, sur batterie | dessin CPU | 0,1089 | 0,1826 (× 1,68) | même protocole, commit 3970585 (code du binôme récupéré), `--optim 0` |
| 26/12/2026 | Ornela | i7-9750H / GTX 1650, OpenGL, sur batterie | total | 1,9151 | 1,8197 | idem |
| 26/12/2026 | Ornela | i7-9750H / GTX 1650, OpenGL, sur batterie | lignes dessinées par image | 213 | 240 | idem |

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
| 26/12/2026 | Ornela | dessin CPU, lignes | 0,1467 | 0,0696 | − 53 % |
| 26/12/2026 | Ornela | dessin CPU, tout (lignes + panneau) | 0,1826 | 0,1068 | − 42 % |
| 26/12/2026 | Ornela | total de l'image | 1,8197 | 1,8467 | pas de gain visible |

240 lignes par image avant et après ; à une autre pose figée, les captures des deux versions sont identiques au pixel près. Le gain est réel sur le calcul, mais petit devant les 2 ms de présentation : la cadence ne change pas.

**26/12/2026 : les mêmes mesures refaites avec le code du binôme** (commit 3970585 : trajet lissé et dessiné au sol, option `--prediction`). Les lancements sont dans `mesures/s4_2612_mono.txt`, `s4_2612_stereo.txt` et `s4_2612_apres.txt`.

Le calcul du dessin est environ 40 % plus lent que le 21/12, dans les trois configurations. Les rapports, eux, restent les mêmes : la stéréo coûte × 1,68 (contre × 1,70), et l'optimisation enlève 42 % (contre 45 %).

Ce n'est pas le code qui ralentit. Le même jour, l'exécutable du 21/12 et celui du 26/12, lancés en alternance dans la même configuration (stéréo, `--optim 0`), donnent 0,1865 et 0,1873 ms (`mesures/s4_2612_temoin.txt`). C'est l'état de la machine qui a changé : le PC était sur batterie le 26/12, et sur secteur le 21/12. Avec la tête figée, le trajet au sol n'ajoute aucune ligne (240 avant comme après).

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

## S5 : garder et recharger la pièce

`--essai-garde 1` déplace les trois meubles mobiles, garde la pièce, remet l'origine, recharge et compare ; il essaie ensuite trois fichiers faux.

| Date | Membre | Mesure | Résultat |
|---|---|---|---|
| 29/12/2026 | Ornela | première version (da5e1a2) : écart maximal après rechargement (3 meubles) | 0,000 mm, rotations justes |
| 29/12/2026 | Ornela | première version : fichiers faux refusés (hors de la pièce, meubles qui se touchent, illisible) | 3 sur 3 |
| 31/12/2026 | Ornela | version réunie (sauvegarde de William) : écart maximal après rechargement (3 meubles) | 0,350 mm, rotations justes |
| 31/12/2026 | Ornela | version réunie : fichiers faux refusés | 3 sur 3 |

La version réunie écrit les places au millimètre, la première les écrivait au dixième de millimètre : l'écart passe de 0,000 à 0,350 mm. Mesures lancées avec l'outil d'IA sur la machine d'Ornela.

## S5 : le coût des murs et des meubles pleins

Machine d'Ornela, **sur batterie**, stéréo, même protocole S4 avec en plus `--garde 0` (à cette date : `--arrangement origine`), en alternant `--plein 0` et `--plein 1`. Le chiffre retenu est la médiane de 3 lancements (`mesures/s5_fil_de_fer.txt`, `mesures/s5_plein.txt`).

| Date | Membre | Mesure | Fil de fer (ms) | Plein (ms) |
|---|---|---|---|---|
| 29/12/2026 | Ornela | dessin CPU | 0,1289 | 1,0925 |
| 29/12/2026 | Ornela | total de l'image | 2,0741 | 2,0280 |

Le dessin plein coûte environ 1 ms de calcul de plus. Le total ne le montre pas : il varie davantage d'un lancement à l'autre. Avec les réglages par défaut (Vulkan, synchronisation verticale), un lancement de chaque donne 16,38 et 16,11 ms par image : les 60 images par seconde sont tenues. Pour refaire les mesures de S4 avec cette version, ajouter `--plein 0 --garde 0`.

## S5 : la latence entre deux programmes

Aller-retour d'une pose, mesuré par le programme (`--mesure-latence`), environ 30 poses par seconde, synchronisation verticale active.

**Ces chiffres viennent d'UNE SEULE machine** : les deux programmes tournent sur le PC d'Ornela et se parlent par 127.0.0.1. Ils vérifient la méthode, ils ne disent rien d'un vrai réseau. Fichier : `mesures/s5_latence_une_machine.txt`.

| Date | Membre | Lancement | Médiane guide / servie (ms) | 95 % sous, guide / servie (ms) |
|---|---|---|---|---|
| 29/12/2026 | Ornela | 1 (20:43), avant l'allègement du dessin | 0,53 / 0,54 | 30,99 / 20,43 |
| 29/12/2026 | Ornela | 2 (20:57) | 16,60 / 16,60 | 32,99 / 33,00 |
| 29/12/2026 | Ornela | 3 (20:58) | 16,62 / 16,60 | 32,92 / 32,80 |
| à faire | Ornela et William | **deux machines** | | |

**Lecture.** Sur une seule machine, le réseau ne prend presque rien (0,12 ms au minimum) ; ce qu'on mesure est surtout l'attente de l'image suivante, 16,7 ms à 60 images par seconde, de chaque côté. La médiane change donc d'un lancement à l'autre, selon le décalage entre les deux programmes : un seul lancement ne suffit pas. Les étapes pour deux machines sont dans le README.

## La pièce gardée et rechargée (S5)

Mesuré par le programme (`src/interaction/Sauvegarde.cpp`) : quand on appuie sur `G`, il écrit la place des cinq meubles dans `data/arrangement_garde.txt`, relit ce fichier et compare. L'écart est la distance au sol entre la place dans la scène et la place relue ; le chiffre est celui du meuble le plus décalé, écrit dans `logs/app.log` (ligne `[garde]`). La table a été déplacée à la main (`E`), les autres meubles sont restés à leur place.

| Date | Membre | Machine | Mesure | Résultat |
|---|---|---|---|---|
| 31/12/2026 | William | Dell Latitude 5580 (i7-7820HQ / GeForce 940MX), Vulkan, Release | plus grand écart entre la place gardée et la place relue, 5 meubles | 0,55 mm |
| 31/12/2026 | William | Dell Latitude 5580 (i7-7820HQ / GeForce 940MX), Vulkan, Release | la table, déplacée de 108 cm, après fermeture et relance | revenue en (207,6 cm, -92,3 cm), la place écrite dans le fichier |

**Lecture.** L'écart vient de l'arrondi : le fichier est écrit au millimètre, donc un meuble peut bouger d'environ 0,7 mm au plus (0,5 mm dans chaque sens). C'est loin des 2 cm de tolérance de la pièce.

## Précision de la pièce (cotes réelles / cotes dans la scène)

Voir docs/PIECE.md.

