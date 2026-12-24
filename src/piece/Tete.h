// =============================================================================
// Tete.h
// La tête et les deux yeux, dans le simulateur NKXR (aucun casque).
// - Pose de la tête prédite pour l'instant d'affichage (WaitFrame).
// - Écart interpupillaire (IPD) réglable : les deux yeux sont replacés de
//   part et d'autre du centre de la tête, à ±IPD/2 sur l'axe droit de la tête.
// - Chaque œil a sa propre matrice de vue et sa propre projection, construite
//   depuis son champ de vision (frustum asymétrique, NkXrProjectionFromFov).
// - Téléportation : un décalage au sol (x, z) s'ajoute à la pose du
//   simulateur ; la tête est portée d'un coup au point visé.
// - Actions XR : GRAB (saisir/poser) et SELECT (téléporter), liées par le
//   backend au matériel ; le clavier reste le chemin du simulateur.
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

			// Prediction de pose (S2, William) : vrai = la pose predite pour
			// l'instant ou l'image s'affichera ; faux = la pose de l'image d'avant.
			void ReglerPrediction(bool active) { mPrediction = active; }
			bool Prediction() const noexcept { return mPrediction; }
			void ChangerIpd(float32 deltaMm) { ReglerIpd(mIpdMm + deltaMm); }
			float32 IpdMm() const noexcept { return mIpdMm; }

			// Porte la tête au-dessus du point du sol « cible » (x, z).
			void Teleporter(const NkVec3f &cible);

			// Fronts des actions XR de cette image (vrais une seule image).
			bool ActionSaisir() const noexcept { return mActionSaisir; }
			bool ActionTeleporter() const noexcept { return mActionTeleporter; }

			bool PoseValide() const noexcept { return mPoseValide; }
			// Direction du regard (unitaire), repère de la pièce.
			const NkVec3f &Regard() const noexcept { return mRegard; }
			// Direction du haut de la tête (unitaire), repère de la pièce.
			const NkVec3f &Haut() const noexcept { return mHaut; }
			const Oeil &OeilGauche() const noexcept { return mYeux[0]; }
			const Oeil &OeilDroit() const noexcept { return mYeux[1]; }
			// Une seule vue, depuis le centre de la tête (--yeux 1). Même champ
			// vertical qu'un œil ; « elargir » = largeur de la vue / largeur de la
			// zone d'un œil, pour que l'image ne soit pas étirée.
			Oeil OeilCentre(float32 elargir) const;
			const NkVec3f &CentreTete() const noexcept { return mCentre; }

		private:
			void CalculerYeux(const nkentseu::xr::NkXrView vues[nkentseu::xr::NK_XR_EYE_COUNT]);

			void LireActions();

			nkentseu::xr::NkXrSession *mSession = nullptr;
			nkentseu::xr::NkXrActionSet mActions;
			nkentseu::xr::NkXrActionHandle mActSaisir = nkentseu::xr::NK_XR_ACTION_INVALID;
			nkentseu::xr::NkXrActionHandle mActTeleporter = nkentseu::xr::NK_XR_ACTION_INVALID;
			bool mActionSaisir = false;
			bool mActionTeleporter = false;
			NkVec3f mDecalage{ 0.f, 0.f, 0.f };
			nkentseu::math::NkQuatf mOrientation{};
			NkVec3f mRegard{ 0.f, 0.f, -1.f };
			NkVec3f mHaut{ 0.f, 1.f, 0.f };
			float32 mIpdMm = 63.f;
			bool mPoseValide = false;
			bool mPoseNotee = false; // dernier état écrit dans le journal
			bool mFin = false;
			bool mPrediction = true;
			bool mTempsAvantConnu = false;
			// Mesure S2 (William) : ecart entre la pose utilisee et la pose a l'instant d'affichage
			uint32 mEcartImages = 0;   // images mesurees
			uint32 mTeteBouge = 0;     // images ou la tete a bouge depuis l'image d'avant
			uint32 mEcartNonNul = 0;   // images ou l'ecart n'est pas nul
			double mEcartMm = 0.0, mEcartDeg = 0.0, mEcartMmMax = 0.0, mEcartDegMax = 0.0;
			bool mPoseAvantConnue = false;
			NkVec3f mCentreAvant{ 0.f, 0.f, 0.f };
			NkVec3f mRegardAvant{ 0.f, 0.f, -1.f };
			decltype(nkentseu::xr::NkXrFrameState::predictedDisplayTime) mTempsAvant{}; // instant d'affichage de l'image d'avant
			NkVec3f mCentre{ 0.f, 0.f, 0.f };
			Oeil mYeux[nkentseu::xr::NK_XR_EYE_COUNT];
	};

	// Produit matriciel colonne-majeure (mat[colonne][ligne]).
	NkMat4f Multiplier(const NkMat4f &a, const NkMat4f &b);

} // namespace fournil
