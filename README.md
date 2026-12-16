# Le fournil qui raccourcit les trajets (VR-02)

Une copie à l'échelle 1 d'un vrai fournil, en réalité virtuelle, pour la personne qui dirige une boulangerie de quartier.
On rejoue une fournée poste par poste, l'application mesure la distance parcourue, puis on déplace tables et étagères pour la réduire.
Tout fonctionne dans le simulateur NKXR, sans casque.

## Versions des kits

| Kit | Version |
|---|---|
| R3D (NKXR, NKRenderer, NKRHI, NKAudio) | 1.1.0 |
| NKCode (Jenga 2.12.1) | 1.8.2 (R3D 1.1.0 exige NKCode 1.7.2 ou plus) |

Plateforme : Windows 10+ x86_64, clang 18 / libc++. Pilote Vulkan requis (`vulkan-1.dll`).
Le kit n'est pas dans ce dépôt : il se télécharge sur https://github.com/Rihen-Universe/Nkentseu-Kits/releases/tag/r3d-v1.1.0

## Construire

Décompresser le kit R3D 1.1.0 dans `kits/` à la racine du dépôt : on doit avoir `kits/R3D/R3D.jenga` (dossier non versionné). Construire avec le Jenga de NKCode (1.7.2 ou plus) :

```
jenga build --config Release
```

Au chargement, Jenga écrit `[kit R3D 1.1.0]`. Le fichier de construction est `FournilVR.jenga`.

## Lancer

```
jenga run Piece
```

ou, depuis la racine du dépôt : `Build\Bin\Release-Windows\Piece\Piece.exe` (option `--images N` pour s'arrêter après N images).

Le programme lit les cotes dans `data/piece.txt`, construit la pièce, vérifie chaque cote dans la géométrie (tolérance 2 cm) et affiche la pièce vue par l'œil gauche (moitié gauche de la fenêtre) et l'œil droit (moitié droite).

| Touche | Effet |
|--------|-------|
| souris | tourner la tête (simulateur NKXR) |
| `E` | saisir le meuble visé (jaune) / le poser au point du sol regardé |
| `R` | tourner d'un quart de tour le meuble tenu |
| `T` | se téléporter au point du sol visé (cercle bleu) |
| `=` / `-` | écart interpupillaire +1 mm / -1 mm (50 à 80 mm) |
| Échap | quitter |

Les meubles (four et pétrin fixes ; table, étagère et bac à farine déplaçables) sont lus dans `data/arrangement.txt` et `data/objets/*.obj`. Un panneau au mur du fond dit quoi faire et répète le dernier message ; le four ronfle, et on l'entend d'où il est (son placé NKAudio).

Le temps d'image est mesuré sur 1000 images et écrit dans `mesures/temps_image.txt`.

## Vidéo

Lien à venir (release v1.0).

## Documents

- [EQUIPE.md](EQUIPE.md), [DECISIONS.md](DECISIONS.md), [MESURES.md](MESURES.md), [CREDITS.md](CREDITS.md), [RAPPORT.md](RAPPORT.md)
- [docs/PIECE.md](docs/PIECE.md), [docs/ESSAI.md](docs/ESSAI.md)
- [journal/](journal/)
