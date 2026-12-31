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

## S2 — rattrapé le 24 décembre 2026 : garder la prédiction de pose active (William)

- **Problème :** l'image est calculée avant d'être affichée. Si la tête tourne entre les deux, l'image montre la pièce là où la tête regardait avant.
- **Option A :** dessiner avec la pose de l'image d'avant (`--prediction 0`), sans rien anticiper.
- **Option B :** demander au simulateur la pose pour l'instant où l'image s'affichera (`--prediction 1`, par défaut).
- **Choix :** B.
- **Raison :** tête tournée à la souris sur le Dell de William, l'image sans prédiction a 2,28° de retard sur le regard en moyenne, et jusqu'à 12,4° quand la tête tourne vite. Avec la prédiction, il ne reste aucun écart mesurable (0,02°, le bruit du calcul). Elle ne coûte rien de visible : 8,09 ms par image avec, 8,02 ms sans, un écart plus petit que la variation entre lancements (MESURES.md). Limite : dans le simulateur, la pose prédite est exacte par construction ; avec un vrai casque, la prédiction se trompe un peu, et cette erreur n'est pas mesurée ici.

## S3 — 16 décembre 2026 : passer au kit R3D 1.1.0

- **Problème :** le programme ne se lançait pas (Jenga 2.8.0 trop ancien, fenêtre noire du kit 1.0.0), et le kit R3D 1.1.0 remplace les kits séparés ; NKCanvas, utilisé en S1 pour le dessin filaire, n'est pas dans R3D.
- **Option A :** garder NKCanvas 1.0.0 à côté de R3D 1.1.0.
- **Option B :** un seul kit, R3D : la boucle de la fenêtre et le dessin filaire passent à NKRenderer (NkRender2D), sur le modèle de l'exemple MonProjetVR du kit.
- **Choix :** B.
- **Raison :** les deux kits contiennent les mêmes modules (NKWindow, NKCore...) construits différemment, et Jenga refuse ce mélange ; avec R3D seul, la consigne du formateur est suivie et la décision de S1 (« le passage à NKRenderer vient avec les meubles ») est tenue.

## S3 — le panneau : au mur du fond, dans la pièce

- **Problème :** dire à la personne servie quoi faire (saisir, poser, tourner, se téléporter) et lui expliquer les refus (four et pétrin fixes, place occupée), sans quitter la VR.
- **Option A :** un texte collé à l'écran, toujours au même endroit devant les yeux (affichage tête haute).
- **Option B :** un panneau placé dans la pièce, contre le mur du fond entre le pétrin et le four, vu par chaque œil avec sa propre projection ; sa dernière ligne répète le dernier message.
- **Choix :** B.
- **Raison :** un texte collé aux yeux suit chaque mouvement de tête, gêne la vue et fatigue ; un panneau au mur se lit comme une affiche de fournil, et il est visible dès le départ (la tête regarde le mur du fond). Les lettres font 6,5 cm : 10,6 px à 3,5 m, 18,6 px à 2 m (voir MESURES.md) ; une ligne trop longue est réduite pour tenir dans le panneau, et une ligne qui déborderait chez l'autre œil n'est pas écrite.

## S3 — le son placé : le four

- **Problème :** placer un son dans la pièce, que l'on entende d'où il vient.
- **Option A :** une musique d'ambiance sans position.
- **Option B :** le ronflement du four, source 3D NKAudio posée devant sa porte ; l'auditeur suit la tête à chaque image (position, regard, haut).
- **Choix :** B.
- **Raison :** le four est le poste fixe le plus important de la fournée : l'entendre aide à s'orienter, et le son baisse quand on s'éloigne (atténuation inverse, plein volume à 0,8 m). En attendant l'enregistrement du vrai four, le son est synthétisé (bruit rose + 100 Hz) ; un fichier `data/sons/four.wav` le remplacera sans changer le code.


## S3 — la fournée lue dans un fichier, et quand un poste est « fait » (William)

-**Problème :** le panneau doit dire à la personne servie où aller pendant la fournée, poste après poste, et l'application doit savoir quand elle est arrivée, sans manette ni bouton à apprendre.
- **Option A :** la personne appuie sur une touche à chaque poste pour dire « j'y suis ».
- **Option B :** le poste est validé seul quand la tête arrive à moins de 60 cm du bord du meuble (mesuré au sol), puis le panneau passe au poste suivant.
- **Choix :** B.
- **Raison :** la personne servie n'a jamais mis de casque : une touche de plus est une chose de plus à apprendre, et un oubli fausserait le trajet. 60 cm, c'est à peu près la longueur d'un bras : on est « au poste » quand on peut travailler dessus. Le fichier `data/fournee.txt` garde le format déjà décidé (`<poste> <durée>`), le poste étant le nom du meuble dans `data/arrangement.txt` : la personne servie change l'ordre des postes avec un simple éditeur de texte. Pendant la fournée, le trajet de la tête est enregistré au sol (la hauteur est ignorée : se pencher n'est pas marcher) et sa longueur brute s'affiche sur le panneau. Le lissage des petits mouvements de tête vient en S4, mesuré contre cette longueur brute.

## S4 — 21 décembre 2026 : l'optimisation du dessin filaire

- **Problème :** en stéréo, le dessin prend 0,1315 ms de calcul par image, dont 0,1077 ms (82 %) pour les lignes de la pièce et des meubles. Chaque arête transformait ses deux bouts : un coin de boîte était projeté trois fois par œil, et un sommet de meuble était en plus replacé dans la pièce à chaque arête.
- **Option A :** projeter chaque sommet une seule fois par œil, noter de quels côtés du champ il sort, et écarter sans découpe les boîtes, meubles et arêtes entièrement dehors.
- **Option B :** regrouper toutes les lignes en un seul envoi au moteur.
- **Choix :** A.
- **Raison :** passer d'une vue à deux n'ajoute que 27 lignes tracées (213 à 240) mais 0,044 ms de calcul sur les lignes (0,0640 à 0,1077) : le temps va surtout dans les transformations, pas dans l'envoi ; et NkRender2D regroupe déjà les lignes lui-même. Résultat : lignes 0,1077 → 0,0480 ms, dessin 0,1315 → 0,0722 ms (− 45 %), mêmes 240 lignes. Le total de l'image (environ 2,2 ms, surtout la présentation) ne bouge pas. L'ancien dessin reste accessible par `--optim 0` pour refaire la mesure (MESURES.md).

## S4 — 21 décembre 2026 : deux têtes en réseau, UDP de pair à pair (PJ-4067)

- **Problème :** deux instances du programme doivent se montrer leurs têtes : la pose de l'autre (centre, regard, haut), environ 30 fois par seconde.
- **Option A :** TCP, avec un serveur (une instance reçoit tout et redistribue).
- **Option B :** UDP, de pair à pair : chaque instance envoie sa pose directement à l'autre.
- **Choix :** B.
- **Raison :** une pose perdue ne vaut pas la peine d'être renvoyée, la suivante arrive 33 ms plus tard ; TCP la renverrait et retarderait toutes les suivantes. À deux, un serveur n'apporte rien. Chaque paquet porte un numéro de séquence (une pose en retard est jetée) et son heure d'envoi (pour la latence, S5). Si l'autre se tait une seconde, sa tête disparaît. Le guide écoute sur le port 47067 et la personne servie sur 47068 ; à l'adresse 127.0.0.1, rien n'est ouvert vers l'extérieur.

## S4 — 21 décembre 2026 : quel kit pour le réseau

- **Problème :** NKNetwork n'est pas dans R3D 1.1.0, et le kit NKNetwork (1.0.0, seule version publiée) apporte ses propres bibliothèques de base, construites différemment.
- **Option A :** télécharger NKCanvasReseau 1.1.0, publié le même jour que R3D 1.1.0, et n'en prendre que NKNetwork.
- **Option B :** du kit NKNetwork 1.0.0, ne lier que la bibliothèque NKNetwork, avec les bases de R3D 1.1.0.
- **Choix :** B.
- **Raison :** le kit était déjà sur la machine (empreinte SHA-256 conforme à celle de la release), l'édition des liens passe et les deux instances échangent leurs poses. Limite : la bibliothèque date d'une livraison plus ancienne que ses bases ; si un comportement étrange apparaît, passer à l'option A.

## S4 — 24 décembre 2026 : un trajet de la tête propre, et dessiné au sol (William)

- **Problème :** la longueur brute additionne tous les petits balancements de la tête. Sur un trajet fabriqué de 14,46 m (option `--essai-trajet 1`, 7 arrêts, balancements de 3 cm au plus par axe), elle donne 19,18 m, soit 33 % de trop. Et dessiner ce trajet brut, c'est un segment par image enregistrée : plus de 3000 par œil.
- **Option A :** lisser seulement (une moyenne glissante). Simple, mais une tête immobile qui se balance continue d'ajouter de la distance, et il reste autant de segments à dessiner.
- **Option B :** lisser, puis ne garder un point que tous les 10 cm, et garder une fois l'endroit de chaque arrêt.
- **Choix :** B.
- **Raison :** le même trajet donne 14,39 m (0,07 m de moins que le vrai) avec 139 points au lieu de 3185. Se balancer sur place n'ajoute presque rien, car 10 cm est plus grand que les balancements lissés. L'arrêt gardé est nécessaire : sans lui, il manquait jusqu'à 10 cm à l'aller et autant au retour, à chaque poste. Le lissage est court (0,15 s), car un lissage plus long coupe les virages. Une téléportation (plus de 50 cm en une image) n'est pas lissée. Le trajet d'essai est une formule, pas une vraie personne : la mesure sur une vraie marche reste à faire avec la personne servie. L'ancien dessin reste accessible par `--trace brut`, pour la mesure avant / après (MESURES.md).

## S5 — 29 décembre 2026 : l'aspect des murs et les meubles pleins

- **Problème :** en fil de fer sur fond noir, la pièce ne ressemble pas au fournil. NkRender2D ne pose une image que sur un rectangle de l'écran, pas sur un mur vu en perspective.
- **Option A :** passer au rendu 3D du moteur, avec de vraies textures.
- **Option B :** garder la projection actuelle et dessiner la matière : aplats de carrelage et d'enduit, carreaux jaunis, joints en lignes ; faces pleines pour les meubles.
- **Choix :** B.
- **Raison :** A oblige à réécrire tout le dessin, à la cinquième semaine. En B, les carreaux ont une taille réelle, réglable dans `data/piece.txt`. Il n'y a pas de tampon de profondeur : les murs passent d'abord, puis les morceaux de meubles, du plus loin au plus proche. Les couleurs d'état (fixe, déplaçable, visé, tenu, refusé) sont gardées.
- **Un premier essai trop lent :** un carreau par facette, rempli avec `FillTriangle`, donnait 20 à 26 ms par image (OpenGL). Le moteur ouvre un lot par triangle : environ 2700 lots par image, alors que sa réserve est prévue pour 85 environ. `FillRect`, comme les lignes, se fond dans le lot en cours. Les polygones sont donc remplis par bandes horizontales avec `FillRect` : 1 à 8 lots par image selon le point de vue, environ 2 ms par image (MESURES.md).

## S5 — 29 décembre 2026 : mesurer la latence entre deux programmes (PJ-4067)

- **Problème :** chaque paquet porte son heure d'envoi, mais deux PC n'ont pas la même heure.
- **Option A :** accorder les horloges, puis mesurer l'aller simple.
- **Option B :** mesurer l'aller-retour : l'autre renvoie l'heure reçue avec le temps pendant lequel il l'a gardée, et on compare avec sa propre horloge.
- **Choix :** B.
- **Raison :** une seule horloge sert, il n'y a rien à accorder, et aucun paquet n'est ajouté : l'écho voyage avec les poses. Limite : l'aller simple n'est qu'estimé (la moitié), et les paquets sont lus une fois par image, donc l'attente de l'image suivante est comptée.

## S5 — 31 décembre 2026 : comment la pièce se garde (William)

- **Problème :** la personne servie déplace des meubles pour essayer un arrangement. Il doit rester d'un lancement à l'autre, sans perdre l'arrangement réel du fournil, qui sert de point de comparaison.
- **Option A :** réécrire `data/arrangement.txt` à chaque fois. Un seul fichier, mais l'arrangement d'origine est perdu au premier enregistrement, et les commentaires du fichier aussi.
- **Option B :** écrire les places dans un second fichier, `data/arrangement_garde.txt`, quand on appuie sur `G`. L'origine n'est jamais modifiée.
- **Choix :** B.
- **Raison :** `O` remet toujours les meubles comme dans le vrai fournil, et `L` reprend la pièce gardée ; elle revient aussi toute seule au lancement. On garde avec une touche, et pas à chaque meuble posé, pour qu'un essai raté n'efface pas un bon arrangement. Le fichier est écrit à part puis relu avant de remplacer l'ancien : si l'écriture échoue, l'ancien reste. Un fichier abîmé, ou qui met un meuble hors de la pièce ou dans un autre, est refusé en entier et rien ne bouge. Les places sont écrites au millimètre près, bien en dessous des 2 cm de tolérance de la pièce. Le fichier gardé n'est pas dans le dépôt : chacun a le sien, et les mesures partent de l'arrangement d'origine avec `--garde 0`.

## S5 — 31 décembre 2026 : une seule sauvegarde pour deux versions

- **Problème :** Ornela (29 décembre) et William (31 décembre) ont écrit chacun l'enregistrement de la pièce, avec les mêmes touches G, L et O, le même fichier gardé, mais deux formats et deux classes du même nom. Ensemble, le programme ne se construit pas.
- **Option A :** garder la version d'Ornela, au format complet de `data/arrangement.txt`.
- **Option B :** garder la version de William, qui n'écrit que les places, et lui appliquer l'essai automatique d'Ornela (`--essai-garde 1`).
- **Choix :** B.
- **Raison :** les deux versions font le même travail et vérifient les mêmes choses. Un fichier qui ne contient que les places est plus court à lire, et ne répète pas ce que dit déjà l'arrangement d'origine. L'essai automatique sert de contrôle à chaque changement. Le reste d'Ornela (murs, meubles pleins, latence) est gardé sans changement. Les mesures partent de l'arrangement d'origine avec `--garde 0`. La première version d'Ornela reste dans l'historique (commit da5e1a2).
