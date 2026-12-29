// =============================================================================
// Sauvegarde.h
// La pièce se garde (S5) : l'arrangement des meubles s'enregistre dans un
// fichier et se recharge, à la demande (G, L) et au lancement suivant.
//
// - Le fichier gardé est à côté de data/arrangement.txt et a le même format :
//   la personne servie peut le lire et le corriger dans un éditeur de texte.
//   data/arrangement.txt, le fournil tel qu'il est, n'est jamais modifié.
// - Seule la place des meubles mobiles est relue. Le four et le pétrin sont
//   fixes : ce que dit le fichier gardé à leur sujet est ignoré.
// - Tout ou rien : si une ligne est illisible, si un meuble sort de la pièce
//   ou en chevauche un autre, rien ne bouge et le message dit pourquoi.
// =============================================================================
#pragma once

#include "Objets.h"
#include "Piece.h"

namespace fournil {

	class Sauvegarde {
		public:
			// Retient la place d'origine des meubles. fichier : où garder (vide =
			// data/arrangement_garde.txt, à côté de l'arrangement d'origine).
			void Preparer(const Objets &objets, const NkString &fichier);

			bool Existe() const;
			const NkString &Fichier() const noexcept { return mFichier; }

			// Chacune rend dans « message » une phrase pour le panneau.
			bool Garder(const Objets &objets, NkString &message) const;
			bool Recharger(Objets &objets, const Cotes &cotes, NkString &message) const;
			void Origine(Objets &objets, NkString &message) const;

			// L'essai de --essai-garde 1 : déplace les meubles mobiles, garde,
			// remet l'origine, recharge et compare ; puis vérifie que des fichiers
			// faux sont refusés. Vrai si tout est juste. Le résultat va au journal.
			bool Essayer(Objets &objets, const Cotes &cotes) const;

		private:
			struct Place {
				NkVec3f position{ 0.f, 0.f, 0.f };
				int32 quarts = 0;
			};
			static void Relever(const Objets &objets, NkVector<Place> &places);
			static void Appliquer(const NkVector<Place> &places, Objets &objets);
			// Faux, avec la raison, si un meuble sort de la pièce ou en chevauche un autre.
			static bool Possible(const Objets &objets, const Cotes &cotes, NkString &raison);

			NkString mFichier;
			NkVector<Place> mOrigine; // dans l'ordre d'Objets::Liste()
	};

} // namespace fournil
