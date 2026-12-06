// =============================================================================
// TempsImage.h
// Temps d'image : le temps pour calculer une image (mise à jour de la tête et
// dessin des deux yeux), chronométré à chaque image avec NkChrono.
// Les 100 premières images (chauffe) sont ignorées ; la moyenne, le minimum
// et le maximum portent sur les 1000 suivantes. Le résultat est écrit dans la
// console et dans mesures/temps_image.txt.
// =============================================================================
#pragma once

#include "NKTime/NkChrono.h"

namespace fournil {

	using nkentseu::float64;
	using nkentseu::uint32;

	class TempsImage {
		public:
			static constexpr uint32 kChauffe = 100;
			static constexpr uint32 kEchantillons = 1000;

			void Debut();
			void Fin();

			bool Termine() const noexcept { return mTermine; }
			float64 MoyenneMs() const noexcept { return mCompte ? mSommeMs / float64(mCompte) : 0.0; }

		private:
			void Ecrire() const;

			nkentseu::NkChrono mChrono;
			uint32 mImages = 0;
			uint32 mCompte = 0;
			float64 mSommeMs = 0.0;
			float64 mMinMs = 1e9;
			float64 mMaxMs = 0.0;
			bool mTermine = false;
	};

} // namespace fournil
