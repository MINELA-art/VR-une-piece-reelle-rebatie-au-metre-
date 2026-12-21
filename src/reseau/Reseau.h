// =============================================================================
// Reseau.h
// Deux personnes dans le même fournil (PJ-4067) : chaque instance du programme
// envoie la pose de sa tête à l'autre, et reçoit la sienne. Kit NKNetwork.
//
// - UDP, de pair à pair, sans serveur : le rôle « guide » écoute sur le port P,
//   le rôle « servie » sur P + 1, et chacun envoie à l'autre (DECISIONS.md, S4).
// - 30 poses par seconde. Une pose perdue n'est pas renvoyée : la suivante,
//   33 ms plus tard, la remplace.
// - Chaque paquet porte un numéro de séquence (une pose plus vieille que la
//   dernière reçue est jetée) et son heure d'envoi (pour la latence, S5).
//
// Les en-têtes de NKNetwork (et de Windows) restent dans Reseau.cpp.
// =============================================================================
#pragma once

#include "NKContainers/String/NkString.h"
#include "NKMath/NKMath.h"
#include "NKTime/NkChrono.h"

namespace fournil {

	using nkentseu::float32;
	using nkentseu::float64;
	using nkentseu::int64;
	using nkentseu::NkString;
	using nkentseu::uint16;
	using nkentseu::uint32;
	using nkentseu::math::NkVec3f;

	enum class RoleReseau : uint32 { AUCUN = 0, GUIDE = 1, SERVIE = 2 };

	// La pose d'une tête, dans le repère de la pièce (mètres, vecteurs unitaires).
	struct PoseTete {
		NkVec3f centre{ 0.f, 0.f, 0.f };
		NkVec3f regard{ 0.f, 0.f, -1.f };
		NkVec3f haut{ 0.f, 1.f, 0.f };
	};

	class Reseau {
		public:
			static constexpr float64 kEnvoisParSeconde = 30.0;
			static constexpr float64 kSilenceMax = 1.0; // s sans pose : l'autre n'est plus là

			Reseau() = default;
			~Reseau() { Arreter(); }
			Reseau(const Reseau &) = delete;
			Reseau &operator=(const Reseau &) = delete;

			// pair : adresse IPv4 de l'autre. port : celui du guide.
			bool Demarrer(RoleReseau role, const NkString &pair, uint16 port);
			void Arreter();
			bool Actif() const noexcept { return mLien != nullptr; }

			// Une fois par image : envoie ma pose si c'est l'heure, lit les paquets reçus.
			void MettreAJour(const PoseTete &moi);

			// La dernière pose reçue de l'autre ; faux s'il se tait depuis kSilenceMax.
			bool Autre(PoseTete &pose) const;

			// Heure d'envoi de la dernière pose reçue (ms, UTC, horloge de l'autre).
			int64 HeureEnvoiRecue() const noexcept { return mHeureEnvoiRecue; }
			uint32 Envoyees() const noexcept { return mSequence; }
			uint32 Recues() const noexcept { return mRecues; }
			uint32 Jetees() const noexcept { return mJetees; }

		private:
			void Envoyer(const PoseTete &moi);
			void Recevoir(float64 maintenant);

			struct Lien; // le socket et l'adresse de l'autre (NKNetwork)
			Lien *mLien = nullptr;
			RoleReseau mRole = RoleReseau::AUCUN;
			nkentseu::NkChrono mHorloge;
			float64 mProchainEnvoi = 0.0;
			float64 mDerniereReception = -1e9;
			uint32 mSequence = 0;          // numéro de ma dernière pose envoyée
			uint32 mSequenceRecue = 0;
			int64 mHeureEnvoiRecue = 0;    // heure d'envoi de la dernière pose reçue (ms, UTC)
			uint32 mRecues = 0;
			uint32 mJetees = 0;            // en retard, ou paquet étranger
			bool mPresent = false;
			PoseTete mAutre;
	};

} // namespace fournil
