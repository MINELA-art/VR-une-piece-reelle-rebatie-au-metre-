// =============================================================================
// Tete.h
// La tête et les deux yeux, dans le simulateur NKXR (aucun casque).
// - Pose de la tête prédite pour l'instant d'affichage (WaitFrame).
// - Écart interpupillaire (IPD) réglable : les deux yeux sont replacés de
//   part et d'autre du centre de la tête, à ±IPD/2 sur l'axe droit de la tête.
// - Chaque œil a sa propre matrice de vue et sa propre projection, construite
//   depuis son champ de vision (frustum asymétrique, NkXrProjectionFromFov).
// =============================================================================
#pragma once

#include "NKXR/NKXR.h"

namespace nkentseu {
	class NkWindow;
}

namespace fournil {

	using nkentseu::float32;
	using nkentseu::uint32;
	using nkentseu::math::NkMat4f;
	using nkentseu::math::NkVec3f;

	struct Oeil {
		NkVec3f position{ 0.f, 0.f, 0.f };
		NkMat4f vue;
		NkMat4f projection;
		NkMat4f vueProjection;
		nkentseu::xr::NkXrFov fov{};
	};

	class Tete {
		public:
			static constexpr float32 kIpdMinMm = 50.f;
			static constexpr float32 kIpdMaxMm = 80.f;
			static constexpr float32 kProche = 0.05f;
			static constexpr float32 kLoin = 50.f;

			// depart : position de la tête au lancement (centre de la pièce,
			// hauteur des yeux), dans le repère de la pièce.
			bool Creer(nkentseu::NkWindow *fenetre, float32 ipdMm, const NkVec3f &depart);
			void Detruire();

			// Une image de la boucle XR. Retourne false quand la session se termine.
			bool MettreAJour();

			void ReglerIpd(float32 ipdMm);
			void ChangerIpd(float32 deltaMm) { ReglerIpd(mIpdMm + deltaMm); }
			float32 IpdMm() const noexcept { return mIpdMm; }

			bool PoseValide() const noexcept { return mPoseValide; }
			const Oeil &OeilGauche() const noexcept { return mYeux[0]; }
			const Oeil &OeilDroit() const noexcept { return mYeux[1]; }
			const NkVec3f &CentreTete() const noexcept { return mCentre; }

		private:
			void CalculerYeux(const nkentseu::xr::NkXrView vues[nkentseu::xr::NK_XR_EYE_COUNT]);

			nkentseu::xr::NkXrSession *mSession = nullptr;
			float32 mIpdMm = 63.f;
			bool mPoseValide = false;
			bool mFin = false;
			NkVec3f mCentre{ 0.f, 0.f, 0.f };
			Oeil mYeux[nkentseu::xr::NK_XR_EYE_COUNT];
	};

	// Produit matriciel colonne-majeure (mat[colonne][ligne]).
	NkMat4f Multiplier(const NkMat4f &a, const NkMat4f &b);

} // namespace fournil
