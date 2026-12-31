// =============================================================================
// Sauvegarde.cpp (S5, William)
// =============================================================================
#include "Sauvegarde.h"

#include "NKFileSystem/NkFile.h"
#include "NKLogger/NkLog.h"
#include "NKMath/NkFunctions.h"

namespace fournil {

	using nkentseu::NkFile;

	namespace {

		// Le fichier gardé va à côté de data/arrangement.txt, que le programme soit
		// lancé depuis la racine du dépôt ou depuis un dossier plus bas.
		NkString CheminParDefaut() {
			NkString remontee;
			for (int i = 0; i < 4; ++i) {
				const NkString origine = remontee + "data/arrangement.txt";
				if (NkFile::Exists(origine.CStr())) return remontee + Sauvegarde::kNomFichier;
				remontee += "../";
			}
			return NkString(Sauvegarde::kNomFichier);
		}

		// Coupe une ligne aux espaces ; un « # » commence un commentaire.
		void Couper(const NkString &ligne, NkVector<NkString> &champs) {
			champs.Clear();
			NkString champ;
			for (uint32 i = 0; i < ligne.Length() && ligne[i] != '#'; ++i) {
				const char c = ligne[i];
				if (c != ' ' && c != '\t' && c != '\r') {
					champ += c;
				}
				else if (!champ.Empty()) {
					champs.PushBack(champ);
					champ = NkString();
				}
			}
			if (!champ.Empty()) champs.PushBack(champ);
		}

	} // namespace

	NkString Sauvegarde::Chemin() const { return mFichier.Empty() ? CheminParDefaut() : mFichier; }

	void Sauvegarde::RetenirOrigine(const Objets &objets) {
		mOrigine.Clear();
		for (uint32 i = 0; i < objets.Liste().Size(); ++i) {
			Place place;
			place.position = objets.Liste()[i].position;
			place.quartsDeTour = objets.Liste()[i].quartsDeTour;
			mOrigine.PushBack(place);
		}
	}

	bool Sauvegarde::Existe() const { return NkFile::Exists(Chemin().CStr()); }

	bool Sauvegarde::Garder(const Objets &objets, const Cotes &cotes) {
		NkString texte("# La piece gardee (touche G). Une ligne par meuble : nom, x cm, z cm, rotation.\n"
					   "# Supprimer ce fichier fait repartir de data/arrangement.txt.\n");
		for (uint32 i = 0; i < objets.Liste().Size(); ++i) {
			const Objet &o = objets.Liste()[i];
			texte += NkString::Format("%s %.1f %.1f %d\n", o.nom.CStr(), o.position.x * 100.f, o.position.z * 100.f,
									  o.quartsDeTour * 90);
		}

		// D'abord un fichier d'essai : si l'écriture échoue, l'ancien reste entier.
		const NkString chemin = Chemin();
		const NkString essai = chemin + ".essai";
		NkVector<Objet> relus = objets.Liste();
		if (!NkFile::WriteAllText(essai.CStr(), texte.CStr()) || !Lire(essai, relus, cotes)) {
			NkFile::Delete(essai.CStr());
			logger.Errorf("[garde] %s : ecriture ou relecture impossible", chemin.CStr());
			mMessage = "La piece n'a pas pu etre gardee.";
			return false;
		}
		if (NkFile::Exists(chemin.CStr())) NkFile::Delete(chemin.CStr());
		if (!NkFile::Move(essai.CStr(), chemin.CStr())) {
			logger.Errorf("[garde] %s : le fichier n'a pas pu etre remplace (voir %s)", chemin.CStr(), essai.CStr());
			mMessage = "La piece n'a pas pu etre gardee.";
			return false;
		}
		logger.Infof("[garde] %u meubles gardes dans %s, ecart apres relecture : %.2f mm au plus",
					 uint32(relus.Size()), chemin.CStr(), PlusGrandEcart(objets.Liste(), relus) * 1000.f);
		mMessage = "Piece gardee.";
		return true;
	}

	bool Sauvegarde::Recharger(Objets &objets, const Cotes &cotes) {
		if (!Existe()) {
			mMessage = "Aucune piece gardee : G pour la garder.";
			return false;
		}
		const NkString chemin = Chemin();
		NkVector<Objet> relus = objets.Liste();
		if (!Lire(chemin, relus, cotes)) {
			mMessage = "Le fichier garde est abime : rien n'a bouge.";
			return false;
		}
		objets.Liste() = relus;
		for (uint32 i = 0; i < relus.Size(); ++i) {
			logger.Infof("[garde] %s en (%.1f cm, %.1f cm), %d degres", relus[i].nom.CStr(),
						 relus[i].position.x * 100.f, relus[i].position.z * 100.f, relus[i].quartsDeTour * 90);
		}
		logger.Infof("[garde] piece rechargee depuis %s", chemin.CStr());
		mMessage = "Piece gardee rechargee.";
		return true;
	}

	void Sauvegarde::RevenirOrigine(Objets &objets) const {
		for (uint32 i = 0; i < objets.Liste().Size() && i < mOrigine.Size(); ++i) {
			objets.Liste()[i].position = mOrigine[i].position;
			objets.Liste()[i].quartsDeTour = mOrigine[i].quartsDeTour;
		}
		logger.Infof("[garde] retour a l'arrangement d'origine");
	}

	// Place les meubles comme le dit le fichier. Un meuble absent du fichier garde
	// sa place ; un nom inconnu est ignoré ; un meuble fixe ne bouge jamais.
	bool Sauvegarde::Lire(const NkString &chemin, NkVector<Objet> &meubles, const Cotes &cotes) const {
		NkFile fichier(chemin.CStr(), nkentseu::NkFileMode::NK_READ);
		if (!fichier.IsOpen()) return false;
		const NkVector<NkString> lignes = fichier.ReadLines();
		NkVector<NkString> champs;
		uint32 places = 0;
		for (uint32 n = 0; n < lignes.Size(); ++n) {
			Couper(lignes[n], champs);
			if (champs.Empty()) continue;
			float32 x = 0.f, z = 0.f;
			int32 degres = 0;
			if (champs.Size() != 4 || !champs[1].ToFloat(x) || !champs[2].ToFloat(z) || !champs[3].ToInt(degres) ||
				degres < 0 || degres > 270 || degres % 90 != 0) {
				logger.Errorf("[garde] %s, ligne %u illisible", chemin.CStr(), n + 1);
				return false;
			}
			bool connu = false;
			for (uint32 i = 0; i < meubles.Size(); ++i) {
				Objet &o = meubles[i];
				if (o.nom != champs[0]) continue;
				connu = true;
				++places;
				if (o.fixe) continue;
				o.position = NkVec3f(x * 0.01f, o.position.y, z * 0.01f);
				o.quartsDeTour = degres / 90;
			}
			if (!connu) logger.Warnf("[garde] meuble inconnu, ignore : %s", champs[0].CStr());
		}
		if (places == 0) {
			logger.Errorf("[garde] %s ne place aucun meuble", chemin.CStr());
			return false;
		}
		return Possible(meubles, cotes);
	}

	bool Sauvegarde::Possible(const NkVector<Objet> &meubles, const Cotes &cotes) {
		for (uint32 i = 0; i < meubles.Size(); ++i) {
			NkVec3f a0, a1;
			meubles[i].Boite(a0, a1);
			// Écrit pour refuser aussi une valeur qui n'est pas un nombre.
			const bool dedans = a0.x >= -kJeu && a1.x <= cotes.solLongueur + kJeu && a1.z <= kJeu &&
								a0.z >= -cotes.solLargeur - kJeu;
			if (!dedans) {
				logger.Errorf("[garde] refuse : %s sort de la piece", meubles[i].nom.CStr());
				return false;
			}
			for (uint32 j = 0; j < i; ++j) {
				NkVec3f b0, b1;
				meubles[j].Boite(b0, b1);
				const float32 enX = (a1.x < b1.x ? a1.x : b1.x) - (a0.x > b0.x ? a0.x : b0.x);
				const float32 enZ = (a1.z < b1.z ? a1.z : b1.z) - (a0.z > b0.z ? a0.z : b0.z);
				if (enX > kJeu && enZ > kJeu) {
					logger.Errorf("[garde] refuse : %s et %s se recouvrent", meubles[j].nom.CStr(),
								  meubles[i].nom.CStr());
					return false;
				}
			}
		}
		return true;
	}

	float32 Sauvegarde::PlusGrandEcart(const NkVector<Objet> &a, const NkVector<Objet> &b) {
		float32 pire = 0.f;
		for (uint32 i = 0; i < a.Size() && i < b.Size(); ++i) {
			const float32 dx = a[i].position.x - b[i].position.x;
			const float32 dz = a[i].position.z - b[i].position.z;
			const float32 d = nkentseu::math::NkSqrt(dx * dx + dz * dz);
			if (d > pire) pire = d;
		}
		return pire;
	}

} // namespace fournil
