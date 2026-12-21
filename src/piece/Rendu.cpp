// =============================================================================
// Rendu.cpp
// =============================================================================
#include "Rendu.h"

namespace fournil {

	using nkentseu::math::NkVec2f;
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

		NkVec4f Couleur(Role role) {
			auto rvb = [](float32 r, float32 g, float32 b) { return NkVec4f{ r / 255.f, g / 255.f, b / 255.f, 1.f }; };
			switch (role) {
				case Role::SOL: return rvb(200, 170, 120);
				case Role::PLAFOND: return rvb(120, 120, 140);
				case Role::REGLE: return rvb(250, 210, 40);
				case Role::GRADUATION: return rvb(250, 80, 40);
				default: return rvb(230, 230, 230);
			}
		}

		// En dessous, un point est derrière l'œil (plan proche).
		constexpr float32 kWMin = 1e-3f;

		// Division par w, puis pixels de la zone.
		NkVec2f Ecran(const NkVec4f &p, const Zone &zone) {
			const float32 nx = p.x / p.w;
			const float32 ny = p.y / p.w;
			return NkVec2f{ zone.x + (nx * 0.5f + 0.5f) * zone.largeur,
							zone.y + (1.f - (ny * 0.5f + 0.5f)) * zone.hauteur };
		}

		// Les 8 coins et les 12 arêtes d'une boîte.
		void Coins(const Boite &bt, NkVec3f c[8]) {
			const NkVec3f &m = bt.min;
			const NkVec3f &M = bt.max;
			c[0] = NkVec3f(m.x, m.y, m.z);
			c[1] = NkVec3f(M.x, m.y, m.z);
			c[2] = NkVec3f(M.x, m.y, M.z);
			c[3] = NkVec3f(m.x, m.y, M.z);
			c[4] = NkVec3f(m.x, M.y, m.z);
			c[5] = NkVec3f(M.x, M.y, m.z);
			c[6] = NkVec3f(M.x, M.y, M.z);
			c[7] = NkVec3f(m.x, M.y, M.z);
		}
		const int kAretes[12][2] = {
			{ 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 }, { 4, 5 }, { 5, 6 },
			{ 6, 7 }, { 7, 4 }, { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 },
		};

		// Garde la partie du segment d'écran [a, b] qui tombe dans la zone
		// (Liang-Barsky). Faux si rien n'est dans la zone.
		bool CouperALaZone(const Zone &z, NkVec2f &a, NkVec2f &b) {
			const float32 dx = b.x - a.x, dy = b.y - a.y;
			const float32 p[4] = { -dx, dx, -dy, dy };
			const float32 q[4] = { a.x - z.x, z.x + z.largeur - a.x, a.y - z.y, z.y + z.hauteur - a.y };
			float32 t0 = 0.f, t1 = 1.f;
			for (int i = 0; i < 4; ++i) {
				if (p[i] == 0.f) {
					if (q[i] < 0.f) return false;
					continue;
				}
				const float32 t = q[i] / p[i];
				if (p[i] < 0.f) {
					if (t > t1) return false;
					if (t > t0) t0 = t;
				}
				else {
					if (t < t0) return false;
					if (t < t1) t1 = t;
				}
			}
			const NkVec2f debut{ a.x + dx * t0, a.y + dy * t0 };
			b = NkVec2f{ a.x + dx * t1, a.y + dy * t1 };
			a = debut;
			return true;
		}

	} // namespace

	void Rendu::Arete(nkentseu::renderer::NkRender2D *cible, const NkMat4f &vp, const NkVec3f &a, const NkVec3f &b,
					  const Zone &zone, const NkVec4f &couleur) {
		Decouper(cible, Transformer(vp, a), Transformer(vp, b), zone, couleur);
	}

	void Rendu::Decouper(nkentseu::renderer::NkRender2D *cible, NkVec4f ca, NkVec4f cb, const Zone &zone,
						 const NkVec4f &couleur) {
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

		NkVec2f ea = Ecran(ca, zone), eb = Ecran(cb, zone);
		if (CouperALaZone(zone, ea, eb)) {
			cible->DrawLine(ea, eb, couleur, 1.5f);
			++mLignes;
		}
	}

	void Rendu::Preparer(const Piece &piece, const Objets &objets) {
		mLignes = 0;
		if (!mOptim) return;
		// La pièce ne bouge pas : ses coins sont calculés une seule fois.
		const NkVector<Boite> &boites = piece.Boites();
		if (mCoins.Size() != boites.Size() * 8) {
			mCoins.Resize(boites.Size() * 8);
			for (uint32 i = 0; i < boites.Size(); ++i) Coins(boites[i], &mCoins[i * 8]);
		}
		// Les meubles peuvent bouger : une fois par image.
		uint32 total = 0;
		for (uint32 i = 0; i < objets.Liste().Size(); ++i) total += uint32(objets.Liste()[i].sommets.Size());
		if (mSommets.Size() != total) mSommets.Resize(total);
		uint32 n = 0;
		for (uint32 i = 0; i < objets.Liste().Size(); ++i) {
			const Objet &o = objets.Liste()[i];
			for (uint32 k = 0; k < o.sommets.Size(); ++k) mSommets[n++] = o.VersPiece(o.sommets[k]);
		}
	}

	bool Rendu::Projeter(const NkMat4f &vp, const NkVec3f *sommets, uint32 nb, const Zone &zone) {
		if (mProjetes.Size() < nb) mProjetes.Resize(nb);
		uint32 communs = ~0u;
		for (uint32 i = 0; i < nb; ++i) {
			Projete &p = mProjetes[i];
			p.clip = Transformer(vp, sommets[i]);
			const NkVec4f &c = p.clip;
			p.cotes = (c.x < -c.w ? 1u : 0u) | (c.x > c.w ? 2u : 0u) | (c.y < -c.w ? 4u : 0u) | (c.y > c.w ? 8u : 0u) |
					  (c.w < kWMin ? 16u : 0u);
			if (p.cotes == 0) p.ecran = Ecran(c, zone);
			communs &= p.cotes;
		}
		return communs == 0;
	}

	void Rendu::AreteProjetee(nkentseu::renderer::NkRender2D *cible, uint32 a, uint32 b, const Zone &zone,
							  const NkVec4f &couleur) {
		const Projete &pa = mProjetes[a];
		const Projete &pb = mProjetes[b];
		if (pa.cotes & pb.cotes) return; // les deux bouts sortent du même côté
		if ((pa.cotes | pb.cotes) == 0) {
			cible->DrawLine(pa.ecran, pb.ecran, couleur, 1.5f);
			++mLignes;
			return;
		}
		Decouper(cible, pa.clip, pb.clip, zone, couleur);
	}

	void Rendu::DessinerOeil(nkentseu::renderer::NkRender2D *cible, const Piece &piece, const Oeil &oeil,
							 const Zone &zone) {
		const NkVector<Boite> &boites = piece.Boites();
		for (uint32 i = 0; i < boites.Size(); ++i) {
			const Boite &bt = boites[i];
			const NkVec4f couleur = Couleur(bt.role);
			if (mOptim) {
				if (!Projeter(oeil.vueProjection, &mCoins[i * 8], 8, zone)) continue;
				for (const auto &arete : kAretes) AreteProjetee(cible, uint32(arete[0]), uint32(arete[1]), zone, couleur);
				continue;
			}
			NkVec3f c[8];
			Coins(bt, c);
			for (const auto &arete : kAretes) {
				Arete(cible, oeil.vueProjection, c[arete[0]], c[arete[1]], zone, couleur);
			}
		}
		cible->DrawRect({ zone.x, zone.y, zone.largeur, zone.hauteur }, { 0.5f, 0.5f, 0.55f, 1.f }, 1.f);
	}

	void Rendu::DessinerObjets(nkentseu::renderer::NkRender2D *cible, const Objets &objets,
							   const Interaction &interaction, const Oeil &oeil, const Zone &zone) {
		const NkVec4f fixe{ 0.85f, 0.35f, 0.25f, 1.f };
		const NkVec4f mobile{ 0.45f, 0.75f, 0.95f, 1.f };
		const NkVec4f vise{ 1.00f, 0.90f, 0.20f, 1.f };
		const NkVec4f tenu{ 0.30f, 0.95f, 0.40f, 1.f };
		const NkVec4f refuse{ 1.00f, 0.20f, 0.20f, 1.f };

		uint32 premier = 0; // premier sommet du meuble dans mSommets
		for (uint32 i = 0; i < objets.Liste().Size(); ++i) {
			const Objet &o = objets.Liste()[i];
			NkVec4f couleur = o.fixe ? fixe : mobile;
			if (int32(i) == interaction.Vise()) couleur = vise;
			if (int32(i) == interaction.Tenu()) couleur = interaction.PlaceLibre() ? tenu : refuse;
			if (mOptim) {
				const uint32 nb = uint32(o.sommets.Size());
				if (Projeter(oeil.vueProjection, &mSommets[premier], nb, zone)) {
					for (uint32 k = 0; k + 1 < o.aretes.Size(); k += 2)
						AreteProjetee(cible, o.aretes[k], o.aretes[k + 1], zone, couleur);
				}
				premier += nb;
				continue;
			}
			for (uint32 k = 0; k + 1 < o.aretes.Size(); k += 2) {
				const NkVec3f a = o.VersPiece(o.sommets[o.aretes[k]]);
				const NkVec3f b = o.VersPiece(o.sommets[o.aretes[k + 1]]);
				Arete(cible, oeil.vueProjection, a, b, zone, couleur);
			}
		}

		// Cible de téléportation : un cercle de 25 cm au sol.
		if (interaction.SolVise() && interaction.Tenu() < 0) {
			const NkVec4f cyan{ 0.30f, 0.90f, 0.95f, 1.f };
			const NkVec3f &p = interaction.PointSol();
			constexpr int kSegments = 20;
			constexpr float32 kRayon = 0.25f;
			for (int s = 0; s < kSegments; ++s) {
				const float32 a0 = 6.2831853f * float32(s) / kSegments;
				const float32 a1 = 6.2831853f * float32(s + 1) / kSegments;
				const NkVec3f q0(p.x + kRayon * nkentseu::math::NkCos(a0), 0.005f, p.z + kRayon * nkentseu::math::NkSin(a0));
				const NkVec3f q1(p.x + kRayon * nkentseu::math::NkCos(a1), 0.005f, p.z + kRayon * nkentseu::math::NkSin(a1));
				Arete(cible, oeil.vueProjection, q0, q1, zone, cyan);
			}
		}

		// Réticule au centre de la zone : c'est là que vise le regard.
		const float32 cx = zone.x + zone.largeur * 0.5f;
		const float32 cy = zone.y + zone.hauteur * 0.5f;
		const NkVec4f blanc{ 1.f, 1.f, 1.f, 0.9f };
		cible->DrawLine(NkVec2f{ cx - 8.f, cy }, NkVec2f{ cx + 8.f, cy }, blanc, 1.5f);
		cible->DrawLine(NkVec2f{ cx, cy - 8.f }, NkVec2f{ cx, cy + 8.f }, blanc, 1.5f);
		mLignes += 2;
	}

	void Rendu::DessinerTete(nkentseu::renderer::NkRender2D *cible, const PoseTete &tete, const Oeil &oeil,
							 const Zone &zone, const NkVec4f &couleur) {
		const NkVec3f avant = tete.regard.Normalized();
		const NkVec3f droite = avant.Cross(tete.haut).Normalized();
		const NkVec3f haut = droite.Cross(avant);
		const NkVec3f x = droite * 0.10f, y = haut * 0.125f, z = avant * 0.11f; // demi-côtés
		const NkVec3f &o = tete.centre;
		const NkVec3f c[8] = {
			o - x - y - z, o + x - y - z, o + x - y + z, o - x - y + z,
			o - x + y - z, o + x + y - z, o + x + y + z, o - x + y + z,
		};
		for (const auto &arete : kAretes) {
			Arete(cible, oeil.vueProjection, c[arete[0]], c[arete[1]], zone, couleur);
		}
		Arete(cible, oeil.vueProjection, o + z, o + z + avant * 0.40f, zone, couleur);
	}

} // namespace fournil
