// =============================================================================
// Interaction.h
// Saisir, déplacer et poser les meubles ; se déplacer par téléportation.
//
// Le regard de la tête sert de rayon de visée (dans le simulateur, la souris
// tourne la tête) :
// - saisir / poser : le meuble visé est saisi, il suit le point du sol visé,
//   puis il est posé là où l'on regarde. Un meuble fixe (four, pétrin) refuse
//   d'être saisi ; une place déjà occupée refuse le meuble.
// - tourner : le meuble tenu tourne d'un quart de tour.
// - téléporter : la tête est portée au point du sol visé (voir DECISIONS.md).
// =============================================================================
#pragma once

#include "Objets.h"
#include "Piece.h"
#include "Tete.h"

namespace fournil {

	// Les intentions de l'utilisateur pour cette image (fronts : vrai une
	// seule image par appui).
	struct Commandes {
		bool saisir = false;
		bool tourner = false;
		bool teleporter = false;
	};

	class Interaction {
		public:
			static constexpr float32 kPorteeVisee = 8.f;    // mètres
			static constexpr float32 kMargeMur = 0.25f;     // la tête reste à 25 cm des murs

			// oeil, regard : origine et direction (unitaire) du rayon de visée.
			void MettreAJour(const NkVec3f &oeil, const NkVec3f &regard, const Commandes &commandes, Objets &objets,
							 const Cotes &cotes, Tete &tete);

			int32 Vise() const noexcept { return mVise; }
			int32 Tenu() const noexcept { return mTenu; }
			bool PlaceLibre() const noexcept { return mPlaceLibre; }
			bool SolVise() const noexcept { return mSolVise; }
			const NkVec3f &PointSol() const noexcept { return mPointSol; }

			// Dernière consigne ou dernier refus, pour le panneau (vide sinon).
			const NkString &Message() const noexcept { return mMessage; }
			// Un message venu d'ailleurs (la pièce gardée, rechargée...).
			void Annoncer(const char *texte) { Dire(texte); }
			uint32 Teleportations() const noexcept { return mTeleportations; }

		private:
			void Saisir(Objets &objets);
			void Poser(Objets &objets);
			bool Chevauche(const Objets &objets, int32 indice, const NkVec3f &centre) const;
			void Dire(const char *texte);

			int32 mVise = -1;
			int32 mTenu = -1;
			NkVec3f mDepartTenu{ 0.f, 0.f, 0.f };
			int32 mQuartsDepart = 0;
			bool mPlaceLibre = true;
			bool mSolVise = false;
			NkVec3f mPointSol{ 0.f, 0.f, 0.f };
			NkString mMessage;
			uint32 mTeleportations = 0;
	};

} // namespace fournil
