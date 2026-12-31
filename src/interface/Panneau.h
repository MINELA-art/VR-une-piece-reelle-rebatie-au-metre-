// =============================================================================
// Panneau.h
// Le panneau lisible, accroché au mur du fond entre le pétrin et le four :
// il dit à la personne servie quoi faire, et sa dernière ligne répète le
// dernier message de l'interaction (« Le four est fixe ... », « Place
// occupée ... »).
// Depuis S3 (William) : deux lignes de la fournée, en bleu clair, sous les
// lignes fixes : le poste où aller, et la distance parcourue.
//
// Il est placé dans la pièce (en mètres) et vu par chaque œil avec sa propre
// projection : ses coins et ses lignes de texte sont projetés, et la taille
// des lettres suit la distance, comme pour un vrai panneau.
// =============================================================================
#pragma once

#include "Interaction.h"
#include "Rendu.h"
#include "NKRenderer/Tools/Text/NkTextRenderer.h"

namespace fournil {

	class Panneau {
		public:
			static constexpr uint32 kLignesFixes = 7;
			static constexpr float32 kLargeur = 1.40f;     // mètres
			static constexpr float32 kHauteur = 1.32f;     // 0,95 m + 2 lignes de fournée + 1 ligne pour garder la pièce (S5)
			static constexpr float32 kBas = 1.50f;         // hauteur du bas du panneau
			static constexpr float32 kHauteurLettres = 0.065f;
			static constexpr float32 kInterligne = 0.12f;
			static constexpr float32 kLisibleMinPx = 9.f;  // en dessous, la ligne n'est pas dessinée

			// Place le panneau contre le mur du fond, centré en x.
			void Placer(const Cotes &cotes, float32 centreX);

			void Dessiner(nkentseu::renderer::NkRender2D *r2d, nkentseu::renderer::NkTextRenderer *texte,
						  Rendu &rendu, const Interaction &interaction, const Oeil &oeil, const Zone &zone);

			// Hauteur des lettres à l'écran (pixels) pour un œil donné, ou 0
			// si le panneau n'est pas devant l'œil : sert à mesurer la lisibilité.
			float32 HauteurLettresPx(const Oeil &oeil, const Zone &zone) const;

			const NkVec3f &Centre() const noexcept { return mCentre; }

			// Les deux lignes de la fournée (vides : rien n'est écrit).
			void DefinirFournee(const NkString &consigne, const NkString &distance) {
				mConsigne = consigne;
				mDistance = distance;
			}

		private:
			NkVec3f mCentre{ 0.f, 0.f, 0.f }; // centre du panneau, dans la pièce
			NkString mConsigne;               // ligne de la fournée : où aller
			NkString mDistance;               // ligne de la fournée : distance parcourue
	};

	// Projette un point de la pièce dans la zone d'un œil. Faux s'il est
	// derrière l'œil.
	bool ProjeterPoint(const Oeil &oeil, const Zone &zone, const NkVec3f &p, nkentseu::math::NkVec2f &ecran);

} // namespace fournil
