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
