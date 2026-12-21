// =============================================================================
// Rendu.h
// Dessin filaire de la pièce, un œil par moitié de fenêtre (œil gauche à
// gauche, œil droit à droite). Chaque arête est transformée par la
// vue-projection de l'œil, découpée contre le plan proche (w > 0), divisée
// par w, puis placée dans la moitié de fenêtre de cet œil (et coupée à ses
// bords : une arête ne déborde pas chez l'autre œil). Dessin : NkRender2D (R3D).
//
// S4, dessin optimisé (Optimiser(true), option --optim 1) : chaque sommet est
// placé dans la pièce une fois par image, puis projeté une fois par œil (avant :
// une fois par arête, donc trois fois par coin de boîte). Chaque sommet projeté
// dit de quels côtés du champ il sort : une boîte, un meuble ou une arête
// entièrement d'un même côté est écarté sans découpe, et une arête entièrement
// dans le champ est tracée sans découpe. Les lignes tracées sont les mêmes.
// =============================================================================
#pragma once

#include "Interaction.h"
#include "Objets.h"
#include "Piece.h"
#include "Reseau.h"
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
			void Optimiser(bool oui) noexcept { mOptim = oui; }

			// Une fois par image, avant les yeux : remet le compteur à zéro et,
			// si le dessin est optimisé, place les sommets dans la pièce.
			void Preparer(const Piece &piece, const Objets &objets);

			void DessinerOeil(nkentseu::renderer::NkRender2D *cible, const Piece &piece, const Oeil &oeil,
							  const Zone &zone);

			// Les meubles (couleur selon leur état : fixe, mobile, visé, tenu),
			// la cible de téléportation au sol et le réticule de visée.
			void DessinerObjets(nkentseu::renderer::NkRender2D *cible, const Objets &objets,
								const Interaction &interaction, const Oeil &oeil, const Zone &zone);

			// La tête de l'autre personne (réseau) : une boîte de 20 x 25 x 22 cm
			// tournée comme sa tête, et un trait de 40 cm dans son regard.
			void DessinerTete(nkentseu::renderer::NkRender2D *cible, const PoseTete &tete, const Oeil &oeil,
							  const Zone &zone, const nkentseu::math::NkVec4f &couleur);

			// Un segment du monde vu par un œil (découpé au plan proche et à la zone).
			void Segment(nkentseu::renderer::NkRender2D *cible, const Oeil &oeil, const NkVec3f &a, const NkVec3f &b,
						 const Zone &zone, const nkentseu::math::NkVec4f &couleur) {
				Arete(cible, oeil.vueProjection, a, b, zone, couleur);
			}

			// Segments envoyés au moteur depuis Preparer (compteur de mesure).
			uint32 Lignes() const noexcept { return mLignes; }

		private:
			// Un sommet vu par un œil. cotes : les côtés du champ dont il sort
			// (0 = il est dans la zone, et « ecran » est sa position en pixels).
			struct Projete {
				nkentseu::math::NkVec4f clip;
				nkentseu::math::NkVec2f ecran;
				uint32 cotes = 0;
			};
			// Projette nb sommets dans mProjetes. Faux s'ils sortent tous du même côté.
			bool Projeter(const NkMat4f &vp, const NkVec3f *sommets, uint32 nb, const Zone &zone);
			void AreteProjetee(nkentseu::renderer::NkRender2D *cible, uint32 a, uint32 b, const Zone &zone,
							   const nkentseu::math::NkVec4f &couleur);
			// Découpe (plan proche, puis zone) et trace un segment déjà projeté.
			void Decouper(nkentseu::renderer::NkRender2D *cible, nkentseu::math::NkVec4f ca, nkentseu::math::NkVec4f cb,
						  const Zone &zone, const nkentseu::math::NkVec4f &couleur);

			bool mOptim = true;
			NkVector<NkVec3f> mCoins;          // 8 coins par boîte de la pièce
			NkVector<NkVec3f> mSommets;        // sommets des meubles, dans la pièce
			NkVector<Projete> mProjetes;       // sommets de la boîte ou du meuble en cours
			uint32 mLignes = 0;
			void Arete(nkentseu::renderer::NkRender2D *cible, const NkMat4f &vp, const NkVec3f &a, const NkVec3f &b,
					   const Zone &zone, const nkentseu::math::NkVec4f &couleur);
	};

} // namespace fournil
