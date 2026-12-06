// =============================================================================
// Rendu.cpp
// =============================================================================
#include "Rendu.h"

namespace fournil {

	using nkentseu::math::NkVec4f;

	namespace {

		NkVec4f Transformer(const NkMat4f &m, const NkVec3f &p) {
			NkVec4f r;
			r.x = m.mat[0][0] * p.x + m.mat[1][0] * p.y + m.mat[2][0] * p.z + m.mat[3][0];
			r.y = m.mat[0][1] * p.x + m.mat[1][1] * p.y + m.mat[2][1] * p.z + m.mat[3][1];
			r.z = m.mat[0][2] * p.x + m.mat[1][2] * p.y + m.mat[2][2] * p.z + m.mat[3][2];
			r.w = m.mat[0][3] * p.x + m.mat[1][3] * p.y + m.mat[2][3] * p.z + m.mat[3][3];
			return r;
		}

		NkVec4f Melanger(const NkVec4f &a, const NkVec4f &b, float32 t) {
			NkVec4f r;
			r.x = a.x + (b.x - a.x) * t;
			r.y = a.y + (b.y - a.y) * t;
			r.z = a.z + (b.z - a.z) * t;
			r.w = a.w + (b.w - a.w) * t;
			return r;
		}

		void Couleur(Role role, uint8 &r, uint8 &g, uint8 &b) {
			switch (role) {
				case Role::SOL: r = 200; g = 170; b = 120; break;
				case Role::PLAFOND: r = 120; g = 120; b = 140; break;
				case Role::REGLE: r = 250; g = 210; b = 40; break;
				case Role::GRADUATION: r = 250; g = 80; b = 40; break;
				default: r = 230; g = 230; b = 230; break;
			}
		}

	} // namespace

	void Rendu::Arete(const NkMat4f &vp, const NkVec3f &a, const NkVec3f &b, const Zone &zone, uint8 r, uint8 g,
					  uint8 bl) {
		constexpr float32 kWMin = 1e-3f;
		NkVec4f ca = Transformer(vp, a);
		NkVec4f cb = Transformer(vp, b);
		if (ca.w < kWMin && cb.w < kWMin) {
			return;
		}
		// Découpe contre le plan proche : le point derrière l'œil est ramené
		// sur w = kWMin le long du segment.
		if (ca.w < kWMin) {
			ca = Melanger(ca, cb, (kWMin - ca.w) / (cb.w - ca.w));
		}
		else if (cb.w < kWMin) {
			cb = Melanger(cb, ca, (kWMin - cb.w) / (ca.w - cb.w));
		}

		auto Ecran = [&zone, r, g, bl](const NkVec4f &c) {
			nkentseu::renderer::NkVertex s;
			const float32 nx = c.x / c.w;
			const float32 ny = c.y / c.w;
			s.x = zone.x + (nx * 0.5f + 0.5f) * zone.largeur;
			s.y = zone.y + (1.f - (ny * 0.5f + 0.5f)) * zone.hauteur;
			s.u = 0.f;
			s.v = 0.f;
			s.r = r;
			s.g = g;
			s.b = bl;
			s.a = 255;
			return s;
		};
		mSommets.PushBack(Ecran(ca));
		mSommets.PushBack(Ecran(cb));
	}

	void Rendu::DessinerOeil(nkentseu::renderer::NkRenderWindow &cible, const Piece &piece, const Oeil &oeil,
							 const Zone &zone) {
		mSommets.Clear();
		const NkVector<Boite> &boites = piece.Boites();
		for (uint32 i = 0; i < boites.Size(); ++i) {
			const Boite &bt = boites[i];
			uint8 r, g, b;
			Couleur(bt.role, r, g, b);
			const NkVec3f &m = bt.min;
			const NkVec3f &M = bt.max;
			const NkVec3f c[8] = {
				NkVec3f(m.x, m.y, m.z), NkVec3f(M.x, m.y, m.z), NkVec3f(M.x, m.y, M.z), NkVec3f(m.x, m.y, M.z),
				NkVec3f(m.x, M.y, m.z), NkVec3f(M.x, M.y, m.z), NkVec3f(M.x, M.y, M.z), NkVec3f(m.x, M.y, M.z),
			};
			static const int kAretes[12][2] = {
				{ 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 }, { 4, 5 }, { 5, 6 },
				{ 6, 7 }, { 7, 4 }, { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 },
			};
			for (const auto &arete : kAretes) {
				Arete(oeil.vueProjection, c[arete[0]], c[arete[1]], zone, r, g, b);
			}
		}
		if (!mSommets.Empty()) {
			cible.Draw(mSommets.Data(), uint32(mSommets.Size()), nkentseu::renderer::NkPrimitiveType::NK_LINES);
		}
	}

} // namespace fournil
