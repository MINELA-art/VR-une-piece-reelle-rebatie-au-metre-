# Décisions

Au moins une décision par semaine : le problème, deux options, le choix, la raison.

## S1 — 6 décembre 2026 : afficher les deux yeux dans le simulateur

- **Problème :** montrer la pièce vide vue par chaque œil, avec sa propre projection, dès la semaine 1.
- **Option A :** rendu complet par NKRenderer (deux cibles hors écran, une par œil).
- **Option B :** rendu filaire des arêtes de la pièce avec NKCanvas, l'œil gauche dans la moitié gauche de la fenêtre, l'œil droit dans la moitié droite ; la vue-projection de chaque œil est appliquée à la main.
- **Choix :** B.
- **Raison :** les cotes et la stéréo se vérifient à l'œil sur des arêtes nettes, la projection de chaque œil est écrite et contrôlée dans notre code, et le kit NKCanvas suffit avec NKXR. Le passage à NKRenderer vient avec les meubles (semaine 2).

## S1 — 6 décembre 2026 : régler l'écart interpupillaire

- **Problème :** l'écart interpupillaire de NKXR est fixé à la création de la session.
- **Option A :** recréer la session à chaque changement d'écart.
- **Option B :** garder la session et replacer les deux yeux à ±IPD/2 du centre de la tête, sur l'axe droit de la tête, à chaque image.
- **Choix :** B.
- **Raison :** le réglage est immédiat (touches `=` et `-`), sans couper la boucle XR ; la projection de chaque œil reste celle rendue par le simulateur.

## Mode de déplacement — à argumenter (S2)

Le confort compte autant que la vitesse.

- **Problème :**
- **Option A :** (ex. téléportation)
- **Option B :** (ex. déplacement continu)
- **Choix :**
- **Raison :**
