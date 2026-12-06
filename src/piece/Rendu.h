// =============================================================================
// Rendu.h
// Dessin filaire de la pièce, un œil par moitié de fenêtre (œil gauche à
// gauche, œil droit à droite). Chaque arête est transformée par la
// vue-projection de l'œil, découpée contre le plan proche (w > 0), divisée
// par w, puis placée dans la moitié de fenêtre de cet œil.
// =============================================================================
#pragma once

#include "Piece.h"
#include "Tete.h"
#include "NKCanvas/Renderer/Targets/NkRenderWindow.h"

namespace fournil {

	struct Zone {
		float32 x = 0.f;
		float32 y = 0.f;
		float32 largeur = 0.f;
		float32 hauteur = 0.f;
	};

	class Rendu {
		public:
			void DessinerOeil(nkentseu::renderer::NkRenderWindow &cible, const Piece &piece, const Oeil &oeil,
							  const Zone &zone);

		private:
			void Arete(const NkMat4f &vp, const NkVec3f &a, const NkVec3f &b, const Zone &zone, uint8 r, uint8 g,
					   uint8 bl);

			NkVector<nkentseu::renderer::NkVertex> mSommets;
	};

} // namespace fournil
