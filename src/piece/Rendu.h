// =============================================================================
// Rendu.h
// Dessin filaire de la pièce, un œil par moitié de fenêtre (œil gauche à
// gauche, œil droit à droite). Chaque arête est transformée par la
// vue-projection de l'œil, découpée contre le plan proche (w > 0), divisée
// par w, puis placée dans la moitié de fenêtre de cet œil (et coupée à ses
// bords : une arête ne déborde pas chez l'autre œil). Dessin : NkRender2D (R3D).
// =============================================================================
#pragma once

#include "Interaction.h"
#include "Objets.h"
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

			// Les meubles (couleur selon leur état : fixe, mobile, visé, tenu),
			// la cible de téléportation au sol et le réticule de visée.
			void DessinerObjets(nkentseu::renderer::NkRender2D *cible, const Objets &objets,
								const Interaction &interaction, const Oeil &oeil, const Zone &zone);

			// Un segment du monde vu par un œil (découpé au plan proche et à la zone).
			void Segment(nkentseu::renderer::NkRender2D *cible, const Oeil &oeil, const NkVec3f &a, const NkVec3f &b,
						 const Zone &zone, const nkentseu::math::NkVec4f &couleur) {
				Arete(cible, oeil.vueProjection, a, b, zone, couleur);
			}

			// Segments envoyés au moteur depuis RemettreAZero (compteur de mesure).
			uint32 Lignes() const noexcept { return mLignes; }
			void RemettreAZero() noexcept { mLignes = 0; }

		private:
			uint32 mLignes = 0;
			void Arete(nkentseu::renderer::NkRender2D *cible, const NkMat4f &vp, const NkVec3f &a, const NkVec3f &b,
					   const Zone &zone, const nkentseu::math::NkVec4f &couleur);
	};

} // namespace fournil
