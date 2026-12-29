// =============================================================================
// Reseau.cpp
// =============================================================================
#include "Reseau.h"

#include "NKContainers/Utilities/NkSort.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFile.h"
#include "NKLogger/NkLog.h"
#include "NKNetwork/Protocol/NkBitStream.h"
#include "NKNetwork/Transport/NkSocket.h"
#include "NKTime/NkSystemClock.h"

namespace fournil {

	using namespace nkentseu::net;
	using nkentseu::uint8;

	namespace {

		// Le paquet : signature, rôle, séquence, heure d'envoi, centre, regard, haut ;
		// depuis S5 : mon lancement, mon horloge, puis ce que je renvoie à l'autre (son
		// lancement, son horloge, l'attente ici). Signature changée : un programme de S4
		// et un programme de S5 ne se comprennent pas, il faut la même version des deux côtés.
		constexpr uint32 kSignature = 0x46524E32u; // « FRN2 »
		constexpr uint32 kTaille = 4 + 1 + 4 + 8 + 3 * 12 + 4 + 8 + 4 + 8 + 4;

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
		mAllersRetours.Clear();
		mLancement = uint32(nkentseu::NkSystemClock::UnixMilliseconds());
		mLancementAutre = 0;
		mHorlogeAutre = mArriveeAutre = 0;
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
		EcrireLatence();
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
		const uint64 maintenant = Microsecondes();
		e.WriteU32(mLancement);
		e.WriteU64(maintenant);
		e.WriteU32(mLancementAutre);
		e.WriteU64(mHorlogeAutre);
		e.WriteU32(mArriveeAutre != 0 ? uint32(maintenant - mArriveeAutre) : 0u);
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
			const uint32 lancement = l.ReadU32();
			const uint64 horloge = l.ReadU64();
			const uint32 lancementRenvoye = l.ReadU32();
			const uint64 horlogeRenvoyee = l.ReadU64();
			const uint32 attente = l.ReadU32();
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
			const uint64 lu = Microsecondes();
			mLancementAutre = lancement;
			mHorlogeAutre = horloge;
			mArriveeAutre = lu;
			// L'autre me renvoie-t-il une heure de CE lancement ? Alors l'aller-retour est juste.
			if (lancementRenvoye == mLancement && horlogeRenvoyee != 0 && horlogeRenvoyee + attente <= lu &&
				mAllersRetours.Size() < kLatencesMax) {
				mAllersRetours.PushBack(float64(lu - horlogeRenvoyee - attente) / 1000.0);
			}
			suivi = true;
			++mRecues;
		}
	}

	uint64 Reseau::Microsecondes() const {
		return uint64(mHorloge.Elapsed().ToSeconds() * 1e6) + 1u; // jamais 0 : 0 veut dire « jamais »
	}

	void Reseau::EcrireLatence() const {
		nkentseu::NkVector<float64> v = mAllersRetours;
		const uint32 n = uint32(v.Size());
		if (n == 0) {
			logger.Info("[latence] aucun aller-retour mesure");
			return;
		}
		nkentseu::NkSort(v.Begin(), v.End());
		float64 somme = 0.0;
		for (uint32 i = 0; i < n; ++i) somme += v[i];
		const float64 mediane = (n & 1u) ? v[n / 2] : 0.5 * (v[n / 2 - 1] + v[n / 2]);
		const nkentseu::NkSystemDateTime d = nkentseu::NkSystemClock::LocalNow();
		// L'adresse de l'autre n'est pas écrite : le fichier va dans un dépôt public.
		const NkString texte = NkString::Format(
			"Latence, %02d/%02d/%04d %02d:%02d - role %s, %s\n"
			"aller-retour (ms) : mediane %.2f, moyenne %.2f, min %.2f, 95 %% sous %.2f, max %.2f (%u mesures)\n"
			"aller simple estime, la moitie de la mediane (ms) : %.2f\n"
			"poses : %u envoyees, %u recues, %u jetees\n\n",
			d.day, d.month, d.year, d.hour, d.minute, mRole == RoleReseau::GUIDE ? "guide" : "servie",
			mLien != nullptr && mLien->autre.IsLoopback() ? "MEME MACHINE (boucle locale)" : "autre machine", mediane,
			somme / float64(n), v[0], v[(n - 1) * 95 / 100], v[n - 1], n, mediane * 0.5, mSequence, mRecues, mJetees);
		logger.Infof("[latence] %s", texte.CStr());
		if (mFichierLatence.Empty()) return;
		nkentseu::NkDirectory::Create("mesures");
		(void)nkentseu::NkFile::AppendAllText(mFichierLatence.CStr(), texte.CStr());
	}

	bool Reseau::Autre(PoseTete &pose) const {
		if (mLien == nullptr || !mPresent) return false;
		pose = mAutre;
		return true;
	}

} // namespace fournil
