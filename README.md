# Le fournil qui raccourcit les trajets (VR-02)

Une copie à l'échelle 1 d'un vrai fournil, en réalité virtuelle, pour la personne qui dirige une boulangerie de quartier.
On rejoue une fournée poste par poste, l'application mesure la distance parcourue, puis on déplace tables et étagères pour la réduire.
Tout fonctionne dans le simulateur NKXR, sans casque.

## Versions des kits

| Kit | Version |
|---|---|
| R3D (NKXR, NKRenderer, NKRHI, NKAudio) | 1.1.0 |
| NKNetwork (réseau, depuis S4) | 1.0.0, la bibliothèque NKNetwork seule ; ses bases viennent de R3D |
| NKCode (Jenga 2.12.1) | 1.8.2 (R3D 1.1.0 exige NKCode 1.7.2 ou plus) |

Plateforme : Windows 10+ x86_64, clang 18 / libc++. Pilote Vulkan requis (`vulkan-1.dll`).
Le kit n'est pas dans ce dépôt : il se télécharge sur https://github.com/Rihen-Universe/Nkentseu-Kits/releases/tag/r3d-v1.1.0

## Construire

Décompresser le kit R3D 1.1.0 dans `kits/` à la racine du dépôt : on doit avoir `kits/R3D/R3D.jenga` (dossier non versionné). Décompresser aussi le kit NKNetwork 1.0.0 (https://github.com/Rihen-Universe/Nkentseu-Kits/releases/tag/nknetwork-v1.0.0, fichier `windows-x86_64-clang18-libcxx-statique`) : on doit avoir `kits/NKNetwork/NKNetwork.jenga`. Construire avec le Jenga de NKCode (1.7.2 ou plus) :

```
jenga build --config Release
```

Au chargement, Jenga écrit `[kit R3D 1.1.0]`. Le fichier de construction est `FournilVR.jenga`.

## Lancer

```
jenga run Piece
```

ou, depuis la racine du dépôt : `Build\Bin\Release-Windows\Piece\Piece.exe` (option `--images N` pour s'arrêter après N images).

![Les murs carrelés et les meubles pleins](docs/captures/s5_murs.png)

| Option | Effet |
|--------|-------|
| `--images N` | s'arrêter seul après N images |
| `--yeux 1` ou `2` | une seule vue depuis le centre de la tête, ou la stéréo (2, par défaut) |
| `--vsync 0` ou `1` | ne pas attendre l'écran, ou l'attendre (1, par défaut) |
| `--optim 0` ou `1` | le dessin d'avant S4, ou le dessin optimisé (1, par défaut) |
| `--prediction 0` ou `1` | la pose de l'image d'avant, ou la pose prédite pour l'instant d'affichage (1, par défaut) |
| `--mesure FICHIER` | ajouter les temps d'image à ce fichier |
| `--trace lisse` ou `brut` | le trajet au sol : la ligne propre (par défaut), ou un segment par image |
| `--essai-trajet 1` | un trajet fabriqué, de longueur connue, pour les mesures |
| `--plein 0` ou `1` | tout en fil de fer (l'aspect d'avant S5), ou murs carrelés et meubles pleins (1, par défaut) |
| `--arrangement garde` ou `origine` | au lancement : la pièce gardée (par défaut), ou l'arrangement d'origine |
| `--garde FICHIER` | le fichier de la pièce gardée (`data/arrangement_garde.txt` par défaut) |
| `--essai-garde 1` | vérifier l'enregistrement et le rechargement, puis quitter |
| `--mesure-latence FICHIER` | avec `--role`, ajouter la latence mesurée à ce fichier en quittant |
| `--fenetre 800x400` | taille de la fenêtre |
| `--discret 1` | fenêtre de mesure : ne prend pas le clavier et reste au-dessus |
| `--role guide` ou `servie` | se connecter à une deuxième instance |
| `--pair 127.0.0.1` | adresse IPv4 de l'autre instance |
| `--port 47067` | port du guide ; la personne servie prend le suivant |

### Deux personnes dans le fournil

Lancer les deux instances, chacune dans son terminal ; chacune voit la tête de l'autre (magenta : le guide ; vert clair : la personne servie) :

```
Build\Bin\Release-Windows\Piece\Piece.exe --role guide --fenetre 800x400
Build\Bin\Release-Windows\Piece\Piece.exe --role servie --fenetre 800x400
```

![Les deux têtes](docs/captures/s4_deux_tetes.png)

### Deux machines : mesurer la latence

1. Sur les deux PC : la même version du dépôt, construite en Release (les paquets ont changé en S5, une version S4 n'est pas comprise).
2. Les deux PC sur le même réseau, par exemple le partage de connexion d'un téléphone. Sur chacun, `ipconfig` donne son adresse IPv4.
3. Sur le premier PC, avec l'adresse du second :

```
Build\Bin\Release-Windows\Piece\Piece.exe --role guide --pair <IPv4 du second> --mesure-latence mesures/s5_latence_deux_machines.txt
```

4. Sur le second PC, avec l'adresse du premier :

```
Build\Bin\Release-Windows\Piece\Piece.exe --role servie --pair <IPv4 du premier> --mesure-latence mesures/s5_latence_deux_machines.txt
```

5. Si le pare-feu Windows le demande, autoriser le programme sur les réseaux privés (UDP, ports 47067 et 47068).
6. Vérifier que chacun voit la tête de l'autre, attendre une à deux minutes, puis quitter avec Échap : le résultat s'écrit à ce moment-là. Faire trois lancements, puis reporter les chiffres dans MESURES.md.

Le programme lit les cotes dans `data/piece.txt`, construit la pièce, vérifie chaque cote dans la géométrie (tolérance 2 cm) et affiche la pièce vue par l'œil gauche (moitié gauche de la fenêtre) et l'œil droit (moitié droite).

| Touche | Effet |
|--------|-------|
| souris | tourner la tête (simulateur NKXR) |
| `E` | saisir le meuble visé (jaune) / le poser au point du sol regardé |
| `R` | tourner d'un quart de tour le meuble tenu |
| `T` | se téléporter au point du sol visé (cercle bleu) |
| `G` | garder la pièce : la place des meubles est écrite dans un fichier |
| `L` | relire la pièce gardée |
| `O` | remettre l'arrangement d'origine (le fichier gardé n'est pas effacé) |
| `=` / `-` | écart interpupillaire +1 mm / -1 mm (50 à 80 mm) |
| `N` | rejouer la fournée depuis le début |
| Échap | quitter |

Les meubles (four et pétrin fixes ; table, étagère et bac à farine déplaçables) sont lus dans `data/arrangement.txt` et `data/objets/*.obj`. Après `G`, la pièce gardée revient seule au lancement suivant. Le trajet de la tête pendant la fournée se dessine au sol, en orange, et le panneau donne sa longueur. Un panneau au mur du fond dit quoi faire et répète le dernier message ; le four ronfle, et on l'entend d'où il est (son placé NKAudio).

Le temps d'image est mesuré sur 1000 images et écrit dans `mesures/temps_image.txt`, ou à la suite du fichier donné par `--mesure`. Protocole et résultats : [MESURES.md](MESURES.md).

## Vidéo

Lien à venir (release v1.0).

## Documents

- [EQUIPE.md](EQUIPE.md), [DECISIONS.md](DECISIONS.md), [MESURES.md](MESURES.md), [CREDITS.md](CREDITS.md), [RAPPORT.md](RAPPORT.md)
- [docs/PIECE.md](docs/PIECE.md), [docs/ESSAI.md](docs/ESSAI.md)
- [journal/](journal/)
