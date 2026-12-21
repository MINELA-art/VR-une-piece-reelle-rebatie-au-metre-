// =============================================================================
// Options.h
// Les options de la ligne de commande (« --nom valeur »), toutes facultatives.
// =============================================================================
#pragma once

#include "NKContainers/String/NkString.h"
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

		void Lire(const nkentseu::NkVector<NkString> &args);
	};

} // namespace fournil
