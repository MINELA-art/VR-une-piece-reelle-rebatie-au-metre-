// =============================================================================
// Fournee.h
// La fournée : une suite de postes lue dans data/fournee.txt, que la personne
// servie peut modifier sans programmer (un poste par ligne, dans l'ordre).
//
// Chaque poste est le nom d'un meuble de data/arrangement.txt (petrin, table,
// etagere, four, bac). La fournée dit sur le panneau où aller ; le poste est
// validé quand la tête arrive à moins de kRayonArrivee du meuble (mesuré au
// sol, depuis le bord du meuble), puis on passe au suivant.
// =============================================================================
#pragma once

#include "Objets.h"

namespace fournil {

	struct Poste {
		NkString nom;        // nom du meuble (colonne 1 de arrangement.txt)
		float32 duree = 0.f; // secondes passées au poste (lue, servira en S4/S5)
		int32 objet = -1;    // indice du meuble dans Objets::Liste()
	};

	class Fournee {
		public:
			static constexpr float32 kRayonArrivee = 0.60f; // mètres, depuis le bord du meuble

			// Lit le fichier et relie chaque poste à son meuble. Faux si le fichier
			// manque, est vide ou nomme un meuble inconnu.
			bool Charger(const char *chemin, const Objets &objets);

			// Repart du premier poste.
			void Recommencer();

			// À chaque image : valide le poste courant si la tête y est arrivée.
			// Rend vrai à l'image où un poste est validé.
			bool MettreAJour(const NkVec3f &tete, const Objets &objets);

			bool Finie() const noexcept { return mCourant >= mPostes.Size(); }
			uint32 Courant() const noexcept { return uint32(mCourant); }
			uint32 Nombre() const noexcept { return uint32(mPostes.Size()); }

			// La ligne à afficher sur le panneau (ASCII : la police par défaut n'a
			// pas d'accents), par exemple « Poste 2/5 : allez vers la table ».
			NkString Consigne(const Objets &objets) const;

			// Distance au sol entre la tête et le bord du meuble du poste courant.
			float32 DistanceAuPoste(const NkVec3f &tete, const Objets &objets) const;

		private:
			NkVector<Poste> mPostes;
			nkentseu::usize mCourant = 0;
	};

} // namespace fournil
