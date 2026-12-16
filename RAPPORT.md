# Rapport (6 pages)

État au 16 décembre 2026 (S3). Le rapport complet est rendu en S6.

### POUFA MESMINE ORNELA (23P007)

## Ce qui marche

- Le programme se construit et se lance avec le kit R3D 1.1.0 et NKCode 1.8.2 (Jenga 2.12.1), sur ma machine (i7-9750H, GTX 1650, Vulkan).
- La pièce aux cotes : 12 cotes relues dans la scène, 0 hors tolérance (2 cm) ; la règle d'un mètre au sol.
- La tête et les deux yeux dans le simulateur NKXR, écart interpupillaire réglable (`=` / `-`).
- Cinq meubles chargés depuis des fichiers .obj ; on les saisit, tourne et pose au regard ; four et pétrin fixes.
- Le déplacement par téléportation (T), refusé dans un meuble et hors de la pièce.
- Le panneau lisible au mur du fond (consignes + dernier message) et le son du four placé (NKAudio).

## Ce qui ne marche pas encore

- Le trajet de la tête pendant une fournée (dessiné au sol, longueur en mètres) et la fournée lue dans `data/fournee.txt` : pas commencés.
- Deux arrangements comparés, la distance gagnée : pas commencés.
- La prédiction de pose active / inactive : pas mesurée.
- Hauteurs des meubles, table et bac : estimées, à mesurer au fournil.
- Le son du four est synthétisé : l'enregistrement du vrai four reste à faire.
- La même application sur deux backends, l'image soumise sans erreur de validation, la pièce qui se garde, le paquet : jalons S4 à S6.

## Les mesures

- Temps d'image : 16,1 ms en moyenne sur 1000 images (synchronisation verticale active), 16/12/2026.
- Lisibilité du panneau : 37,5 px à 1 m, 18,6 px à 2 m, 10,6 px à 3,5 m (MESURES.md).

## Ma part

- S1 : structure du dépôt, photos et relevés du fournil, la pièce, la tête et les deux yeux.
- S3 : passage au kit R3D, meubles, saisie, téléportation, panneau et son, avec l'aide d'un outil d'IA (déclarée dans CREDITS.md).

### FOMENE FOGUE BIDIAS WILLIAM

## Ce qui marche

- Le kit R3D 1.1.0 est installé sur ma machine (Windows, dossier Kits\R3D).
- Les cotes du fournil ont été relevées au mètre ruban et saisies dans docs/PIECE.md.

## Ce qui ne marche pas

- Sur ma machine, `jenga build` échoue avec « name 'loadkit' is not defined » : mon Jenga 2.8.0 (installé par pip) est trop ancien pour R3D 1.1.0.

## Les mesures

- Aucun temps d'image n'a encore été mesuré sur ma machine (voir MESURES.md).
- Précision de la pièce : voir docs/PIECE.md.
- S1 : relevé des cotes du fournil, dix-sept photos et plan coté à l'échelle (commits du 5 décembre :2026).
- S3 : installation de R3D 1.1.0 et de NKCode 1.8.2, journal, tableau de lisibilité du panneau (docs/PANNEAU.md).
