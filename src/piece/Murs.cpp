// =============================================================================
// Murs.cpp
// =============================================================================
#include "Murs.h"

#include "NKLogger/NkLog.h"

namespace fournil {

	using nkentseu::int32;
	using nkentseu::math::NkVec4f;

	namespace {

		constexpr float32 kEps = 1e-4f;

		float32 Min(float32 a, float32 b) { return a < b ? a : b; }
		float32 Max(float32 a, float32 b) { return a > b ? a : b; }
		bool Pareil(float32 a, float32 b) { return a - b < kEps && b - a < kEps; }
		int32 Plancher(float32 v) {
			const int32 i = int32(v);
			return float32(i) > v ? i - 1 : i;
		}

		// Un nombre entre 0 et 1, toujours le même pour la même case.
		float32 Hasard(int32 x, int32 y, uint32 graine) {
			uint32 h = uint32(x) * 374761393u + uint32(y) * 668265263u + graine * 2246822519u;
			h = (h ^ (h >> 13)) * 1274126177u;
			h ^= h >> 16;
			return float32(h & 0xFFFFu) / 65535.f;
		}

		// L'ampoule du plafond : plus un point du mur est loin d'elle ou vu de
		// biais, plus il est sombre. Entre 0,55 et 1.
		float32 Lumiere(const NkVec3f &p, const NkVec3f &normale, const NkVec3f &ampoule) {
			const NkVec3f v = ampoule - p;
			const float32 d = nkentseu::math::NkSqrt(v.Dot(v));
			const float32 face = d > kEps ? Max(0.f, v.Dot(normale) / d) : 1.f;
			return 0.55f + 0.45f * Min(1.f, 1.6f * face / (1.f + 0.10f * d * d));
		}

	} // namespace

	void Murs::Construire(const Piece &piece) {
		mPans.Clear();
		mFacettes.Clear();
		mJoints.Clear();
		const Cotes &c = piece.LesCotes();
		const NkVec3f ampoule(c.solLongueur * 0.5f, c.plafondHauteur - 0.40f, -c.solLargeur * 0.5f);

		for (uint32 i = 0; i < piece.Boites().Size(); ++i) {
			const Boite &b = piece.Boites()[i];
			if (b.role != Role::MUR) continue;

			// Quelle face de cette boîte regarde l'intérieur ? w est la place du
			// mur ; u court le long du mur, v est la hauteur.
			uint32 mur = 0;
			bool axeX = true;
			float32 w = 0.f;
			NkVec3f normale(0.f, 0.f, 1.f); // mur du fond
			if (Pareil(b.max.z, -c.solLargeur)) {
				w = b.max.z;
			}
			else if (Pareil(b.min.z, 0.f)) { // mur de la porte
				mur = 1;
				w = b.min.z;
				normale = NkVec3f(0.f, 0.f, -1.f);
			}
			else if (Pareil(b.max.x, 0.f)) { // mur gauche
				mur = 2;
				axeX = false;
				w = b.max.x;
				normale = NkVec3f(1.f, 0.f, 0.f);
			}
			else if (Pareil(b.min.x, c.solLongueur)) { // mur droit
				mur = 3;
				axeX = false;
				w = b.min.x;
				normale = NkVec3f(-1.f, 0.f, 0.f);
			}
			else {
				continue;
			}
			// Les murs dépassent dans les angles : on ne garde que ce qui se voit.
			const float32 u0 = axeX ? Max(b.min.x, 0.f) : Max(b.min.z, -c.solLargeur);
			const float32 u1 = axeX ? Min(b.max.x, c.solLongueur) : Min(b.max.z, 0.f);
			const float32 v0 = Max(b.min.y, 0.f), v1 = Min(b.max.y, c.plafondHauteur);
			if (u1 - u0 < kEps || v1 - v0 < kEps) continue;

			auto P = [axeX, w](float32 u, float32 v) { return axeX ? NkVec3f(u, v, w) : NkVec3f(w, v, u); };
			// Une seule lumière par mur : ses morceaux doivent se raccorder.
			const float32 milieu = axeX ? c.solLongueur * 0.5f : -c.solLargeur * 0.5f;
			const float32 lum = Lumiere(P(milieu, 1.2f), normale, ampoule);
			auto Ajouter = [&](float32 a0, float32 a1, float32 h0, float32 h1, float32 r, float32 g, float32 bl) {
				a0 = Max(a0, u0);
				a1 = Min(a1, u1);
				if (a1 - a0 < kEps || h1 - h0 < kEps) return;
				Facette f;
				f.p[0] = P(a0, h0);
				f.p[1] = P(a1, h0);
				f.p[2] = P(a1, h1);
				f.p[3] = P(a0, h1);
				f.couleur = NkVec4f{ r * lum, g * lum, bl * lum, 1.f };
				mFacettes.PushBack(f);
			};

			Pan pan;
			pan.premiere = uint32(mFacettes.Size());
			pan.premierJoint = uint32(mJoints.Size());
			pan.normale = normale;
			pan.coins[0] = P(u0, v0);
			pan.coins[1] = P(u1, v0);
			pan.coins[2] = P(u1, v1);
			pan.coins[3] = P(u0, v1);
			pan.couleurJoint = NkVec4f{ 0.40f * lum, 0.39f * lum, 0.37f * lum, 1.f };

			const bool carreaux = c.carreauLargeur > 0.02f && c.carreauHauteur > 0.02f;
			const float32 limite = carreaux ? Min(v1, Max(v0, c.carrelageHauteur)) : v0;

			// Le carrelage. La grille part du sol et de l'angle : elle se raccorde
			// d'un morceau de mur à l'autre, autour de la porte et des fenêtres.
			if (limite - v0 > kEps) {
				const float32 cl = c.carreauLargeur, ch = c.carreauHauteur;
				Ajouter(u0, u1, v0, limite, 0.93f, 0.92f, 0.88f);
				const int32 k0 = Plancher(u0 / cl + kEps), k1 = Plancher(u1 / cl - kEps);
				const int32 r0 = Plancher(v0 / ch + kEps), r1 = Plancher(limite / ch - kEps);
				// Un carreau sur douze environ est jauni ou plus terne.
				for (int32 r = r0; r <= r1; ++r) {
					for (int32 k = k0; k <= k1; ++k) {
						const float32 h = Hasard(k, r, mur + 10u);
						if (h < 0.92f) continue;
						const float32 h0 = Max(v0, float32(r) * ch), h1 = Min(limite, float32(r + 1) * ch);
						if (h > 0.96f) Ajouter(float32(k) * cl, float32(k + 1) * cl, h0, h1, 0.90f, 0.84f, 0.74f);
						else Ajouter(float32(k) * cl, float32(k + 1) * cl, h0, h1, 0.84f, 0.84f, 0.81f);
					}
				}
				auto Tracer = [&](float32 ua, float32 va, float32 ub, float32 vb) {
					Joint j;
					j.a = P(ua, va);
					j.b = P(ub, vb);
					mJoints.PushBack(j);
				};
				for (int32 k = k0; k <= k1 + 1; ++k) {
					const float32 u = float32(k) * cl;
					if (u > u0 - kEps && u < u1 + kEps) Tracer(u, v0, u, limite);
				}
				for (int32 r = r0; r <= r1 + 1; ++r) {
					const float32 v = float32(r) * ch;
					if (v > v0 + kEps && v < limite + kEps) Tracer(u0, v, u1, v);
				}
			}

			// L'enduit, et quelques reprises plus claires ou plus sombres.
			if (v1 - limite > kEps) {
				Ajouter(u0, u1, limite, v1, 0.48f, 0.455f, 0.42f);
				for (int32 k = 0; k < 4; ++k) {
					const float32 debut = axeX ? 0.f : -c.solLargeur;
					const float32 longueur = axeX ? c.solLongueur : c.solLargeur;
					const float32 a = debut + longueur * Hasard(k, 0, mur + 20u);
					const float32 b0 = c.carrelageHauteur + (c.plafondHauteur - c.carrelageHauteur) * 0.7f * Hasard(k, 1, mur + 20u);
					const float32 t = 0.44f + 0.08f * Hasard(k, 2, mur + 20u);
					Ajouter(a, a + 0.4f + 0.8f * Hasard(k, 3, mur + 20u), Max(limite, b0),
							Min(v1, b0 + 0.15f + 0.3f * Hasard(k, 4, mur + 20u)), t, t * 0.95f, t * 0.88f);
				}
			}
			pan.nombreJoints = uint32(mJoints.Size()) - pan.premierJoint;
			pan.nombre = uint32(mFacettes.Size()) - pan.premiere;
			mPans.PushBack(pan);
		}
		logger.Infof("[murs] %u pans, %u facettes, %u joints ; carreaux de %.0f x %.0f cm jusqu'a %.0f cm", uint32(mPans.Size()),
					 uint32(mFacettes.Size()), uint32(mJoints.Size()), double(c.carreauLargeur * 100.f), double(c.carreauHauteur * 100.f),
					 double(c.carrelageHauteur * 100.f));
	}

} // namespace fournil
