// =============================================================================
// Options.h
// Les options de la ligne de commande (« --nom valeur »), toutes facultatives.
// =============================================================================
#pragma once

#include "NKContainers/String/NkString.h"
#include "Reseau.h"
#include "NKContainers/Sequential/NkVector.h"

namespace fournil {

	using nkentseu::NkString;
	using nkentseu::uint32;
	using nkentseu::uint64;

	struct Options {
		bool optim = true;   // --optim 0|1 : le dessin optimisé de S4 (0 = avant)
		uint64 images = 0;   // --images N : s'arrête seul après N images (0 = jamais)
		uint32 yeux = 2;     // --yeux 1|2 : une vue depuis le centre de la tête, ou la stéréo
		bool vsync = true;   // --vsync 0|1 : attendre l'écran ou non
		NkString mesure;     // --mesure FICHIER : y ajoute les temps d'image
		uint32 largeur = 1600; // --fenetre LxH : taille de la fenêtre
		uint32 hauteur = 800;
		bool discret = false; // --discret 0|1 : ne prend pas le clavier, reste au-dessus (mesures)
		bool prediction = true; // --prediction 0|1 (S2, William) : la pose prédite pour l'affichage, ou celle de l'image d'avant
		bool garde = true;   // --garde 0|1 (S5, William) : au lancement, reprendre la pièce gardée, ou l'arrangement d'origine

		// Le trajet de la tête au sol (S4, William)
		bool traceBrute = false;  // --trace lisse|brut : la ligne propre, ou un segment par image
		bool essaiTrajet = false; // --essai-trajet 0|1 : un trajet fabriqué, de longueur connue

		bool essaiGarde = false;    // --essai-garde 0|1 (S5) : déplacer, garder, recharger, comparer

		bool plein = true;          // --plein 0|1 (S5) : murs et meubles pleins, ou le fil de fer d'avant

		// Deux instances (PJ-4067) : --role guide|servie --pair 127.0.0.1 --port 47067
		RoleReseau role = RoleReseau::AUCUN;
		NkString pair = "127.0.0.1"; // adresse IPv4 de l'autre
		uint32 port = 47067;         // port du guide ; la personne servie prend le suivant

		NkString latence;            // --mesure-latence FICHIER : y ajoute l'aller-retour mesuré (S5)

		void Lire(const nkentseu::NkVector<NkString> &args);
	};

} // namespace fournil
