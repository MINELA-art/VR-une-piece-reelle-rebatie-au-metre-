// =============================================================================
// Objets.cpp
// =============================================================================
#include "Objets.h"

#include "NKFileSystem/NkFile.h"
#include "NKLogger/NkLog.h"

namespace fournil {

	namespace {

		// Découpe une ligne en mots séparés par des espaces ou tabulations.
		// Rend le nombre de mots (au plus maxMots) ; la ligne est modifiée.
		uint32 Mots(char *ligne, char *mots[], uint32 maxMots) {
			uint32 n = 0;
			char *p = ligne;
			while (*p && n < maxMots) {
				while (*p == ' ' || *p == '\t' || *p == '\r') *p++ = '\0';
				if (!*p) break;
				mots[n++] = p;
				while (*p && *p != ' ' && *p != '\t' && *p != '\r') ++p;
			}
			while (*p) {
				if (*p == '\r') *p = '\0';
				++p;
			}
			return n;
		}

		bool Egal(const char *a, const char *b) {
			while (*a && *a == *b) {
				++a;
				++b;
			}
			return *a == *b;
		}

		// Nombre décimal simple (signe, point ou virgule, exposant ignoré).
		bool Nombre(const char *t, float32 &sortie) {
			float32 signe = 1.f;
			if (*t == '-') {
				signe = -1.f;
				++t;
			}
			else if (*t == '+') {
				++t;
			}
			bool chiffre = false;
			float32 v = 0.f;
			while (*t >= '0' && *t <= '9') {
				v = v * 10.f + float32(*t - '0');
				chiffre = true;
				++t;
			}
			if (*t == '.' || *t == ',') {
				++t;
				float32 poids = 0.1f;
				while (*t >= '0' && *t <= '9') {
					v += poids * float32(*t - '0');
					poids *= 0.1f;
					chiffre = true;
					++t;
				}
			}
			sortie = signe * v;
			return chiffre;
		}

		// Indice OBJ (« 12 », « 12/3 », « 12//3 ») : base 1, négatif = depuis la fin.
		bool Indice(const char *t, uint32 nbSommets, uint32 &sortie) {
			float32 v = 0.f;
			if (!Nombre(t, v)) return false;
			int32 i = int32(v);
			if (i < 0) i = int32(nbSommets) + i;
			else i -= 1;
			if (i < 0 || uint32(i) >= nbSommets) return false;
			sortie = uint32(i);
			return true;
		}

		// Applique une liste de lignes (texte modifiable) à une fonction.
		template <typename F>
		void ParLigne(NkString &texte, F &&fonction) {
			char *p = const_cast<char *>(texte.CStr());
			while (*p) {
				char *debut = p;
				while (*p && *p != '\n') ++p;
				const bool fin = (*p == '\0');
				*p = '\0';
				fonction(debut);
				if (fin) break;
				++p;
			}
		}

		void Tourner(int32 quarts, float32 x, float32 z, float32 &sx, float32 &sz) {
			switch (quarts & 3) {
				case 1: sx = z; sz = -x; break;
				case 2: sx = -x; sz = -z; break;
				case 3: sx = -z; sz = x; break;
				default: sx = x; sz = z; break;
			}
		}

	} // namespace

	bool LireFichierTexte(const char *chemin, NkString &texte) {
		static const char *kPrefixes[] = { "", "../", "../../", "../../../" };
		for (const char *prefixe : kPrefixes) {
			NkString complet(prefixe);
			complet += chemin;
			if (nkentseu::NkFile::Exists(complet.CStr())) {
				texte = nkentseu::NkFile::ReadAllText(complet.CStr());
				return true;
			}
		}
		return false;
	}

	NkVec3f Objet::VersPiece(const NkVec3f &local) const {
		float32 x, z;
		Tourner(quartsDeTour, local.x, local.z, x, z);
		return NkVec3f(position.x + x, position.y + local.y, position.z + z);
	}

	float32 Objet::DemiX() const {
		const float32 dx = (localMax.x - localMin.x) * 0.5f;
		const float32 dz = (localMax.z - localMin.z) * 0.5f;
		return (quartsDeTour & 1) ? dz : dx;
	}

	float32 Objet::DemiZ() const {
		const float32 dx = (localMax.x - localMin.x) * 0.5f;
		const float32 dz = (localMax.z - localMin.z) * 0.5f;
		return (quartsDeTour & 1) ? dx : dz;
	}

	void Objet::Boite(const NkVec3f &centre, NkVec3f &min, NkVec3f &max) const {
		min = NkVec3f(centre.x - DemiX(), centre.y + localMin.y, centre.z - DemiZ());
		max = NkVec3f(centre.x + DemiX(), centre.y + localMax.y, centre.z + DemiZ());
	}

	bool Objets::ChargerObj(Objet &objet) const {
		NkString texte;
		if (!LireFichierTexte(objet.fichier.CStr(), texte)) {
			logger.Errorf("[objets] fichier introuvable : %s", objet.fichier.CStr());
			return false;
		}
		objet.sommets.Clear();
		objet.aretes.Clear();
		ParLigne(texte, [&objet](char *ligne) {
			char *mots[16];
			const uint32 n = Mots(ligne, mots, 16);
			if (n == 0 || mots[0][0] == '#') return;
			if (Egal(mots[0], "v") && n >= 4) {
				float32 x = 0.f, y = 0.f, z = 0.f;
				if (Nombre(mots[1], x) && Nombre(mots[2], y) && Nombre(mots[3], z)) {
					objet.sommets.PushBack(NkVec3f(x, y, z));
				}
			}
			else if ((Egal(mots[0], "l") || Egal(mots[0], "f")) && n >= 3) {
				const uint32 nb = uint32(objet.sommets.Size());
				const bool face = Egal(mots[0], "f");
				const uint32 derniere = face ? n : n - 1; // une face se referme
				for (uint32 i = 1; i < derniere; ++i) {
					const uint32 j = (i + 1 < n) ? i + 1 : 1;
					uint32 a = 0, b = 0;
					if (Indice(mots[i], nb, a) && Indice(mots[j], nb, b)) {
						objet.aretes.PushBack(a);
						objet.aretes.PushBack(b);
					}
				}
			}
		});
		if (objet.sommets.Empty() || objet.aretes.Empty()) {
			logger.Errorf("[objets] %s : aucun sommet ou aucune arete", objet.fichier.CStr());
			return false;
		}
		objet.localMin = objet.sommets[0];
		objet.localMax = objet.sommets[0];
		for (uint32 i = 1; i < objet.sommets.Size(); ++i) {
			const NkVec3f &s = objet.sommets[i];
			if (s.x < objet.localMin.x) objet.localMin.x = s.x;
			if (s.y < objet.localMin.y) objet.localMin.y = s.y;
			if (s.z < objet.localMin.z) objet.localMin.z = s.z;
			if (s.x > objet.localMax.x) objet.localMax.x = s.x;
			if (s.y > objet.localMax.y) objet.localMax.y = s.y;
			if (s.z > objet.localMax.z) objet.localMax.z = s.z;
		}
		return true;
	}

	bool Objets::Charger(const char *arrangement) {
		NkString texte;
		if (!LireFichierTexte(arrangement, texte)) {
			logger.Errorf("[objets] arrangement introuvable : %s", arrangement);
			return false;
		}
		mObjets.Clear();
		bool ok = true;
		ParLigne(texte, [this, &ok](char *ligne) {
			char *mots[8];
			const uint32 n = Mots(ligne, mots, 8);
			if (n == 0 || mots[0][0] == '#') return;
			float32 xCm = 0.f, zCm = 0.f, rotation = 0.f;
			if (n < 6 || !Nombre(mots[2], xCm) || !Nombre(mots[3], zCm) || !Nombre(mots[4], rotation)) {
				logger.Warnf("[objets] ligne ignoree (format : nom fichier x z rotation fixe|mobile) : %s", mots[0]);
				return;
			}
			Objet objet;
			objet.nom = mots[0];
			objet.fichier = mots[1];
			objet.position = NkVec3f(xCm * 0.01f, 0.f, zCm * 0.01f);
			objet.quartsDeTour = (int32(rotation + 0.5f) / 90) & 3;
			objet.fixe = Egal(mots[5], "fixe");
			objet.libelle = (n >= 7) ? mots[6] : mots[0];
			for (uint32 k = 0; k < objet.libelle.Length(); ++k) {
				if (objet.libelle[k] == '_') objet.libelle[k] = ' ';
			}
			if (!ChargerObj(objet)) {
				ok = false;
				return;
			}
			logger.Infof("[objets] %s : %u sommets, %u aretes, %s", objet.nom.CStr(), uint32(objet.sommets.Size()),
						 uint32(objet.aretes.Size() / 2), objet.fixe ? "fixe" : "mobile");
			mObjets.PushBack(objet);
		});
		logger.Infof("[objets] %u objet(s) charge(s) depuis %s", uint32(mObjets.Size()), arrangement);
		return ok && !mObjets.Empty();
	}

} // namespace fournil
