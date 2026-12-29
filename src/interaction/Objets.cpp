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

	bool TrouverFichier(const char *chemin, NkString &complet) {
		static const char *kPrefixes[] = { "", "../", "../../", "../../../" };
		for (const char *prefixe : kPrefixes) {
			complet = prefixe;
			complet += chemin;
			if (nkentseu::NkFile::Exists(complet.CStr())) return true;
		}
		return false;
	}

	bool LireFichierTexte(const char *chemin, NkString &texte) {
		NkString complet;
		if (!TrouverFichier(chemin, complet)) return false;
		texte = nkentseu::NkFile::ReadAllText(complet.CStr());
		return true;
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
		objet.indices.Clear();
		objet.faces.Clear();
		NkVector<uint32> bords; // arêtes des faces, gardées si le fichier n'a pas de « l »
		ParLigne(texte, [&objet, &bords](char *ligne) {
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
				NkVector<uint32> &aretes = face ? bords : objet.aretes;
				if (face && n >= 4) {
					Face f;
					f.premier = uint32(objet.indices.Size());
					bool juste = true;
					for (uint32 i = 1; i < n; ++i) {
						uint32 a = 0;
						if (Indice(mots[i], nb, a)) objet.indices.PushBack(a);
						else juste = false;
					}
					f.nombre = uint32(objet.indices.Size()) - f.premier;
					if (juste) objet.faces.PushBack(f);
				}
				for (uint32 i = 1; i < derniere; ++i) {
					const uint32 j = (i + 1 < n) ? i + 1 : 1;
					uint32 a = 0, b = 0;
					if (Indice(mots[i], nb, a) && Indice(mots[j], nb, b)) {
						aretes.PushBack(a);
						aretes.PushBack(b);
					}
				}
			}
		});
		if (objet.aretes.Empty()) objet.aretes = bords;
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
		Decouper(objet);
		return true;
	}

	void Objets::Decouper(Objet &objet) {
		// Les sommets reliés par une face reçoivent le même numéro de morceau.
		const uint32 nb = uint32(objet.sommets.Size());
		constexpr uint32 kAucun = ~0u;
		NkVector<uint32> groupe;
		groupe.Resize(nb);
		for (uint32 i = 0; i < nb; ++i) groupe[i] = kAucun;
		for (uint32 i = 0; i < objet.indices.Size(); ++i) groupe[objet.indices[i]] = objet.indices[i];
		for (bool change = true; change;) {
			change = false;
			for (uint32 f = 0; f < objet.faces.Size(); ++f) {
				const Face &face = objet.faces[f];
				uint32 petit = kAucun;
				for (uint32 k = 0; k < face.nombre; ++k) {
					const uint32 g = groupe[objet.indices[face.premier + k]];
					if (g < petit) petit = g;
				}
				for (uint32 k = 0; k < face.nombre; ++k) {
					uint32 &g = groupe[objet.indices[face.premier + k]];
					change = change || g != petit;
					g = petit;
				}
			}
		}

		objet.morceaux.Clear();
		NkVector<uint32> morceauDe; // groupe -> indice du morceau
		morceauDe.Resize(nb);
		for (uint32 i = 0; i < nb; ++i) morceauDe[i] = kAucun;
		auto Etendre = [&objet](Morceau &m, uint32 sommet, bool premier) {
			const NkVec3f &s = objet.sommets[sommet];
			if (premier) {
				m.min = m.max = s;
				return;
			}
			m.min = NkVec3f(s.x < m.min.x ? s.x : m.min.x, s.y < m.min.y ? s.y : m.min.y, s.z < m.min.z ? s.z : m.min.z);
			m.max = NkVec3f(s.x > m.max.x ? s.x : m.max.x, s.y > m.max.y ? s.y : m.max.y, s.z > m.max.z ? s.z : m.max.z);
		};
		for (uint32 i = 0; i < nb; ++i) {
			if (groupe[i] == kAucun) continue;
			const bool nouveau = morceauDe[groupe[i]] == kAucun;
			if (nouveau) {
				morceauDe[groupe[i]] = uint32(objet.morceaux.Size());
				objet.morceaux.PushBack(Morceau());
			}
			Etendre(objet.morceaux[morceauDe[groupe[i]]], i, nouveau);
		}
		for (uint32 f = 0; f < objet.faces.Size(); ++f)
			objet.morceaux[morceauDe[groupe[objet.indices[objet.faces[f].premier]]]].faces.PushBack(f);
		// Une arête d'un bloc plein va avec lui ; une arête seule (les montants
		// de l'étagère) est un morceau à elle seule.
		for (uint32 k = 0; k + 1 < objet.aretes.Size(); k += 2) {
			const uint32 a = objet.aretes[k], b = objet.aretes[k + 1];
			if (groupe[a] != kAucun && groupe[a] == groupe[b]) {
				Morceau &m = objet.morceaux[morceauDe[groupe[a]]];
				m.aretes.PushBack(a);
				m.aretes.PushBack(b);
				continue;
			}
			Morceau seule;
			Etendre(seule, a, true);
			Etendre(seule, b, false);
			seule.aretes.PushBack(a);
			seule.aretes.PushBack(b);
			objet.morceaux.PushBack(seule);
		}
	}

	bool LireArrangement(const char *chemin, NkVector<LigneArrangement> &lignes, uint32 &illisibles) {
		lignes.Clear();
		illisibles = 0;
		NkString texte;
		if (!LireFichierTexte(chemin, texte)) return false;
		ParLigne(texte, [&lignes, &illisibles](char *ligne) {
			char *mots[8];
			const uint32 n = Mots(ligne, mots, 8);
			if (n == 0 || mots[0][0] == '#') return;
			float32 xCm = 0.f, zCm = 0.f, rotation = 0.f;
			if (n < 6 || !Nombre(mots[2], xCm) || !Nombre(mots[3], zCm) || !Nombre(mots[4], rotation)) {
				logger.Warnf("[objets] ligne ignoree (format : nom fichier x z rotation fixe|mobile) : %s", mots[0]);
				++illisibles;
				return;
			}
			LigneArrangement l;
			l.nom = mots[0];
			l.fichier = mots[1];
			l.x = xCm * 0.01f;
			l.z = zCm * 0.01f;
			l.quarts = (int32(rotation + 0.5f) / 90) & 3;
			l.fixe = Egal(mots[5], "fixe");
			l.libelle = (n >= 7) ? mots[6] : mots[0];
			for (uint32 k = 0; k < l.libelle.Length(); ++k) {
				if (l.libelle[k] == '_') l.libelle[k] = ' ';
			}
			lignes.PushBack(l);
		});
		return true;
	}

	bool Objets::Charger(const char *arrangement) {
		NkVector<LigneArrangement> lignes;
		uint32 illisibles = 0;
		if (!LireArrangement(arrangement, lignes, illisibles)) {
			logger.Errorf("[objets] arrangement introuvable : %s", arrangement);
			return false;
		}
		mObjets.Clear();
		bool ok = true;
		for (uint32 i = 0; i < lignes.Size(); ++i) {
			Objet objet;
			objet.nom = lignes[i].nom;
			objet.fichier = lignes[i].fichier;
			objet.libelle = lignes[i].libelle;
			objet.position = NkVec3f(lignes[i].x, 0.f, lignes[i].z);
			objet.quartsDeTour = lignes[i].quarts;
			objet.fixe = lignes[i].fixe;
			if (!ChargerObj(objet)) {
				ok = false;
				continue;
			}
			logger.Infof("[objets] %s : %u sommets, %u aretes, %u faces, %s", objet.nom.CStr(),
						 uint32(objet.sommets.Size()), uint32(objet.aretes.Size() / 2), uint32(objet.faces.Size()),
						 objet.fixe ? "fixe" : "mobile");
			mObjets.PushBack(objet);
		}
		logger.Infof("[objets] %u objet(s) charge(s) depuis %s", uint32(mObjets.Size()), arrangement);
		return ok && !mObjets.Empty();
	}

} // namespace fournil
