// =============================================================================
// Trajet.h
// Le trajet de la tête pendant une fournée : la position AU SOL (x, z) à
// chaque image, avec l'heure. Se pencher n'est pas marcher : la hauteur est
// ignorée. Une téléportation compte pour la ligne droite du saut, que l'on
// marcherait dans le vrai fournil.
//
// S3 : enregistrement brut et longueur brute (tremblements de tête compris).
// S4 : lissage, seuil anti-tremblement, dessin au sol (voir DECISIONS.md).
// =============================================================================
#pragma once

#include "NKContainers/Sequential/NkVector.h"
#include "NKMath/NKMath.h"

namespace fournil {

	using nkentseu::float32;
	using nkentseu::float64;
	using nkentseu::uint32;
	using nkentseu::NkVector;
	using nkentseu::math::NkVec3f;

	struct PointTrajet {
		float32 x = 0.f, z = 0.f; // mètres, repère de la pièce
		float64 t = 0.0;          // secondes depuis le début du trajet
	};

	class Trajet {
		public:
			void Demarrer();                       // vide le trajet
			void Arreter() { mEnCours = false; }
			bool EnCours() const noexcept { return mEnCours; }

			// tete : centre de la tête ; secondes : une horloge qui avance (origine libre).
			void Ajouter(const NkVec3f &tete, float64 secondes);

			uint32 Nombre() const noexcept { return uint32(mPoints.Size()); }
			const PointTrajet &Point(uint32 i) const { return mPoints[i]; }
			float32 LongueurBrute() const noexcept { return mLongueur; }
			float64 Duree() const;

		private:
			NkVector<PointTrajet> mPoints;
			float64 mDebut = -1.0;
			float32 mLongueur = 0.f; // tenue à jour à chaque point : pas de boucle à chaque image
			bool mEnCours = false;
	};

} // namespace fournil
