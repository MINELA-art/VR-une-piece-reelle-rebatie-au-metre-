// =============================================================================
// Rendu.cpp
// =============================================================================
#include "Rendu.h"

namespace fournil {

	using nkentseu::math::NkVec2f;
	using nkentseu::math::NkVec4f;

	namespace {

		float32 Min(float32 a, float32 b) { return a < b ? a : b; }
		float32 Max(float32 a, float32 b) { return a > b ? a : b; }
		float32 Abs(float32 a) { return a < 0.f ? -a : a; }
		int32 Plafond(float32 v) {
			const int32 i = int32(v);
			return float32(i) < v ? i + 1 : i;
		}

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

		// La couleur d'un meuble dit son état.
		NkVec4f CouleurMeuble(const Objet &o, int32 indice, const Interaction &interaction) {
			if (indice == interaction.Tenu())
				return interaction.PlaceLibre() ? NkVec4f{ 0.30f, 0.95f, 0.40f, 1.f } : NkVec4f{ 1.00f, 0.20f, 0.20f, 1.f };
			if (indice == interaction.Vise()) return NkVec4f{ 1.00f, 0.90f, 0.20f, 1.f };
			return o.fixe ? NkVec4f{ 0.85f, 0.35f, 0.25f, 1.f } : NkVec4f{ 0.45f, 0.75f, 0.95f, 1.f };
		}

		NkVec4f Foncer(const NkVec4f &c, float32 force) {
			return NkVec4f{ c.x * force, c.y * force, c.z * force, c.w };
		}

		// La boîte A peut-elle cacher la boîte B, vue de l'œil ? Non dès qu'un plan
		// les sépare et que l'œil n'est pas du côté de A.
		bool PeutCacher(const NkVec3f &a0, const NkVec3f &a1, const NkVec3f &b0, const NkVec3f &b1, const NkVec3f &o) {
			const float32 A0[3] = { a0.x, a0.y, a0.z }, A1[3] = { a1.x, a1.y, a1.z };
			const float32 B0[3] = { b0.x, b0.y, b0.z }, B1[3] = { b1.x, b1.y, b1.z };
			const float32 O[3] = { o.x, o.y, o.z };
			constexpr float32 e = 1e-4f;
			for (int k = 0; k < 3; ++k) {
				if (A1[k] <= B0[k] + e && O[k] >= A1[k] - e) return false;
				if (A0[k] >= B1[k] - e && O[k] <= A0[k] + e) return false;
			}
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
		mFaces = 0;
		if (mPlein && mMurs.Pans().Empty()) mMurs.Construire(piece);
		if (!mOptim && !mPlein) return;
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
		// Pleins : les arêtes des murs d'abord (dehors, elles ne se voient plus que
		// par la porte et les fenêtres), puis leur matière, puis le sol et la règle.
		const uint32 passes = mPlein ? 2u : 1u;
		for (uint32 n = 0; n < passes * uint32(boites.Size()); ++n) {
			const uint32 i = n % uint32(boites.Size());
			const Boite &bt = boites[i];
			if (mPlein) {
				if (n == boites.Size()) {
					for (uint32 k = 0; k < mMurs.Pans().Size(); ++k) {
						const Pan &pan = mMurs.Pans()[k];
						if ((oeil.position - pan.coins[0]).Dot(pan.normale) <= 0.f) continue; // vu de dehors
						if (!Projeter(oeil.vueProjection, pan.coins, 4, zone)) continue;
						for (uint32 f = 0; f < pan.nombre; ++f) {
							const Facette &facette = mMurs.Facettes()[pan.premiere + f];
							Polygone(cible, oeil.vueProjection, facette.p, 4, zone, facette.couleur);
						}
					}
					// Les joints après tous les aplats : le moteur les envoie en un seul lot.
					for (uint32 k = 0; k < mMurs.Pans().Size(); ++k) {
						const Pan &pan = mMurs.Pans()[k];
						if ((oeil.position - pan.coins[0]).Dot(pan.normale) <= 0.f) continue;
						if (!Projeter(oeil.vueProjection, pan.coins, 4, zone)) continue;
						for (uint32 j = 0; j < pan.nombreJoints; ++j) {
							const Joint &joint = mMurs.Joints()[pan.premierJoint + j];
							Arete(cible, oeil.vueProjection, joint.a, joint.b, zone, pan.couleurJoint);
						}
					}
				}
				const bool enveloppe = bt.role == Role::MUR || bt.role == Role::PLAFOND;
				if (enveloppe != (n < boites.Size())) continue;
			}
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

		DessinerCible(cible, interaction, oeil, zone);
		Reticule(cible, zone);
	}

	void Rendu::DessinerCible(nkentseu::renderer::NkRender2D *cible, const Interaction &interaction, const Oeil &oeil,
							  const Zone &zone) {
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

	}

	void Rendu::Reticule(nkentseu::renderer::NkRender2D *cible, const Zone &zone) {
		// Réticule au centre de la zone : c'est là que vise le regard.
		const float32 cx = zone.x + zone.largeur * 0.5f;
		const float32 cy = zone.y + zone.hauteur * 0.5f;
		const NkVec4f blanc{ 1.f, 1.f, 1.f, 0.9f };
		if (mPlein) { // un bord sombre : le réticule blanc se perdrait sur le carrelage
			const NkVec4f noir{ 0.f, 0.f, 0.f, 0.8f };
			cible->DrawLine(NkVec2f{ cx - 10.f, cy }, NkVec2f{ cx + 10.f, cy }, noir, 4.5f);
			cible->DrawLine(NkVec2f{ cx, cy - 10.f }, NkVec2f{ cx, cy + 10.f }, noir, 4.5f);
		}
		cible->DrawLine(NkVec2f{ cx - 8.f, cy }, NkVec2f{ cx + 8.f, cy }, blanc, 1.5f);
		cible->DrawLine(NkVec2f{ cx, cy - 8.f }, NkVec2f{ cx, cy + 8.f }, blanc, 1.5f);
		mLignes += 2;
	}

	void Rendu::Polygone(nkentseu::renderer::NkRender2D *cible, const NkMat4f &vp, const NkVec3f *p, uint32 nb,
						 const Zone &zone, const NkVec4f &couleur) {
		// Chaque plan de découpe ajoute au plus un sommet : 8 + 5 suffisent.
		constexpr uint32 kMax = 16;
		if (nb < 3 || nb > 8) return;
		NkVec4f a[kMax], b[kMax];
		uint32 communs = ~0u, tous = 0;
		for (uint32 i = 0; i < nb; ++i) {
			a[i] = Transformer(vp, p[i]);
			const NkVec4f &c = a[i];
			const uint32 cotes = (c.x < -c.w ? 1u : 0u) | (c.x > c.w ? 2u : 0u) | (c.y < -c.w ? 4u : 0u) |
								 (c.y > c.w ? 8u : 0u) | (c.w < kWMin ? 16u : 0u);
			communs &= cotes;
			tous |= cotes;
		}
		if (communs != 0) return;
		uint32 n = nb;
		if (tous != 0) {
			// Sutherland-Hodgman : le plan proche d'abord, puis les quatre côtés.
			for (uint32 plan = 0; plan < 5 && n >= 3; ++plan) {
				auto Dedans = [plan](const NkVec4f &c) {
					switch (plan) {
						case 0: return c.w - kWMin;
						case 1: return c.w + c.x;
						case 2: return c.w - c.x;
						case 3: return c.w + c.y;
						default: return c.w - c.y;
					}
				};
				uint32 m = 0;
				for (uint32 i = 0; i < n && m + 2 <= kMax; ++i) {
					const NkVec4f &c = a[i], &d = a[(i + 1) % n];
					const float32 dc = Dedans(c), dd = Dedans(d);
					if (dc >= 0.f) b[m++] = c;
					if ((dc >= 0.f) != (dd >= 0.f)) b[m++] = Melanger(c, d, dc / (dc - dd));
				}
				n = m;
				for (uint32 i = 0; i < n; ++i) a[i] = b[i];
			}
			if (n < 3) return;
		}
		NkVec2f e[kMax];
		for (uint32 i = 0; i < n; ++i) e[i] = Ecran(a[i], zone);
		// FillTriangle ouvre un lot par triangle, FillRect se fond dans le lot en
		// cours : le polygone, convexe, est donc rempli par bandes horizontales
		// (DECISIONS.md, S5). Une bande grandit tant que ses bords bougent de moins
		// d'un demi-pixel (un mur vu de face tient en une seule) et prend ses bords
		// les plus larges, sinon un trait dessiné dessous passerait dans les angles.
		float32 haut = e[0].y, bas = e[0].y;
		for (uint32 i = 1; i < n; ++i) {
			haut = Min(haut, e[i].y);
			bas = Max(bas, e[i].y);
		}
		const int32 y0 = Plafond(haut - 0.5f), y1 = Plafond(bas - 0.5f);
		int32 debut = y0;
		float32 g0 = 0.f, d0 = 0.f, gMin = 0.f, dMax = 0.f;
		auto Bande = [&](int32 fin) {
			if (fin > debut && dMax > gMin)
				cible->FillRect({ gMin, float32(debut), dMax - gMin, float32(fin - debut) }, couleur);
		};
		for (int32 y = y0; y < y1; ++y) {
			const float32 milieu = float32(y) + 0.5f;
			float32 g = 1.0e9f, d = -1.0e9f;
			for (uint32 i = 0; i < n; ++i) {
				const NkVec2f &p = e[i], &q = e[(i + 1) % n];
				if ((p.y <= milieu) == (q.y <= milieu)) continue;
				const float32 x = p.x + (q.x - p.x) * (milieu - p.y) / (q.y - p.y);
				g = Min(g, x);
				d = Max(d, x);
			}
			if (y == y0 || Abs(g - g0) > 0.5f || Abs(d - d0) > 0.5f) {
				Bande(y);
				debut = y;
				g0 = gMin = g;
				d0 = dMax = d;
			}
			else {
				gMin = Min(gMin, g);
				dMax = Max(dMax, d);
			}
		}
		Bande(y1);
		++mFaces;
	}

	void Rendu::Ordonner(const NkVec3f &oeil) {
		const uint32 nb = uint32(mAPeindre.Size());
		auto Cache = [this, &oeil](uint32 i, uint32 j) {
			const APeindre &a = mAPeindre[i], &b = mAPeindre[j];
			return PeutCacher(a.min, a.max, b.min, b.max, oeil);
		};
		auto Distance = [this, &oeil](uint32 i) {
			const NkVec3f d = (mAPeindre[i].min + mAPeindre[i].max) * 0.5f - oeil;
			return d.Dot(d);
		};
		constexpr uint32 kPeint = ~0u;
		mOrdre.Clear();
		mCache.Resize(nb);
		for (uint32 i = 0; i < nb; ++i) {
			mCache[i] = 0;
			for (uint32 j = 0; j < nb; ++j) mCache[i] += (i != j && Cache(i, j)) ? 1u : 0u;
		}
		// On peint d'abord ce qui ne peut plus cacher personne. En cas de cercle
		// (ou d'un meuble tenu dans un autre), le plus lointain des moins gênants.
		for (uint32 k = 0; k < nb; ++k) {
			uint32 choix = kPeint;
			for (uint32 i = 0; i < nb; ++i) {
				if (mCache[i] == kPeint) continue;
				if (choix == kPeint || mCache[i] < mCache[choix] ||
					(mCache[i] == mCache[choix] && Distance(i) > Distance(choix)))
					choix = i;
			}
			mOrdre.PushBack(choix);
			mCache[choix] = kPeint;
			for (uint32 i = 0; i < nb; ++i) {
				if (mCache[i] != kPeint && mCache[i] > 0 && Cache(i, choix)) --mCache[i];
			}
		}
	}

	void Rendu::DessinerMeublesPleins(nkentseu::renderer::NkRender2D *cible, const Objets &objets,
									  const Interaction &interaction, const Oeil &oeil, const Zone &zone,
									  const PoseTete *autre, const NkVec4f &couleurAutre) {
		mAPeindre.Clear();
		for (uint32 i = 0; i < objets.Liste().Size(); ++i) {
			const Objet &o = objets.Liste()[i];
			for (uint32 m = 0; m < o.morceaux.Size(); ++m) {
				const NkVec3f a = o.VersPiece(o.morceaux[m].min), b = o.VersPiece(o.morceaux[m].max);
				APeindre p;
				p.min = NkVec3f(a.x < b.x ? a.x : b.x, a.y, a.z < b.z ? a.z : b.z);
				p.max = NkVec3f(a.x > b.x ? a.x : b.x, b.y, a.z > b.z ? a.z : b.z);
				p.objet = int32(i);
				p.morceau = m;
				mAPeindre.PushBack(p);
			}
		}
		if (autre != nullptr) {
			APeindre p;
			p.min = autre->centre - NkVec3f(0.15f, 0.15f, 0.15f);
			p.max = autre->centre + NkVec3f(0.15f, 0.15f, 0.15f);
			mAPeindre.PushBack(p);
		}
		Ordonner(oeil.position);

		for (uint32 k = 0; k < mOrdre.Size(); ++k) {
			const APeindre &p = mAPeindre[mOrdre[k]];
			if (p.objet < 0) {
				DessinerTete(cible, *autre, oeil, zone, couleurAutre);
				continue;
			}
			const Objet &o = objets.Liste()[uint32(p.objet)];
			const Morceau &m = o.morceaux[p.morceau];
			const NkVec4f couleur = CouleurMeuble(o, p.objet, interaction);
			// Une plaque sans épaisseur (les portes du four) est plus foncée que
			// le bloc qui la porte.
			const bool plaque = p.max.x - p.min.x < 1e-4f || p.max.y - p.min.y < 1e-4f || p.max.z - p.min.z < 1e-4f;
			const NkVec3f centre = (p.min + p.max) * 0.5f;
			NkVec3f vus[8];
			for (uint32 f = 0; f < m.faces.Size(); ++f) {
				const Face &face = o.faces[m.faces[f]];
				if (face.nombre < 3 || face.nombre > 8) continue;
				for (uint32 s = 0; s < face.nombre; ++s) vus[s] = o.VersPiece(o.sommets[o.indices[face.premier + s]]);
				NkVec3f normale = (vus[1] - vus[0]).Cross(vus[2] - vus[0]).Normalized();
				if (!plaque) {
					if (normale.Dot(vus[0] - centre) < 0.f) normale = normale * -1.f; // vers dehors
					if (normale.Dot(oeil.position - vus[0]) <= 0.f) continue;		  // face arrière
				}
				// Lumière d'en haut : dessus clair, côtés plus sombres.
				const float32 cote = normale.x < 0.f ? -normale.x : normale.x;
				const float32 force = plaque ? 0.50f : (normale.y > 0.5f ? 1.f : (normale.y < -0.5f ? 0.45f : 0.82f - 0.17f * cote));
				Polygone(cible, oeil.vueProjection, vus, face.nombre, zone, Foncer(couleur, force));
				for (uint32 s = 0; s < face.nombre; ++s)
					Arete(cible, oeil.vueProjection, vus[s], vus[(s + 1) % face.nombre], zone, Foncer(couleur, 0.30f));
			}
			if (!m.faces.Empty()) continue;
			for (uint32 a = 0; a + 1 < m.aretes.Size(); a += 2)
				Arete(cible, oeil.vueProjection, o.VersPiece(o.sommets[m.aretes[a]]),
					  o.VersPiece(o.sommets[m.aretes[a + 1]]), zone, Foncer(couleur, 0.55f));
		}
		Reticule(cible, zone);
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
