// =============================================================================
// Rendu.h
// Dessin filaire de la pièce, un œil par moitié de fenêtre (œil gauche à
// gauche, œil droit à droite). Chaque arête est transformée par la
// vue-projection de l'œil, découpée contre le plan proche (w > 0), divisée
// par w, puis placée dans la moitié de fenêtre de cet œil (et coupée à ses
// bords : une arête ne déborde pas chez l'autre œil). Dessin : NkRender2D (R3D).
// =============================================================================
#pragma once

#include "Piece.h"
#include "Tete.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"

namespace fournil {

	struct Zone {
		float32 x = 0.f;
		float32 y = 0.f;
		float32 largeur = 0.f;
		float32 hauteur = 0.f;
	};

	class Rendu {
		public:
			void DessinerOeil(nkentseu::renderer::NkRender2D *cible, const Piece &piece, const Oeil &oeil,
							  const Zone &zone);

		private:
			void Arete(nkentseu::renderer::NkRender2D *cible, const NkMat4f &vp, const NkVec3f &a, const NkVec3f &b,
					   const Zone &zone, const nkentseu::math::NkVec4f &couleur);
	};

} // namespace fournil
