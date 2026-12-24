// =============================================================================
// Trajet.h
// Le trajet de la tête pendant une fournée : la position AU SOL (x, z) à
// chaque image, avec l'heure. Se pencher n'est pas marcher : la hauteur est
// ignorée. Une téléportation compte pour la ligne droite du saut, que l'on
// marcherait dans le vrai fournil.
//
// S3 : enregistrement brut et longueur brute (tremblements de tête compris).
// S4 : le trajet propre. Trois étapes, dans l'ordre :
//   1. le lissage : une position lissée suit la tête avec un petit retard
//      (kTempsLissage), ce qui efface les balancements rapides ;
//   2. le seuil : un point n'est gardé que si la position lissée s'est éloignée
//      de plus de kSeuil du dernier point gardé : se balancer debout à un poste
//      n'ajoute donc rien ;
//   3. l'arrêt : quand la tête n'a plus passé le seuil depuis kTempsArret, sa
//      position est gardée une fois. Sans cela, il manquerait jusqu'à kSeuil à
//      l'aller et autant au retour, à chaque poste.
// La longueur est celle de la ligne qui relie les points gardés, et c'est cette
// ligne que l'on dessine au sol (DessinTrajet.h).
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
			static constexpr float32 kTempsLissage = 0.15f; // secondes
			static constexpr float32 kSeuil = 0.10f;        // mètres
			static constexpr float64 kTempsArret = 1.0;     // secondes
			static constexpr float32 kSaut = 0.50f;         // mètres en une image : une téléportation

			void Demarrer(); // vide le trajet
			void Arreter();  // termine la ligne là où est vraiment la tête
			bool EnCours() const noexcept { return mEnCours; }

			// tete : centre de la tête ; secondes : une horloge qui avance (origine libre).
			void Ajouter(const NkVec3f &tete, float64 secondes);

			uint32 Nombre() const noexcept { return uint32(mPoints.Size()); }
			const PointTrajet &Point(uint32 i) const { return mPoints[i]; }
			float32 LongueurBrute() const noexcept { return mLongueur; }

			// Le trajet propre : les points gardés, et la longueur de leur ligne.
			uint32 NombreGardes() const noexcept { return uint32(mGardes.Size()); }
			const PointTrajet &Garde(uint32 i) const { return mGardes[i]; }
			float32 Longueur() const noexcept { return mLongueurPropre; }
			float64 Duree() const;

		private:
			void Garder(const PointTrajet &p); // ajoute un point à la ligne propre

			NkVector<PointTrajet> mPoints;
			NkVector<PointTrajet> mGardes;
			PointTrajet mLisse;            // la position lissée
			float32 mLongueurPropre = 0.f; // tenue à jour à chaque point gardé
			bool mArretNote = false;       // l'arrêt en cours est déjà gardé
			float64 mDebut = -1.0;
			float32 mLongueur = 0.f; // tenue à jour à chaque point : pas de boucle à chaque image
			bool mEnCours = false;
	};

} // namespace fournil
