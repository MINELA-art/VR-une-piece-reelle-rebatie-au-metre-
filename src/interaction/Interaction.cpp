// =============================================================================
// Interaction.cpp
// =============================================================================
#include "Interaction.h"

#include "NKLogger/NkLog.h"

namespace fournil {

	namespace {

		// Rayon contre boîte alignée (méthode des dalles). Rend la distance
		// d'entrée t >= 0, ou faux si le rayon manque la boîte.
		bool RayonBoite(const NkVec3f &o, const NkVec3f &d, const NkVec3f &min, const NkVec3f &max, float32 &t) {
			float32 t0 = 0.f, t1 = 1e9f;
			const float32 os[3] = { o.x, o.y, o.z };
			const float32 ds[3] = { d.x, d.y, d.z };
			const float32 mins[3] = { min.x, min.y, min.z };
			const float32 maxs[3] = { max.x, max.y, max.z };
			for (int i = 0; i < 3; ++i) {
				if (ds[i] > -1e-6f && ds[i] < 1e-6f) {
					if (os[i] < mins[i] || os[i] > maxs[i]) return false;
					continue;
				}
				float32 a = (mins[i] - os[i]) / ds[i];
				float32 b = (maxs[i] - os[i]) / ds[i];
				if (a > b) {
					const float32 c = a;
					a = b;
					b = c;
				}
				if (a > t0) t0 = a;
				if (b < t1) t1 = b;
				if (t0 > t1) return false;
			}
			t = t0;
			return true;
		}

		float32 Borner(float32 v, float32 bas, float32 haut) {
			if (haut < bas) return (bas + haut) * 0.5f;
			return v < bas ? bas : (v > haut ? haut : v);
		}

	} // namespace

	void Interaction::Dire(const char *texte) {
		mMessage = texte;
		// Majuscule en tête de phrase (« le four est fixe » -> « Le four ... »).
		if (mMessage.Length() > 0 && mMessage[0] >= 'a' && mMessage[0] <= 'z') {
			mMessage[0] = char(mMessage[0] - 'a' + 'A');
		}
		logger.Infof("[interaction] %s", mMessage.CStr());
	}

	bool Interaction::Chevauche(const Objets &objets, int32 indice, const NkVec3f &centre) const {
		const Objet &o = objets.Liste()[uint32(indice)];
		NkVec3f a0, a1;
		o.Boite(centre, a0, a1);
		for (uint32 i = 0; i < objets.Liste().Size(); ++i) {
			if (int32(i) == indice) continue;
			NkVec3f b0, b1;
			objets.Liste()[i].Boite(b0, b1);
			const bool separes = a1.x <= b0.x || b1.x <= a0.x || a1.z <= b0.z || b1.z <= a0.z;
			if (!separes) return true;
		}
		return false;
	}

	void Interaction::Saisir(Objets &objets) {
		if (mVise < 0) {
			Dire("Regardez un meuble, puis appuyez sur E pour le saisir.");
			return;
		}
		Objet &o = objets.Liste()[uint32(mVise)];
		if (o.fixe) {
			NkString texte(o.libelle);
			texte += " est fixe : on ne peut pas le deplacer.";
			Dire(texte.CStr());
			return;
		}
		mTenu = mVise;
		mDepartTenu = o.position;
		mQuartsDepart = o.quartsDeTour;
		NkString texte("Vous tenez ");
		texte += o.libelle;
		texte += ". Regardez le sol ou le poser, puis E. R le tourne.";
		Dire(texte.CStr());
	}

	void Interaction::Poser(Objets &objets) {
		Objet &o = objets.Liste()[uint32(mTenu)];
		if (!mPlaceLibre) {
			NkString texte("Place occupee : impossible de poser ");
			texte += o.libelle;
			texte += " ici.";
			Dire(texte.CStr());
			return;
		}
		const float32 dx = o.position.x - mDepartTenu.x;
		const float32 dz = o.position.z - mDepartTenu.z;
		logger.Infof("[interaction] %s pose en (%.0f cm, %.0f cm), deplace de %.0f cm", o.nom.CStr(),
					 o.position.x * 100.f, o.position.z * 100.f,
					 nkentseu::math::NkSqrt(dx * dx + dz * dz) * 100.f);
		NkString texte("Meuble pose : ");
		texte += o.libelle;
		texte += ".";
		Dire(texte.CStr());
		mTenu = -1;
	}

	void Interaction::MettreAJour(const NkVec3f &oeil, const NkVec3f &regard, const Commandes &commandes,
								  Objets &objets, const Cotes &cotes, Tete &tete) {
		// 1. Le point du sol visé (y = 0), s'il est dans la pièce et à portée.
		mSolVise = false;
		if (regard.y < -1e-3f) {
			const float32 t = -oeil.y / regard.y;
			if (t <= kPorteeVisee) {
				const NkVec3f p = oeil + regard * t;
				if (p.x >= 0.f && p.x <= cotes.solLongueur && p.z <= 0.f && p.z >= -cotes.solLargeur) {
					mPointSol = p;
					mSolVise = true;
				}
			}
		}

		// 2. Le meuble visé : la boîte la plus proche touchée par le rayon.
		mVise = -1;
		if (mTenu < 0) {
			float32 meilleur = kPorteeVisee;
			for (uint32 i = 0; i < objets.Liste().Size(); ++i) {
				NkVec3f bmin, bmax;
				objets.Liste()[i].Boite(bmin, bmax);
				float32 t = 0.f;
				if (RayonBoite(oeil, regard, bmin, bmax, t) && t < meilleur) {
					meilleur = t;
					mVise = int32(i);
				}
			}
		}

		// 3. Le meuble tenu suit le point du sol visé, sans sortir de la pièce.
		if (mTenu >= 0) {
			Objet &o = objets.Liste()[uint32(mTenu)];
			if (commandes.tourner) {
				o.quartsDeTour = (o.quartsDeTour + 1) & 3;
			}
			if (mSolVise) {
				o.position.x = Borner(mPointSol.x, o.DemiX(), cotes.solLongueur - o.DemiX());
				o.position.z = Borner(mPointSol.z, -cotes.solLargeur + o.DemiZ(), -o.DemiZ());
			}
			mPlaceLibre = !Chevauche(objets, mTenu, o.position);
		}
		else {
			mPlaceLibre = true;
		}

		// 4. Saisir ou poser.
		if (commandes.saisir) {
			if (mTenu >= 0) Poser(objets);
			else Saisir(objets);
		}

		// 5. Téléporter la tête au point du sol visé (pas avec un meuble en main).
		if (commandes.teleporter) {
			if (mTenu >= 0) {
				Dire("Posez d'abord le meuble (E), puis teleportez-vous (T).");
			}
			else if (!mSolVise) {
				Dire("Regardez le sol, a moins de 8 m, puis appuyez sur T.");
			}
			else {
				NkVec3f cible = mPointSol;
				cible.x = Borner(cible.x, kMargeMur, cotes.solLongueur - kMargeMur);
				cible.z = Borner(cible.z, -cotes.solLargeur + kMargeMur, -kMargeMur);
				bool dansUnMeuble = false;
				for (uint32 i = 0; i < objets.Liste().Size(); ++i) {
					NkVec3f bmin, bmax;
					objets.Liste()[i].Boite(bmin, bmax);
					if (cible.x > bmin.x && cible.x < bmax.x && cible.z > bmin.z && cible.z < bmax.z) {
						dansUnMeuble = true;
					}
				}
				if (dansUnMeuble) {
					Dire("Impossible de se teleporter dans un meuble.");
				}
				else {
					tete.Teleporter(cible);
					++mTeleportations;
					Dire("Teleportation.");
				}
			}
		}
	}

} // namespace fournil
