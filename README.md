# Le fournil qui raccourcit les trajets (VR-02)

Une copie à l'échelle 1 d'un vrai fournil, en réalité virtuelle, pour la personne qui dirige une boulangerie de quartier.
On rejoue une fournée poste par poste, l'application mesure la distance parcourue, puis on déplace tables et étagères pour la réduire.
Tout fonctionne dans le simulateur NKXR, sans casque.

## Versions des kits

| Kit | Version |
|---|---|
| NKXR | 1.0.0 |
| NKRenderer | 1.0.0 |
| NKRHI | 1.0.0 |
| NKAudio | 1.0.0 |
| NKCanvas | 1.0.0 |
| Jenga | 2.10.2 (version des kits ; loadkit exige 2.8.20 ou plus) |

Plateforme : Windows 10+ x86_64, clang 18 / libc++. Pilote Vulkan requis (`vulkan-1.dll`).
Les kits ne sont pas dans ce dépôt : ils se téléchargent sur https://rihen-universe.com/logiciels/nkentseu-kits

## Construire

Les kits NKXR 1.0.0 et NKCanvas 1.0.0 sont décompressés dans `kits/` à la racine du dépôt (`kits/NKXR/`, `kits/NKCanvas/`), dossier non versionné.

```
jenga build --config Release
```

Le fichier de construction est `FournilVR.jenga`.

## Lancer

```
jenga run Piece
```

Le programme lit les cotes dans `data/piece.txt`, construit la pièce vide, vérifie chaque cote dans la géométrie (tolérance 2 cm) et affiche la pièce vue par l'œil gauche (moitié gauche de la fenêtre) et l'œil droit (moitié droite).

| Touche | Effet |
|--------|-------|
| `=` / `-` | écart interpupillaire +1 mm / -1 mm (50 à 80 mm) |
| Échap | quitter |

Le temps d'image est mesuré sur 1000 images et écrit dans `mesures/temps_image.txt`.

## Vidéo

Lien à venir (release v1.0).

## Documents

- [EQUIPE.md](EQUIPE.md), [DECISIONS.md](DECISIONS.md), [MESURES.md](MESURES.md), [CREDITS.md](CREDITS.md), [RAPPORT.md](RAPPORT.md)
- [docs/PIECE.md](docs/PIECE.md), [docs/ESSAI.md](docs/ESSAI.md)
- [journal/](journal/)
