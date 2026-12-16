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

## S2 — mode de déplacement : la téléportation

- **Problème :** la personne servie n'a jamais mis de casque ; elle doit aller d'un poste à l'autre du fournil (pétrin, table, four) sans être malade et sans se perdre. Le confort compte autant que la vitesse.
- **Option A :** déplacement continu (avancer au stick ou au clavier, comme le simulateur NKXR le fait avec ZQSD/WASD).
- **Option B :** téléportation : on regarde un point du sol, un cercle le montre, on appuie (T, ou l'action SELECT de la manette) et la tête y est portée d'un coup.
- **Choix :** B.
- **Raison :** le déplacement continu fait bouger l'image sans que le corps bouge, ce qui donne le mal des transports aux personnes qui découvrent la VR ; la téléportation ne montre aucun mouvement. Elle reste rapide (un poste = un appui) et elle est sûre : la cible est bornée à 25 cm des murs, et refusée dans un meuble. Le ZQSD du simulateur reste un outil de test pour l'équipe, pas le mode livré.

## S2 — saisir les meubles : au regard

- **Problème :** saisir, déplacer et poser cinq meubles dans le simulateur, sans casque ni manettes.
- **Option A :** une main virtuelle pilotée par la souris (pose de visée de la manette simulée).
- **Option B :** le regard : le rayon part du centre de la tête dans la direction du regard ; le meuble visé s'éclaire en jaune, E le saisit, il suit le point du sol regardé, R le tourne d'un quart de tour, E le pose.
- **Choix :** B.
- **Raison :** la souris tourne déjà la tête dans le simulateur ; un seul rayon sert à la fois à saisir et à se téléporter, et un réticule au centre de chaque œil montre ce qui est visé. Les règles du sujet sont tenues : le four et le pétrin sont fixes (le refus est écrit, et le panneau le dira en S3) ; un meuble ne se pose pas sur un autre ni hors de la pièce. Les meubles sont des fichiers `.obj` (fil de fer) listés dans `data/arrangement.txt`, que la personne servie peut modifier.
