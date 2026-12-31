// =============================================================================
// Sauvegarde.h (S5, William)
// La pièce se garde : la place de chaque meuble s'écrit dans un fichier, et se
// relit au lancement suivant.
//
// Fichier data/arrangement_garde.txt, un meuble par ligne :
//   <nom> <x cm> <z cm> <rotation : 0, 90, 180 ou 270>
// Il ne contient que les places. Les formes, les libellés et l'arrangement
// d'origine restent dans data/arrangement.txt, qui n'est jamais modifié : on
// peut donc toujours revenir au départ.
//
// Un fichier abîmé ou impossible (meuble hors de la pièce, deux meubles l'un
// dans l'autre) est refusé en entier : la pièce reste comme elle était.
// =============================================================================
#pragma once

#include "Objets.h"
#include "Piece.h"

namespace fournil {

	class Sauvegarde {
		public:
			static constexpr const char *kNomFichier = "data/arrangement_garde.txt";
			// Les cotes sont écrites au millimètre : deux meubles collés peuvent se
			// recouvrir d'autant une fois relus, ce n'est pas une erreur.
			static constexpr float32 kJeu = 0.002f; // mètres

			// Écrire et relire un autre fichier (l'essai, EssaiGarde.h).
			void ChoisirFichier(const NkString &chemin) { mFichier = chemin; }

			// Retient les places d'origine ; à appeler juste après Objets::Charger.
			void RetenirOrigine(const Objets &objets);

			// Écrit les places, relit le fichier écrit et note au journal le plus
			// grand écart. L'ancien fichier n'est remplacé que si la relecture est bonne.
			bool Garder(const Objets &objets, const Cotes &cotes);

			// Remet les meubles aux places gardées. Faux si rien n'est gardé ou si le
			// fichier est refusé ; les meubles n'ont alors pas bougé.
			bool Recharger(Objets &objets, const Cotes &cotes);

			// Remet les meubles aux places de data/arrangement.txt.
			void RevenirOrigine(Objets &objets) const;

			// Vrai si une pièce a déjà été gardée.
			bool Existe() const;

			// Ce qui vient de se passer, pour le panneau (sans accents).
			const NkString &Message() const noexcept { return mMessage; }

		private:
			struct Place {
				NkVec3f position{ 0.f, 0.f, 0.f };
				int32 quartsDeTour = 0;
			};

			NkString Chemin() const;
			bool Lire(const NkString &chemin, NkVector<Objet> &meubles, const Cotes &cotes) const;
			static bool Possible(const NkVector<Objet> &meubles, const Cotes &cotes);
			static float32 PlusGrandEcart(const NkVector<Objet> &a, const NkVector<Objet> &b);

			NkVector<Place> mOrigine; // même ordre que Objets::Liste()
			NkString mFichier; // vide : kNomFichier, à côté de data/arrangement.txt
			NkString mMessage;
	};

} // namespace fournil
