// =============================================================================
// SonPlace.h
// Le son placé dans la pièce : le ronflement du four, qui vient du four.
// - Source 3D NKAudio posée devant la porte du four ; l'auditeur suit la tête
//   (position et orientation), à chaque image. Plus on s'éloigne, plus le son
//   baisse ; tourner la tête le fait passer d'une oreille à l'autre.
// - Le son est lu dans data/sons/four.wav s'il existe (enregistrement réel du
//   fournil, extension possible) ; sinon il est synthétisé : un bruit rose
//   (le souffle de la ventilation) et un bourdonnement grave à 100 Hz.
// =============================================================================
#pragma once

#include "NKAudio/NkAudio.h"
#include "NKMath/NKMath.h"

namespace fournil {

	using nkentseu::float32;
	using nkentseu::math::NkVec3f;

	class SonPlace {
		public:
			// position : la source, dans la pièce (mètres).
			bool Demarrer(const NkVec3f &position);
			// Place l'auditeur sur la tête : centre, regard, haut.
			void Ecouter(const NkVec3f &tete, const NkVec3f &regard, const NkVec3f &haut);
			void Arreter();

			const NkVec3f &Position() const noexcept { return mPosition; }
			bool Actif() const noexcept { return mActif; }

		private:
			nkentseu::audio::AudioSample mSouffle{};
			nkentseu::audio::AudioSample mBourdon{};
			nkentseu::audio::AudioHandle mVoixSouffle{};
			nkentseu::audio::AudioHandle mVoixBourdon{};
			NkVec3f mPosition{ 0.f, 0.f, 0.f };
			bool mDepuisFichier = false;
			bool mActif = false;
	};

} // namespace fournil
