# Crédits

Tout ce que l'équipe n'a pas fait elle-même, avec sa source.

| Élément | Fichier(s) | Source | Licence |
|---|---|---|---|
| Kits Nkentseu (NKXR, NKCanvas, NKRenderer, NKRHI, NKAudio) 1.0.0 (S1) | — (non copiés dans le dépôt) | https://rihen-universe.com/logiciels/nkentseu-kits | Rihen |
| Kit R3D 1.1.0 (NKXR, NKRenderer, NKRHI, NKAudio), depuis S3 | — (non copié dans le dépôt) | https://github.com/Rihen-Universe/Nkentseu-Kits/releases/tag/r3d-v1.1.0 | Rihen |
| Découpe d'un segment à la zone d'un œil (Liang-Barsky) et boucle fenêtre + NKXR + NKRenderer, reprises de l'exemple MonProjetVR du kit R3D | src/piece/Rendu.cpp, src/piece/main.cpp | kit R3D 1.1.0, Exemples/MonProjetVR | Rihen |
| Jenga 2.12.1 (dans NKCode 1.8.2) | — | https://rihen-universe.com/logiciels/nkcode | Rihen |
| Mise en forme des documents et écriture du code de src/piece assistées par un outil d'IA | README.md, EQUIPE.md, DECISIONS.md, MESURES.md, CREDITS.md, RAPPORT.md, docs/PIECE.md, docs/ESSAI.md, journal/*.md, .gitignore, FournilVR.jenga, data/piece.txt, src/piece/ | Outil d'IA, décembre 2026 ; photos et mesures prises par l'équipe | — |
| Passage de NKCanvas au kit R3D (main.cpp, Rendu.h/.cpp, FournilVR.jenga) assisté par un outil d'IA (Claude), 16 décembre 2026 | src/piece/main.cpp, src/piece/Rendu.h, src/piece/Rendu.cpp, FournilVR.jenga, README.md | Outil d'IA | — |
| Meubles en fil de fer (.obj), chargement des objets, saisie au regard et téléportation, écrits avec un outil d'IA (Claude), 16 décembre 2026 ; dimensions du four, du pétrin et des étagères mesurées par l'équipe, hauteurs, table et bac estimés | data/objets/*.obj, data/arrangement.txt, src/interaction/, src/piece/Tete.*, src/piece/Rendu.*, src/piece/main.cpp | Outil d'IA | — |
| Panneau lisible et son placé du four, écrits avec un outil d'IA (Claude), 16 décembre 2026 ; police ProggyClean embarquée dans NKRenderer ; son du four synthétisé par NKAudio (AudioGenerator : bruit rose + sinus 100 Hz) | src/interface/, src/piece/main.cpp | Outil d'IA ; kit R3D 1.1.0 | — |


| La fournée lue dans un fichier, l'enregistrement du trajet de la tête et les deux lignes de la fournée sur le panneau, écrits avec un outil d'IA (Claude), 17 décembre 2026 ; ordre des postes de data/fournee.txt à confirmer avec la personne servie | src/interaction/Fournee.*, src/interaction/Trajet.*, src/interface/Panneau.*, src/piece/main.cpp, data/fournee.txt | Outil d'IA | — |
| Bibliothèques du moteur (fenêtre, rendu, son, NKXR) utilisées par le programme | kits/R3D (non versionné) | Kit R3D 1.1.0 fourni par le cours | — |
| Kit NKNetwork 1.0.0, depuis S4 (bibliothèque NKNetwork seule) | kits/NKNetwork (non versionné) | https://github.com/Rihen-Universe/Nkentseu-Kits/releases/tag/nknetwork-v1.0.0 | Rihen |
| Mesure du coût de la stéréo, dessin optimisé, options de lancement et module réseau, écrits avec un outil d'IA (Claude), 21 décembre 2026 ; mesures et capture faites par l'outil sur la machine d'Ornela ; décisions S4 rédigées avec l'outil | src/piece/Options.*, src/piece/TempsImage.*, src/piece/Rendu.*, src/piece/Tete.*, src/piece/main.cpp, src/reseau/, FournilVR.jenga, mesures/stereo_*.txt, mesures/optim_apres.txt, docs/captures/s4_deux_tetes.png, MESURES.md, DECISIONS.md, README.md | Outil d'IA | — |
| Le trajet de la tête lissé, son dessin au sol, le trajet d'essai et les options --trace et --essai-trajet, écrits avec un outil d'IA (Claude), 24 décembre 2026 ; décision S4 du trajet rédigée avec l'outil ; mesures faites par William sur sa machine | src/interaction/Trajet.*, src/interaction/EssaiTrajet.*, src/interaction/DessinTrajet.*, src/piece/Options.*, src/piece/main.cpp, README.md, DECISIONS.md, MESURES.md | Outil d'IA | — |
| L'option --prediction et la mesure de l'écart de pose (S2), écrites avec un outil d'IA (Claude), 24 décembre 2026 ; construction, lancements et mesures faits par William sur sa machine ; textes de la mesure et de la décision S2 rédigés avec l'outil | src/piece/Options.*, src/piece/Tete.*, src/piece/main.cpp, README.md, MESURES.md, DECISIONS.md, mesures/s2_23P100_*.txt | Outil d'IA | — |
| Sauvegarde et rechargement de la pièce (S5, touches G, L et O) : code écrit avec un outil d'IA, 31 décembre 2026 ; textes de la décision, de la mesure et du journal S5 rédigés avec l'outil ; construction, essai et mesure faits par William sur sa machine | src/interaction/Sauvegarde.*, src/interaction/Interaction.h, src/interface/Panneau.*, src/piece/Options.*, src/piece/main.cpp, README.md, DECISIONS.md, MESURES.md, journal/23P100.md, .gitignore | Outil d'IA | — |
