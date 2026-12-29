// =============================================================================
// Piece.h
// La pièce vide aux cotes de docs/PIECE.md : sol, murs, plafond, porte,
// deux fenêtres (murs gauche et droit), et une règle d'un mètre posée au sol. Les cotes sont lues dans
// data/piece.txt (centimètres) et converties en mètres : 1 m dans la scène
// = 1 m dans le fournil.
//
// Repère (convention NKXR) : X vers le mur droit, Y vers le haut, -Z vers le
// mur du fond. Intérieur : x ∈ [0, L], y ∈ [0, H], z ∈ [-l, 0].
// =============================================================================
#pragma once

#include "NKMath/NKMath.h"
#include "NKContainers/Sequential/NkVector.h"

namespace fournil {

	using nkentseu::float32;
	using nkentseu::uint32;
	using nkentseu::uint8;
	using nkentseu::NkVector;
	using nkentseu::math::NkVec3f;

	// Cotes en mètres.
	struct Cotes {
		float32 solLongueur = 0.f;
		float32 solLargeur = 0.f;
		float32 plafondHauteur = 0.f;
		float32 epaisseurMur = 0.10f;

		float32 porteLargeur = 0.f;
		float32 porteHauteur = 0.f;
		float32 porteDepuisMurGauche = -1.f;

		float32 fenetreLargeur = 0.f;
		float32 fenetreHauteur = 0.f;
		float32 fenetreAllege = 0.f;
		float32 fenetreDepuisMurPorte = -1.f;

		// Le carrelage des murs (S5) ; 0 = pas de carrelage.
		float32 carreauLargeur = 0.f;
		float32 carreauHauteur = 0.f;
		float32 carrelageHauteur = 0.f;

		float32 ipdMm = 63.f;
	};

	enum class Role : uint8 {
		SOL,
		MUR,
		PLAFOND,
		REGLE,
		GRADUATION,
	};

	// Boîte alignée sur les axes : la brique de toute la géométrie.
	struct Boite {
		NkVec3f min{ 0.f, 0.f, 0.f };
		NkVec3f max{ 0.f, 0.f, 0.f };
		Role role = Role::MUR;
	};

	// Une cote comparée : mesure du fournil et valeur relue dans la scène.
	struct Ecart {
		const char *nom = "";
		float32 mesureCm = 0.f;
		float32 sceneCm = 0.f;
		float32 EcartCm() const noexcept {
			const float32 e = sceneCm - mesureCm;
			return e < 0.f ? -e : e;
		}
	};

	class Piece {
		public:
			static constexpr float32 kToleranceCm = 2.f;

			// Lit les cotes (centimètres). Cherche le fichier depuis le dossier
			// courant puis en remontant de trois dossiers.
			bool Charger(const char *chemin);
			void Construire();

			// Relit les cotes dans la géométrie construite. Retourne le nombre
			// de cotes hors tolérance.
			uint32 Verifier(NkVector<Ecart> &sortie) const;

			const NkVector<Boite> &Boites() const noexcept { return mBoites; }
			const Cotes &LesCotes() const noexcept { return mCotes; }

		private:
			// Mur le long de X (axeX = true) ou de Z, percé d'au plus une
			// ouverture [u0, u1] × [v0, v1] (u le long du mur, v la hauteur).
			void MurAvecOuverture(bool axeX, float32 debut, float32 fin, float32 epais0, float32 epais1,
								  bool ouverture, float32 u0, float32 u1, float32 v0, float32 v1,
								  int *indexGauche, int *indexDroite, int *indexHaut, int *indexBas);
			uint32 Ajouter(const NkVec3f &a, const NkVec3f &b, Role role);

			Cotes mCotes;
			NkVector<Boite> mBoites;

			int mSol = -1;
			int mPlafond = -1;
			int mRegle = -1;
			int mPorteGauche = -1;
			int mPorteDroite = -1;
			int mPorteLinteau = -1;
			// Une fenêtre par mur latéral : [0] mur gauche, [1] mur droit.
			int mFenetreAvant[2] = { -1, -1 };
			int mFenetreArriere[2] = { -1, -1 };
			int mFenetreHaut[2] = { -1, -1 };
			int mFenetreBas[2] = { -1, -1 };
	};

} // namespace fournil
