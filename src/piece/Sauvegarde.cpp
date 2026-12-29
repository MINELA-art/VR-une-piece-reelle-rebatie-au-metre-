// =============================================================================
// Sauvegarde.cpp
// =============================================================================
#include "Sauvegarde.h"

#include "NKFileSystem/NkFile.h"
#include "NKLogger/NkLog.h"

namespace fournil {

	namespace {

		constexpr const char *kOrigine = "data/arrangement.txt";
		constexpr const char *kGarde = "data/arrangement_garde.txt";
		// Le fichier est écrit au dixième de millimètre : un meuble posé contre un
		// mur ou un autre meuble ne doit pas être refusé pour un arrondi.
		constexpr float32 kJeu = 0.002f;

		float32 Absolu(float32 v) { return v < 0.f ? -v : v; }

	} // namespace

	void Sauvegarde::Relever(const Objets &objets, NkVector<Place> &places) {
		places.Clear();
		for (uint32 i = 0; i < objets.Liste().Size(); ++i) {
			Place p;
			p.position = objets.Liste()[i].position;
			p.quarts = objets.Liste()[i].quartsDeTour;
			places.PushBack(p);
		}
	}

	void Sauvegarde::Appliquer(const NkVector<Place> &places, Objets &objets) {
		for (uint32 i = 0; i < objets.Liste().Size() && i < places.Size(); ++i) {
			objets.Liste()[i].position = places[i].position;
			objets.Liste()[i].quartsDeTour = places[i].quarts;
		}
	}

	void Sauvegarde::Preparer(const Objets &objets, const NkString &fichier) {
		Relever(objets, mOrigine);
		if (!fichier.Empty()) {
			mFichier = fichier;
			return;
		}
		// Le programme peut être lancé depuis un sous-dossier : on garde le
		// fichier dans le même dossier data/ que l'arrangement d'origine.
		NkString trouve;
		mFichier = kGarde;
		if (TrouverFichier(kOrigine, trouve)) {
			const uint32 prefixe = uint32(trouve.Length() - NkString(kOrigine).Length());
			NkString complet;
			for (uint32 i = 0; i < prefixe; ++i) complet += trouve[i];
			complet += kGarde;
			mFichier = complet;
		}
	}

	bool Sauvegarde::Existe() const {
		return nkentseu::NkFile::Exists(mFichier.CStr());
	}

	bool Sauvegarde::Garder(const Objets &objets, NkString &message) const {
		NkString texte("# Arrangement garde par l'application (touche G). Meme format que arrangement.txt :\n"
					   "# <nom> <fichier .obj> <x cm> <z cm> <rotation degres> <fixe | mobile> <libelle>\n");
		for (uint32 i = 0; i < objets.Liste().Size(); ++i) {
			const Objet &o = objets.Liste()[i];
			NkString libelle(o.libelle);
			for (uint32 k = 0; k < libelle.Length(); ++k) {
				if (libelle[k] == ' ') libelle[k] = '_';
			}
			texte += NkString::Format("%s %s %.2f %.2f %d %s %s\n", o.nom.CStr(), o.fichier.CStr(),
									  double(o.position.x * 100.f), double(o.position.z * 100.f), o.quartsDeTour * 90,
									  o.fixe ? "fixe" : "mobile", libelle.CStr());
		}
		// On écrit d'abord à côté, et on relit : si le disque est plein, l'ancien
		// fichier gardé n'est pas perdu.
		NkString essai(mFichier);
		essai += ".tmp";
		const bool ecrit = nkentseu::NkFile::WriteAllText(essai.CStr(), texte.CStr()) &&
						   nkentseu::NkFile::ReadAllText(essai.CStr()) == texte &&
						   nkentseu::NkFile::Copy(essai.CStr(), mFichier.CStr(), true);
		if (nkentseu::NkFile::Exists(essai.CStr())) (void)nkentseu::NkFile::Delete(essai.CStr());
		if (!ecrit) {
			logger.Errorf("[garde] impossible d'ecrire %s", mFichier.CStr());
			message = "La piece n'a pas pu etre gardee.";
			return false;
		}
		logger.Infof("[garde] arrangement garde dans %s", mFichier.CStr());
		message = "Piece gardee. L : la relire.";
		return true;
	}

	bool Sauvegarde::Possible(const Objets &objets, const Cotes &cotes, NkString &raison) {
		const NkVector<Objet> &liste = objets.Liste();
		for (uint32 i = 0; i < liste.Size(); ++i) {
			NkVec3f a0, a1;
			liste[i].Boite(a0, a1);
			const bool dedans = a0.x >= -kJeu && a1.x <= cotes.solLongueur + kJeu &&
								a0.z >= -cotes.solLargeur - kJeu && a1.z <= kJeu;
			if (!liste[i].fixe && !dedans) {
				raison = liste[i].libelle;
				raison += " sort de la piece";
				return false;
			}
			for (uint32 j = i + 1; j < liste.Size(); ++j) {
				if (liste[i].fixe && liste[j].fixe) continue;
				NkVec3f b0, b1;
				liste[j].Boite(b0, b1);
				const bool separes = a1.x <= b0.x + kJeu || b1.x <= a0.x + kJeu || a1.z <= b0.z + kJeu ||
									 b1.z <= a0.z + kJeu;
				if (separes) continue;
				raison = liste[i].libelle;
				raison += " touche ";
				raison += liste[j].libelle;
				return false;
			}
		}
		return true;
	}

	bool Sauvegarde::Recharger(Objets &objets, const Cotes &cotes, NkString &message) const {
		NkVector<LigneArrangement> lignes;
		uint32 illisibles = 0;
		if (!Existe() || !LireArrangement(mFichier.CStr(), lignes, illisibles)) {
			message = "Aucune piece gardee. G : garder.";
			logger.Infof("[garde] rien a recharger : %s", mFichier.CStr());
			return false;
		}
		NkVector<Place> avant;
		Relever(objets, avant);
		// Un meuble mobile absent du fichier reprend sa place d'origine.
		Appliquer(mOrigine, objets);

		NkString raison;
		bool ok = illisibles == 0 && !lignes.Empty();
		if (!ok) raison = "fichier illisible";
		for (uint32 k = 0; ok && k < lignes.Size(); ++k) {
			bool connu = false;
			for (uint32 i = 0; i < objets.Liste().Size(); ++i) {
				Objet &o = objets.Liste()[i];
				if (!(o.nom == lignes[k].nom)) continue;
				connu = true;
				if (o.fixe) continue;
				o.position = NkVec3f(lignes[k].x, 0.f, lignes[k].z);
				o.quartsDeTour = lignes[k].quarts;
			}
			if (!connu) logger.Warnf("[garde] meuble inconnu, ignore : %s", lignes[k].nom.CStr());
		}
		if (ok) ok = Possible(objets, cotes, raison);
		if (!ok) {
			Appliquer(avant, objets);
			message = "Rechargement refuse : ";
			message += raison;
			message += ".";
			logger.Warnf("[garde] %s : %s", mFichier.CStr(), message.CStr());
			return false;
		}
		logger.Infof("[garde] arrangement recharge depuis %s", mFichier.CStr());
		for (uint32 i = 0; i < objets.Liste().Size(); ++i) {
			const Objet &o = objets.Liste()[i];
			if (o.fixe) continue;
			logger.Infof("[garde]   %s : (%.1f cm, %.1f cm), %d degres", o.nom.CStr(), double(o.position.x * 100.f),
						 double(o.position.z * 100.f), o.quartsDeTour * 90);
		}
		message = "Piece rechargee.";
		return true;
	}

	void Sauvegarde::Origine(Objets &objets, NkString &message) const {
		Appliquer(mOrigine, objets);
		message = "Arrangement d'origine.";
	}

	bool Sauvegarde::Essayer(Objets &objets, const Cotes &cotes) const {
		// 1. Chaque meuble mobile, tourné d'un quart de tour, va à la première
		//    place libre à plus de 50 cm de la sienne.
		NkString message, raison;
		uint32 deplaces = 0;
		for (uint32 i = 0; i < objets.Liste().Size(); ++i) {
			Objet &o = objets.Liste()[i];
			if (o.fixe) continue;
			const NkVec3f avant = o.position;
			const int32 quartsAvant = o.quartsDeTour;
			o.quartsDeTour = (o.quartsDeTour + 1) & 3;
			bool trouve = false;
			for (float32 z = -o.DemiZ(); !trouve && z >= -cotes.solLargeur + o.DemiZ(); z -= 0.137f) {
				for (float32 x = o.DemiX(); !trouve && x <= cotes.solLongueur - o.DemiX(); x += 0.137f) {
					if (Absolu(x - avant.x) + Absolu(z - avant.z) < 0.5f) continue;
					o.position = NkVec3f(x, 0.f, z);
					trouve = Possible(objets, cotes, raison);
				}
			}
			if (trouve) {
				++deplaces;
			}
			else {
				o.position = avant;
				o.quartsDeTour = quartsAvant;
			}
		}
		NkVector<Place> voulu;
		Relever(objets, voulu);

		// 2. Garder, remettre l'origine, recharger, comparer.
		bool ok = deplaces > 0 && Garder(objets, message);
		Origine(objets, message);
		ok = ok && Recharger(objets, cotes, message);
		float32 ecart = 0.f;
		bool rotations = true;
		for (uint32 i = 0; i < voulu.Size(); ++i) {
			const Objet &o = objets.Liste()[i];
			const float32 dx = Absolu(o.position.x - voulu[i].position.x);
			const float32 dz = Absolu(o.position.z - voulu[i].position.z);
			if (dx > ecart) ecart = dx;
			if (dz > ecart) ecart = dz;
			rotations = rotations && o.quartsDeTour == voulu[i].quarts;
		}
		ok = ok && rotations && ecart < 0.001f;
		logger.Infof("[garde] essai : %u meuble(s) deplace(s), ecart maximal apres rechargement %.3f mm, rotations %s",
					 deplaces, double(ecart * 1000.f), rotations ? "justes" : "FAUSSES");

		// 3. Trois fichiers faux : chacun doit être refusé, sans rien bouger.
		static const char *const kFaux[3] = {
			"table data/objets/table.obj 9000 -200 0 mobile la_table\n", // hors de la pièce
			"table data/objets/table.obj 390 -330 0 mobile la_table\n",  // dans le four
			"table data/objets/table.obj deux -200 0 mobile la_table\n", // illisible
		};
		Relever(objets, voulu);
		uint32 refuses = 0;
		Sauvegarde faux(*this);
		faux.mFichier += ".faux";
		for (const char *texte : kFaux) {
			if (!nkentseu::NkFile::WriteAllText(faux.mFichier.CStr(), texte)) continue;
			const bool refuse = !faux.Recharger(objets, cotes, message);
			bool immobile = true;
			for (uint32 i = 0; i < voulu.Size(); ++i) {
				const Objet &o = objets.Liste()[i];
				immobile = immobile && o.position.x == voulu[i].position.x && o.position.z == voulu[i].position.z &&
						   o.quartsDeTour == voulu[i].quarts;
			}
			if (refuse && immobile) ++refuses;
		}
		if (faux.Existe()) (void)nkentseu::NkFile::Delete(faux.mFichier.CStr());
		ok = ok && refuses == 3;
		logger.Infof("[garde] essai : %u fichier(s) faux refuse(s) sur 3 ; %s", refuses,
					 ok ? "ESSAI REUSSI" : "ESSAI RATE");
		return ok;
	}

} // namespace fournil
