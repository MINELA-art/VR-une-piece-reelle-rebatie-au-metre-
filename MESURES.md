# Mesures

Chaque chiffre avec sa machine, sa méthode et sa date. Aucune mesure inventée ou empruntée.

## Machines

| Membre | Machine | CPU | GPU | RAM | OS | Pilote |
|---|---|---|---|---|---|---|
| Ornela | ordinateur portable | Intel Core i7-9750H 2,60 GHz | NVIDIA GeForce GTX 1650 (+ Intel UHD 630) | 16 Go | Windows 11 Pro | NVIDIA 30.0.14.7212 |
| William | | | | | | |

## Temps d'image (semaine 1)

Mesuré par le programme (`src/piece/TempsImage`) : moyenne, minimum et maximum sur 1000 images après 100 images de chauffe, écrits dans la console et dans `mesures/temps_image.txt`.

| Membre | Machine | Méthode | Date | Temps d'image moyen |
|--------|---------|---------|------|---------------------|
| Ornela | i7-9750H / GTX 1650, Vulkan | programme, 1000 images après 100 de chauffe, synchronisation verticale active | 16/12/2026 | 16,108 ms (min 14,843, max 17,097) |
| William |Dell Latitude 5580 | Intel Core i7-7820HQ 2,90 GHz | NVIDIA GeForce 940MX | 16 Go | Windows 10 Pro 10.0.19045 |la date, 17/12/2026 ; la moyenne, 15,581 ms ; le minimum, 7,512 ms ; le maximum, 22,361 ms ; 1000 images après 100 de chauffe ; et le mode Release|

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

| Date | Membre | Machine | Mono (ms) | Stéréo (ms) | Méthode |
|---|---|---|---|---|---|

## Optimisation avant / après (S4)

| Date | Membre | Optimisation | Avant (ms) | Après (ms) | Méthode |
|---|---|---|---|---|---|

## Précision de la pièce (cotes réelles / cotes dans la scène)

Voir docs/PIECE.md.

