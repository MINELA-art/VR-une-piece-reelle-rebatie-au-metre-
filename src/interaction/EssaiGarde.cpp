// =============================================================================
// EssaiGarde.cpp
// =============================================================================
#include "EssaiGarde.h"

#include "Sauvegarde.h"

#include "NKFileSystem/NkFile.h"
#include "NKLogger/NkLog.h"

namespace fournil {

	namespace {

		constexpr const char *kFichier = "logs/essai_arrangement.txt";
		constexpr const char *kFichierFaux = "logs/essai_arrangement.txt.faux";

		float32 Absolu(float32 v) { return v < 0.f ? -v : v; }

		// Le meuble i est-il dans la pièce, sans toucher les autres ?
		bool Libre(const NkVector<Objet> &meubles, uint32 i, const Cotes &cotes) {
			NkVec3f a0, a1;
			meubles[i].Boite(a0, a1);
			if (a0.x < 0.f || a1.x > cotes.solLongueur || a1.z > 0.f || a0.z < -cotes.solLargeur) return false;
			for (uint32 j = 0; j < meubles.Size(); ++j) {
				if (j == i) continue;
				NkVec3f b0, b1;
				meubles[j].Boite(b0, b1);
				if (a1.x > b0.x && b1.x > a0.x && a1.z > b0.z && b1.z > a0.z) return false;
			}
			return true;
		}

		// Le plus grand écart au sol, en mètres. rotations : faux si une rotation diffère.
		float32 EcartMax(const NkVector<Objet> &a, const NkVector<Objet> &b, bool &rotations) {
			float32 pire = 0.f;
			rotations = true;
			for (uint32 i = 0; i < a.Size(); ++i) {
				const float32 dx = Absolu(a[i].position.x - b[i].position.x);
				const float32 dz = Absolu(a[i].position.z - b[i].position.z);
				if (dx > pire) pire = dx;
				if (dz > pire) pire = dz;
				rotations = rotations && a[i].quartsDeTour == b[i].quartsDeTour;
			}
			return pire;
		}

	} // namespace

	bool EssayerGarde(Objets &objets, const Cotes &cotes) {
		Sauvegarde sauvegarde;
		sauvegarde.ChoisirFichier(kFichier);
		sauvegarde.RetenirOrigine(objets);
		const NkVector<Objet> origine = objets.Liste();

		// 1. Chaque meuble mobile, tourné d'un quart de tour, va à la première
		//    place libre à plus de 50 cm de la sienne.
		uint32 deplaces = 0;
		NkVector<Objet> &meubles = objets.Liste();
		for (uint32 i = 0; i < meubles.Size(); ++i) {
			Objet &o = meubles[i];
			if (o.fixe) continue;
			o.quartsDeTour = (o.quartsDeTour + 1) & 3;
			bool trouve = false;
			for (float32 z = -o.DemiZ(); !trouve && z >= -cotes.solLargeur + o.DemiZ(); z -= 0.13715f) {
				for (float32 x = o.DemiX(); !trouve && x <= cotes.solLongueur - o.DemiX(); x += 0.13715f) {
					if (Absolu(x - origine[i].position.x) + Absolu(z - origine[i].position.z) < 0.5f) continue;
					o.position = NkVec3f(x, 0.f, z);
					trouve = Libre(meubles, i, cotes);
				}
			}
			if (trouve) {
				++deplaces;
			}
			else {
				o.position = origine[i].position;
				o.quartsDeTour = origine[i].quartsDeTour;
			}
		}

		// 2. Garder, remettre l'origine, recharger, comparer.
		const NkVector<Objet> voulu = meubles;
		bool rotations = true;
		bool ok = deplaces > 0 && sauvegarde.Garder(objets, cotes);
		sauvegarde.RevenirOrigine(objets);
		ok = ok && EcartMax(meubles, origine, rotations) == 0.f && rotations;
		ok = ok && sauvegarde.Recharger(objets, cotes);
		const float32 ecart = EcartMax(meubles, voulu, rotations);
		ok = ok && rotations && ecart < 0.001f;
		logger.Infof("[garde] essai : %u meuble(s) deplace(s), ecart maximal apres rechargement %.3f mm, rotations %s",
					 deplaces, double(ecart * 1000.f), rotations ? "justes" : "FAUSSES");

		// 3. Trois fichiers faux : chacun doit être refusé, sans rien bouger.
		static const char *const kFaux[3] = {
			"table 9000 -200 0\n", // hors de la pièce
			"table 390 -330 0\n",  // dans le four
			"table deux -200 0\n", // illisible
		};
		const NkVector<Objet> avant = meubles;
		sauvegarde.ChoisirFichier(kFichierFaux);
		uint32 refuses = 0;
		for (const char *texte : kFaux) {
			if (!nkentseu::NkFile::WriteAllText(kFichierFaux, texte)) continue;
			const bool refuse = !sauvegarde.Recharger(objets, cotes);
			if (refuse && EcartMax(meubles, avant, rotations) == 0.f && rotations) ++refuses;
		}
		if (sauvegarde.Existe()) (void)nkentseu::NkFile::Delete(kFichierFaux);
		ok = ok && refuses == 3;
		logger.Infof("[garde] essai : %u fichier(s) faux refuse(s) sur 3 ; %s", refuses,
					 ok ? "ESSAI REUSSI" : "ESSAI RATE");
		return ok;
	}

} // namespace fournil
