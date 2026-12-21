// =============================================================================
// Reseau.cpp
// =============================================================================
#include "Reseau.h"

#include "NKLogger/NkLog.h"
#include "NKNetwork/Protocol/NkBitStream.h"
#include "NKNetwork/Transport/NkSocket.h"
#include "NKTime/NkSystemClock.h"

namespace fournil {

	using namespace nkentseu::net;
	using nkentseu::uint64;
	using nkentseu::uint8;

	namespace {

		// Le paquet : signature, rôle, séquence, heure d'envoi, centre, regard, haut.
		constexpr uint32 kSignature = 0x46524E31u; // « FRN1 »
		constexpr uint32 kTaille = 4 + 1 + 4 + 8 + 3 * 12;

		// Un nombre raisonnable (ni NaN, ni infini, ni hors de la pièce).
		bool Raisonnable(const NkVec3f &v, float32 max) {
			return v.x >= -max && v.x <= max && v.y >= -max && v.y <= max && v.z >= -max && v.z <= max;
		}

		void Ecrire(NkBitWriter &e, const NkVec3f &v) {
			e.WriteF32(v.x);
			e.WriteF32(v.y);
			e.WriteF32(v.z);
		}

		NkVec3f Lire(NkBitReader &l) {
			const float32 x = l.ReadF32();
			const float32 y = l.ReadF32();
			const float32 z = l.ReadF32();
			return NkVec3f(x, y, z);
		}

	} // namespace

	struct Reseau::Lien {
		NkSocket socket;
		NkAddress autre;
	};

	bool Reseau::Demarrer(RoleReseau role, const NkString &pair, uint16 port) {
		Arreter();
		if (role == RoleReseau::AUCUN) return false;
		if (port == 0 || port == 65535) {
			logger.Errorf("[reseau] port %u impossible (1 a 65534)", uint32(port));
			return false;
		}
		const uint16 monPort = role == RoleReseau::GUIDE ? port : uint16(port + 1);
		const uint16 sonPort = role == RoleReseau::GUIDE ? uint16(port + 1) : port;

		if (NkSocket::PlatformInit() != NkNetResult::NK_NET_OK) {
			logger.Error("[reseau] NKNetwork ne demarre pas");
			return false;
		}
		Lien *lien = new Lien;
		lien->autre = NkAddress(pair.CStr(), sonPort);
		// Sur la même machine, on n'écoute que la boucle locale : rien n'est
		// ouvert vers l'extérieur.
		const NkAddress moi = lien->autre.IsLoopback() ? NkAddress::Loopback(monPort) : NkAddress::Any(monPort);
		NkNetResult r = lien->autre.IsValid() ? lien->socket.Create(moi, NkSocket::Type::NK_UDP) : NkNetResult::NK_NET_INVALID_ARG;
		if (r == NkNetResult::NK_NET_OK) r = lien->socket.SetNonBlocking(true);
		if (r != NkNetResult::NK_NET_OK) {
			logger.Errorf("[reseau] %s vers %s:%u : %s", moi.ToString().CStr(), pair.CStr(), uint32(sonPort),
						  NkNetResultStr(r));
			delete lien;
			NkSocket::PlatformShutdown();
			return false;
		}
		mLien = lien;
		mRole = role;
		mSequence = mRecues = mJetees = mSequenceRecue = 0;
		mPresent = false;
		mDerniereReception = -1e9;
		mProchainEnvoi = 0.0;
		(void)mHorloge.Reset();
		logger.Infof("[reseau] %s : j'ecoute %s, j'envoie a %s, %.0f poses/s",
					 role == RoleReseau::GUIDE ? "guide" : "servie", moi.ToString().CStr(),
					 lien->autre.ToString().CStr(), kEnvoisParSeconde);
		return true;
	}

	void Reseau::Arreter() {
		if (mLien == nullptr) return;
		logger.Infof("[reseau] fin : %u poses envoyees, %u recues, %u jetees", mSequence, mRecues, mJetees);
		delete mLien;
		mLien = nullptr;
		NkSocket::PlatformShutdown();
	}

	void Reseau::MettreAJour(const PoseTete &moi) {
		if (mLien == nullptr) return;
		const float64 maintenant = mHorloge.Elapsed().ToSeconds();
		if (maintenant >= mProchainEnvoi) {
			Envoyer(moi);
			// L'échéance avance d'une période, pas de « maintenant » : la cadence
			// reste de 30 par seconde en moyenne. Après une longue pause, on repart.
			mProchainEnvoi += 1.0 / kEnvoisParSeconde;
			if (mProchainEnvoi < maintenant) mProchainEnvoi = maintenant;
		}
		Recevoir(maintenant);

		const bool present = maintenant - mDerniereReception <= kSilenceMax;
		if (present != mPresent) {
			mPresent = present;
			logger.Infof("[reseau] l'autre tete est %s", present ? "la" : "partie (plus de pose recue)");
		}
	}

	void Reseau::Envoyer(const PoseTete &moi) {
		uint8 tampon[kTaille];
		NkBitWriter e(tampon, kTaille);
		e.WriteU32(kSignature);
		e.WriteU8(uint8(mRole));
		e.WriteU32(++mSequence);
		e.WriteU64(uint64(nkentseu::NkSystemClock::UnixMilliseconds()));
		Ecrire(e, moi.centre);
		Ecrire(e, moi.regard);
		Ecrire(e, moi.haut);
		// Un envoi refusé n'est pas grave : la pose suivante part dans 33 ms.
		if (!e.IsOverflowed()) (void)mLien->socket.SendTo(tampon, e.BytesWritten(), mLien->autre);
	}

	void Reseau::Recevoir(float64 maintenant) {
		bool suivi = mPresent; // je suis déjà sa séquence
		// Borné : un flot de paquets ne doit pas bloquer l'image.
		for (int i = 0; i < 64; ++i) {
			uint8 tampon[kNkMaxPacketSize];
			uint32 taille = 0;
			NkAddress source;
			if (mLien->socket.RecvFrom(tampon, sizeof(tampon), taille, source) != NkNetResult::NK_NET_OK || taille == 0) {
				return;
			}
			if (taille != kTaille || source != mLien->autre) {
				++mJetees;
				continue;
			}
			NkBitReader l(tampon, taille);
			const uint32 signature = l.ReadU32();
			const uint32 role = l.ReadU8();
			const uint32 sequence = l.ReadU32();
			const int64 heure = int64(l.ReadU64());
			PoseTete p;
			p.centre = Lire(l);
			p.regard = Lire(l);
			p.haut = Lire(l);
			// Une pose plus vieille que la dernière reçue est jetée, sauf si
			// l'autre s'était tu : il a pu être relancé, et repartir de 1.
			const bool nouvelle = !suivi || nkentseu::int32(sequence - mSequenceRecue) > 0;
			if (signature != kSignature || role == uint32(mRole) || !nouvelle || !Raisonnable(p.centre, 100.f) ||
				!Raisonnable(p.regard, 1.01f) || !Raisonnable(p.haut, 1.01f)) {
				++mJetees;
				continue;
			}
			mAutre = p;
			mSequenceRecue = sequence;
			mHeureEnvoiRecue = heure;
			mDerniereReception = maintenant;
			suivi = true;
			++mRecues;
		}
	}

	bool Reseau::Autre(PoseTete &pose) const {
		if (mLien == nullptr || !mPresent) return false;
		pose = mAutre;
		return true;
	}

} // namespace fournil
