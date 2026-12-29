// =============================================================================
// Piece.cpp
// =============================================================================
#include "Piece.h"

#include "NKFileSystem/NkFile.h"
#include "NKContainers/String/NkString.h"
#include "NKLogger/NkLog.h"

namespace fournil {

	namespace {

		bool EstEspace(char c) {
			return c == ' ' || c == '\t' || c == '\r';
		}

		bool MemeMot(const char *a, const char *b) {
			while (*a && *b) {
				if (*a != *b) {
					return false;
				}
				++a;
				++b;
			}
			return *a == *b;
		}

		// Nombre décimal simple : signe, partie entière, partie décimale
		// (point ou virgule). Suffisant pour des cotes au centimètre.
		bool LireNombre(const char *texte, float32 &sortie) {
			float32 signe = 1.f;
			if (*texte == '-') {
				signe = -1.f;
				++texte;
			}
			bool chiffre = false;
			float32 valeur = 0.f;
			while (*texte >= '0' && *texte <= '9') {
				valeur = valeur * 10.f + float32(*texte - '0');
				chiffre = true;
				++texte;
			}
			if (*texte == '.' || *texte == ',') {
				++texte;
				float32 poids = 0.1f;
				while (*texte >= '0' && *texte <= '9') {
					valeur += poids * float32(*texte - '0');
					poids *= 0.1f;
					chiffre = true;
					++texte;
				}
			}
			sortie = signe * valeur;
			return chiffre;
		}

		void Affecter(Cotes &c, const char *cle, float32 cm) {
			const float32 m = cm * 0.01f;
			if (MemeMot(cle, "sol_longueur")) c.solLongueur = m;
			else if (MemeMot(cle, "sol_largeur")) c.solLargeur = m;
			else if (MemeMot(cle, "plafond_hauteur")) c.plafondHauteur = m;
			else if (MemeMot(cle, "epaisseur_mur")) c.epaisseurMur = m;
			else if (MemeMot(cle, "porte_largeur")) c.porteLargeur = m;
			else if (MemeMot(cle, "porte_hauteur")) c.porteHauteur = m;
			else if (MemeMot(cle, "porte_depuis_mur_gauche")) c.porteDepuisMurGauche = cm < 0.f ? -1.f : m;
			else if (MemeMot(cle, "fenetre_largeur")) c.fenetreLargeur = m;
			else if (MemeMot(cle, "fenetre_hauteur")) c.fenetreHauteur = m;
			else if (MemeMot(cle, "fenetre_allege")) c.fenetreAllege = m;
			else if (MemeMot(cle, "fenetre_depuis_mur_porte")) c.fenetreDepuisMurPorte = cm < 0.f ? -1.f : m;
			else if (MemeMot(cle, "carreau_largeur")) c.carreauLargeur = m;
			else if (MemeMot(cle, "carreau_hauteur")) c.carreauHauteur = m;
			else if (MemeMot(cle, "carrelage_hauteur")) c.carrelageHauteur = m;
			else if (MemeMot(cle, "ipd_mm")) c.ipdMm = cm;
			else logger.Warnf("piece.txt : cle inconnue '%s'", cle);
		}

	} // namespace

	bool Piece::Charger(const char *chemin) {
		static const char *kPrefixes[] = { "", "../", "../../", "../../../" };
		nkentseu::NkString texte;
		bool trouve = false;
		for (const char *prefixe : kPrefixes) {
			nkentseu::NkString complet(prefixe);
			complet += chemin;
			if (nkentseu::NkFile::Exists(complet.CStr())) {
				texte = nkentseu::NkFile::ReadAllText(complet.CStr());
				logger.Infof("Cotes lues dans %s", complet.CStr());
				trouve = true;
				break;
			}
		}
		if (!trouve) {
			logger.Errorf("Fichier de cotes introuvable : %s", chemin);
			return false;
		}

		const char *p = texte.CStr();
		while (*p) {
			while (EstEspace(*p)) ++p;
			if (*p == '#' || *p == '\n') {
				while (*p && *p != '\n') ++p;
				if (*p) ++p;
				continue;
			}
			char cle[64];
			uint32 n = 0;
			while (*p && !EstEspace(*p) && *p != '\n' && n + 1 < sizeof(cle)) {
				cle[n++] = *p++;
			}
			cle[n] = '\0';
			while (EstEspace(*p)) ++p;
			float32 valeur = 0.f;
			if (n > 0 && LireNombre(p, valeur)) {
				Affecter(mCotes, cle, valeur);
			}
			while (*p && *p != '\n') ++p;
			if (*p) ++p;
		}

		const bool valide = mCotes.solLongueur > 0.f && mCotes.solLargeur > 0.f && mCotes.plafondHauteur > 0.f;
		if (!valide) {
			logger.Error("Cotes incompletes : longueur, largeur et hauteur du plafond sont exigees");
		}
		return valide;
	}

	uint32 Piece::Ajouter(const NkVec3f &a, const NkVec3f &b, Role role) {
		Boite boite;
		boite.min = NkVec3f(a.x < b.x ? a.x : b.x, a.y < b.y ? a.y : b.y, a.z < b.z ? a.z : b.z);
		boite.max = NkVec3f(a.x > b.x ? a.x : b.x, a.y > b.y ? a.y : b.y, a.z > b.z ? a.z : b.z);
		boite.role = role;
		mBoites.PushBack(boite);
		return uint32(mBoites.Size() - 1);
	}

	void Piece::MurAvecOuverture(bool axeX, float32 debut, float32 fin, float32 epais0, float32 epais1,
								 bool ouverture, float32 u0, float32 u1, float32 v0, float32 v1,
								 int *indexGauche, int *indexDroite, int *indexHaut, int *indexBas) {
		const float32 h = mCotes.plafondHauteur;
		// Point (u le long du mur, v en hauteur, w dans l'épaisseur).
		auto P = [axeX](float32 u, float32 v, float32 w) {
			return axeX ? NkVec3f(u, v, w) : NkVec3f(w, v, u);
		};
		if (!ouverture) {
			Ajouter(P(debut, 0.f, epais0), P(fin, h, epais1), Role::MUR);
			return;
		}
		const uint32 g = Ajouter(P(debut, 0.f, epais0), P(u0, h, epais1), Role::MUR);
		const uint32 d = Ajouter(P(u1, 0.f, epais0), P(fin, h, epais1), Role::MUR);
		if (indexGauche) *indexGauche = int(g);
		if (indexDroite) *indexDroite = int(d);
		if (v0 > 0.f) {
			const uint32 b = Ajouter(P(u0, 0.f, epais0), P(u1, v0, epais1), Role::MUR);
			if (indexBas) *indexBas = int(b);
		}
		if (v1 < h) {
			const uint32 t = Ajouter(P(u0, v1, epais0), P(u1, h, epais1), Role::MUR);
			if (indexHaut) *indexHaut = int(t);
		}
	}

	void Piece::Construire() {
		mBoites.Clear();
		const Cotes &c = mCotes;
		const float32 L = c.solLongueur;
		const float32 l = c.solLargeur;
		const float32 H = c.plafondHauteur;
		const float32 e = c.epaisseurMur;

		// Sol et plafond : exactement l'intérieur, 2 cm d'épaisseur hors volume.
		mSol = int(Ajouter(NkVec3f(0.f, -0.02f, -l), NkVec3f(L, 0.f, 0.f), Role::SOL));
		mPlafond = int(Ajouter(NkVec3f(0.f, H, -l), NkVec3f(L, H + 0.02f, 0.f), Role::PLAFOND));

		// Mur de la porte (z = 0) : porte centrée si sa position n'est pas donnée.
		const bool porte = c.porteLargeur > 0.f && c.porteHauteur > 0.f;
		const float32 p0 = c.porteDepuisMurGauche >= 0.f ? c.porteDepuisMurGauche : (L - c.porteLargeur) * 0.5f;
		MurAvecOuverture(true, -e, L + e, 0.f, e, porte, p0, p0 + c.porteLargeur, 0.f, c.porteHauteur,
						 &mPorteGauche, &mPorteDroite, &mPorteLinteau, nullptr);

		// Mur du fond (z = -l), plein.
		MurAvecOuverture(true, -e, L + e, -l - e, -l, false, 0.f, 0.f, 0.f, 0.f, nullptr, nullptr, nullptr,
						 nullptr);

		// Murs gauche (x = 0) et droit (x = L), le long de Z, chacun percé
		// d'une fenêtre, centrée sur la largeur du mur si sa position n'est
		// pas donnée. Le long de Z, u va du fond (-l) vers la porte (0).
		const bool fenetre = c.fenetreLargeur > 0.f && c.fenetreHauteur > 0.f;
		const float32 depuisPorte =
			c.fenetreDepuisMurPorte >= 0.f ? c.fenetreDepuisMurPorte : (l - c.fenetreLargeur) * 0.5f;
		const float32 fu1 = -depuisPorte;
		const float32 fu0 = fu1 - c.fenetreLargeur;
		const float32 fv0 = c.fenetreAllege;
		const float32 fv1 = c.fenetreAllege + c.fenetreHauteur;
		MurAvecOuverture(false, -l, 0.f, -e, 0.f, fenetre, fu0, fu1, fv0, fv1, &mFenetreArriere[0],
						 &mFenetreAvant[0], &mFenetreHaut[0], &mFenetreBas[0]);
		MurAvecOuverture(false, -l, 0.f, L, L + e, fenetre, fu0, fu1, fv0, fv1, &mFenetreArriere[1],
						 &mFenetreAvant[1], &mFenetreHaut[1], &mFenetreBas[1]);

		// Règle d'un mètre au sol, parallèle au mur de la porte, à 30 cm de
		// lui et 50 cm du mur gauche ; une graduation tous les 10 cm.
		const float32 x0 = 0.50f;
		const float32 z0 = -0.30f;
		mRegle = int(Ajouter(NkVec3f(x0, 0.f, z0 - 0.04f), NkVec3f(x0 + 1.f, 0.01f, z0), Role::REGLE));
		for (uint32 i = 0; i <= 10; ++i) {
			const float32 x = x0 + 0.1f * float32(i);
			const float32 haut = (i % 5 == 0) ? 0.05f : 0.025f;
			Ajouter(NkVec3f(x - 0.002f, 0.01f, z0 - 0.04f), NkVec3f(x + 0.002f, 0.01f + haut, z0 - 0.035f),
					Role::GRADUATION);
		}
	}

	uint32 Piece::Verifier(NkVector<Ecart> &sortie) const {
		sortie.Clear();
		const Cotes &c = mCotes;
		auto B = [this](int i) -> const Boite & { return mBoites[uint32(i)]; };
		auto Ajout = [&sortie](const char *nom, float32 mesureM, float32 sceneM) {
			Ecart e;
			e.nom = nom;
			e.mesureCm = mesureM * 100.f;
			e.sceneCm = sceneM * 100.f;
			sortie.PushBack(e);
		};

		if (mSol >= 0) {
			Ajout("longueur du sol", c.solLongueur, B(mSol).max.x - B(mSol).min.x);
			Ajout("largeur du sol", c.solLargeur, B(mSol).max.z - B(mSol).min.z);
		}
		if (mSol >= 0 && mPlafond >= 0) {
			Ajout("hauteur du plafond", c.plafondHauteur, B(mPlafond).min.y - B(mSol).max.y);
		}
		if (mPorteGauche >= 0 && mPorteDroite >= 0) {
			Ajout("largeur de la porte", c.porteLargeur, B(mPorteDroite).min.x - B(mPorteGauche).max.x);
		}
		if (mPorteLinteau >= 0) {
			Ajout("hauteur de la porte", c.porteHauteur, B(mPorteLinteau).min.y);
		}
		static const char *kLargeur[2] = { "fenetre gauche : largeur", "fenetre droite : largeur" };
		static const char *kHauteur[2] = { "fenetre gauche : hauteur", "fenetre droite : hauteur" };
		static const char *kAllege[2] = { "fenetre gauche : allege", "fenetre droite : allege" };
		for (int i = 0; i < 2; ++i) {
			if (mFenetreArriere[i] >= 0 && mFenetreAvant[i] >= 0) {
				Ajout(kLargeur[i], c.fenetreLargeur, B(mFenetreAvant[i]).min.z - B(mFenetreArriere[i]).max.z);
			}
			const float32 bas = mFenetreBas[i] >= 0 ? B(mFenetreBas[i]).max.y : 0.f;
			if (mFenetreBas[i] >= 0) {
				Ajout(kAllege[i], c.fenetreAllege, bas);
			}
			if (mFenetreHaut[i] >= 0) {
				Ajout(kHauteur[i], c.fenetreHauteur, B(mFenetreHaut[i]).min.y - bas);
			}
		}
		if (mRegle >= 0) {
			Ajout("regle virtuelle", 1.f, B(mRegle).max.x - B(mRegle).min.x);
		}

		uint32 horsTolerance = 0;
		for (uint32 i = 0; i < sortie.Size(); ++i) {
			const Ecart &e = sortie[i];
			const bool ok = e.EcartCm() <= kToleranceCm;
			if (!ok) {
				++horsTolerance;
			}
			logger.Infof("[cotes] %-24s mesure %7.1f cm | scene %7.1f cm | ecart %4.1f cm %s", e.nom, e.mesureCm,
						 e.sceneCm, e.EcartCm(), ok ? "OK" : "HORS TOLERANCE");
		}
		return horsTolerance;
	}

} // namespace fournil
