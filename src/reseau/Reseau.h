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
// - S5, la latence : deux machines n'ont pas la même heure, à quelques dizaines
//   de millisecondes près ; soustraire l'heure d'envoi de l'heure d'arrivée ne
//   voudrait rien dire. On mesure donc l'aller-retour avec une seule horloge :
//   chaque paquet renvoie l'heure du dernier paquet reçu de l'autre et le temps
//   qu'il a attendu ici. Aller-retour = maintenant - heure renvoyée - attente.
//   Le programme lit le réseau une fois par image : l'aller-retour comprend
//   donc jusqu'à une image d'attente de chaque côté. C'est le retard que voit
//   vraiment la personne, pas celui du câble.
//
// Les en-têtes de NKNetwork (et de Windows) restent dans Reseau.cpp.
// =============================================================================
#pragma once

#include "NKContainers/Sequential/NkVector.h"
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
	using nkentseu::uint64;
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
			// Où ajouter le résultat en fin de lancement (vide : le journal seulement).
			void MesurerLatence(const NkString &fichier) { mFichierLatence = fichier; }
			uint32 Envoyees() const noexcept { return mSequence; }
			uint32 Recues() const noexcept { return mRecues; }
			uint32 Jetees() const noexcept { return mJetees; }

		private:
			void Envoyer(const PoseTete &moi);
			void Recevoir(float64 maintenant);
			uint64 Microsecondes() const;
			void EcrireLatence() const;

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

			// Latence (S5)
			static constexpr uint32 kLatencesMax = 100000; // près d'une heure à 30 par seconde
			NkString mFichierLatence;
			nkentseu::NkVector<float64> mAllersRetours; // ms
			uint32 mLancement = 0;         // distingue ce lancement d'un lancement précédent
			uint32 mLancementAutre = 0;
			uint64 mHorlogeAutre = 0;      // horloge de l'autre, dans son dernier paquet (µs)
			uint64 mArriveeAutre = 0;      // quand je l'ai lu, à mon horloge (µs) ; 0 = jamais
			PoseTete mAutre;
	};

} // namespace fournil
