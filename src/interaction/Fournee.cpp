// =============================================================================
// Fournee.cpp
// =============================================================================
#include "Fournee.h"

#include "NKLogger/NkLog.h"
#include "NKMath/NkFunctions.h"

namespace fournil {

	namespace {

		bool EstBlanc(char c) { return c == ' ' || c == '\t' || c == '\r'; }

		// Lit le mot qui commence en p (après les blancs) ; avance p après lui.
		NkString Mot(const char *&p) {
			while (*p && *p != '\n' && EstBlanc(*p)) ++p;
			NkString mot;
			while (*p && *p != '\n' && !EstBlanc(*p)) mot += *p++;
			return mot;
		}

		// Entier positif simple ; 0 si ce n'est pas un nombre.
		float32 Secondes(const NkString &mot) {
			float32 v = 0.f;
			for (nkentseu::usize i = 0; i < mot.Length(); ++i) {
				if (mot[i] < '0' || mot[i] > '9') return 0.f;
				v = v * 10.f + float32(mot[i] - '0');
			}
			return v;
		}

	} // namespace

	bool Fournee::Charger(const char *chemin, const Objets &objets) {
		mPostes.Clear();
		NkString texte;
		if (!LireFichierTexte(chemin, texte)) {
			logger.Errorf("[fournee] fichier introuvable : %s", chemin);
			return false;
		}
		const char *p = texte.CStr();
		uint32 numeroLigne = 0;
		while (*p) {
			++numeroLigne;
			const NkString nom = Mot(p);
			if (nom.Length() > 0 && nom[0] != '#') {
				Poste poste;
				poste.nom = nom;
				poste.duree = Secondes(Mot(p));
				const NkVector<Objet> &liste = objets.Liste();
				for (uint32 i = 0; i < liste.Size(); ++i)
					if (liste[i].nom == nom) poste.objet = int32(i);
				if (poste.objet < 0) {
					logger.Errorf("[fournee] ligne %u : le meuble '%s' n'est pas dans arrangement.txt", numeroLigne,
								  nom.CStr());
					return false;
				}
				mPostes.PushBack(poste);
			}
			while (*p && *p != '\n') ++p; // fin de ligne (commentaire compris)
			if (*p == '\n') ++p;
		}
		mCourant = 0;
		logger.Infof("[fournee] %u poste(s) lus dans %s", uint32(mPostes.Size()), chemin);
		return mPostes.Size() > 0;
	}

	void Fournee::Recommencer() { mCourant = 0; }

	float32 Fournee::DistanceAuPoste(const NkVec3f &tete, const Objets &objets) const {
		if (Finie()) return 0.f;
		NkVec3f min, max;
		objets.Liste()[uint32(mPostes[mCourant].objet)].Boite(min, max);
		// Distance d'un point à un rectangle au sol : 0 dedans, sinon jusqu'au bord le plus proche.
		const float32 dx = tete.x < min.x ? min.x - tete.x : (tete.x > max.x ? tete.x - max.x : 0.f);
		const float32 dz = tete.z < min.z ? min.z - tete.z : (tete.z > max.z ? tete.z - max.z : 0.f);
		return nkentseu::math::NkSqrt(dx * dx + dz * dz);
	}

	bool Fournee::MettreAJour(const NkVec3f &tete, const Objets &objets) {
		if (Finie() || DistanceAuPoste(tete, objets) > kRayonArrivee) return false;
		logger.Infof("[fournee] poste %u/%u valide : %s", uint32(mCourant + 1), uint32(mPostes.Size()),
					 mPostes[mCourant].nom.CStr());
		++mCourant;
		return true;
	}

	NkString Fournee::Consigne(const Objets &objets) const {
		if (mPostes.Size() == 0) return NkString("Pas de fournee : voir data/fournee.txt");
		if (Finie()) return NkString("Fournee terminee. N : la rejouer.");
		const Objet &o = objets.Liste()[uint32(mPostes[mCourant].objet)];
		return NkString::Format("Poste %u/%u : allez vers %s", uint32(mCourant + 1), uint32(mPostes.Size()),
								o.libelle.CStr());
	}

} // namespace fournil
