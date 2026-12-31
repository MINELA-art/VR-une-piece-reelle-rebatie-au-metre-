// =============================================================================
// Panneau.cpp
// =============================================================================
#include "Panneau.h"

namespace fournil {

	using nkentseu::math::NkVec2f;
	using nkentseu::math::NkVec4f;

	namespace {

		const char *const kLignes[Panneau::kLignesFixes] = {
			"REAMENAGER LE FOURNIL",
			"Regardez un meuble : il devient jaune.",
			"E : le saisir, puis E : le poser au sol.",
			"R : tourner le meuble que vous tenez.",
			"T : aller au cercle bleu, sur le sol.",
			"Le four et le petrin sont fixes.",
			"G : garder. L : recharger. O : depart.",
		};

		// Couleurs du texte : 0xRRGGBBAA.
		constexpr nkentseu::uint32 kBlanc = 0xFFFFFFFFu;
		constexpr nkentseu::uint32 kJaune = 0xFFD040FFu;
		constexpr nkentseu::uint32 kBleuClair = 0x80D8FFFFu; // lignes de la fournée

	} // namespace

	bool ProjeterPoint(const Oeil &oeil, const Zone &zone, const NkVec3f &p, NkVec2f &ecran) {
		const NkMat4f &m = oeil.vueProjection;
		const float32 x = m.mat[0][0] * p.x + m.mat[1][0] * p.y + m.mat[2][0] * p.z + m.mat[3][0];
		const float32 y = m.mat[0][1] * p.x + m.mat[1][1] * p.y + m.mat[2][1] * p.z + m.mat[3][1];
		const float32 w = m.mat[0][3] * p.x + m.mat[1][3] * p.y + m.mat[2][3] * p.z + m.mat[3][3];
		if (w < 1e-3f) return false;
		ecran.x = zone.x + (x / w * 0.5f + 0.5f) * zone.largeur;
		ecran.y = zone.y + (1.f - (y / w * 0.5f + 0.5f)) * zone.hauteur;
		return true;
	}

	void Panneau::Placer(const Cotes &cotes, float32 centreX) {
		mCentre = NkVec3f(centreX, kBas + kHauteur * 0.5f, -cotes.solLargeur + 0.02f);
	}

	float32 Panneau::HauteurLettresPx(const Oeil &oeil, const Zone &zone) const {
		const NkVec3f haut(mCentre.x, mCentre.y + kHauteurLettres * 0.5f, mCentre.z);
		const NkVec3f bas(mCentre.x, mCentre.y - kHauteurLettres * 0.5f, mCentre.z);
		NkVec2f a, b;
		if (!ProjeterPoint(oeil, zone, haut, a) || !ProjeterPoint(oeil, zone, bas, b)) return 0.f;
		const float32 d = b.y - a.y;
		return d < 0.f ? -d : d;
	}

	void Panneau::Dessiner(nkentseu::renderer::NkRender2D *r2d, nkentseu::renderer::NkTextRenderer *texte,
						   Rendu &rendu, const Interaction &interaction, const Oeil &oeil, const Zone &zone) {
		const float32 x0 = mCentre.x - kLargeur * 0.5f, x1 = mCentre.x + kLargeur * 0.5f;
		const float32 y0 = kBas, y1 = kBas + kHauteur;
		const float32 z = mCentre.z;
		const NkVec3f coins[4] = { NkVec3f(x0, y1, z), NkVec3f(x1, y1, z), NkVec3f(x1, y0, z), NkVec3f(x0, y0, z) };

		// Le fond : deux triangles sombres, si les quatre coins sont devant l'œil
		// et dans la zone (sinon, seul le cadre est tracé, découpé, et seules
		// les lignes entières dans la zone sont écrites).
		NkVec2f e[4];
		bool fond = true;
		for (int i = 0; i < 4; ++i) {
			if (!ProjeterPoint(oeil, zone, coins[i], e[i]) || e[i].x < zone.x || e[i].x > zone.x + zone.largeur ||
				e[i].y < zone.y || e[i].y > zone.y + zone.hauteur) {
				fond = false;
			}
		}
		const NkVec4f sombre{ 0.05f, 0.10f, 0.16f, 0.92f };
		if (fond) {
			r2d->FillTriangle(e[0], e[1], e[2], sombre);
			r2d->FillTriangle(e[0], e[2], e[3], sombre);
		}
		const NkVec4f cadre{ 0.95f, 0.80f, 0.30f, 1.f };
		for (int i = 0; i < 4; ++i) {
			rendu.Segment(r2d, oeil, coins[i], coins[(i + 1) & 3], zone, cadre);
		}
		if (texte == nullptr) return;

		// Les lignes : chacune est placée dans la pièce, et sa taille à l'écran
		// est la hauteur projetée de ses lettres.
		const nkentseu::renderer::NkFontHandle police = texte->GetDefaultFont();
		// Ordre : les lignes fixes, puis les 2 lignes de la fournée, puis le message.
		const NkString &message = interaction.Message();
		const uint32 kFournee = 2;
		const uint32 nbLignes = kLignesFixes + kFournee + (message.Length() > 0 ? 1u : 0u);
		for (uint32 i = 0; i < nbLignes; ++i) {
			const bool fournee = i >= kLignesFixes && i < kLignesFixes + kFournee;
			const char *ligne = i < kLignesFixes ? kLignes[i]
							  : fournee			 ? (i == kLignesFixes ? mConsigne.CStr() : mDistance.CStr())
												 : message.CStr();
			if (ligne[0] == '\0') continue;
			const float32 yHaut = y1 - 0.08f - float32(i) * kInterligne - (i >= kLignesFixes ? 0.04f : 0.f);
			NkVec2f haut, bas, droite;
			if (!ProjeterPoint(oeil, zone, NkVec3f(x0 + 0.06f, yHaut, z), haut) ||
				!ProjeterPoint(oeil, zone, NkVec3f(x0 + 0.06f, yHaut - kHauteurLettres, z), bas) ||
				!ProjeterPoint(oeil, zone, NkVec3f(x1 - 0.06f, yHaut, z), droite)) {
				continue;
			}
			// La taille suit la hauteur projetée des lettres ; une ligne trop
			// longue est réduite pour tenir dans la largeur du panneau.
			float32 taille = bas.y - haut.y;
			const float32 place = droite.x - haut.x;
			const float32 largeur = texte->CalcTextWidth(ligne, police, taille);
			if (largeur > place && largeur > 0.f) taille *= place / largeur;
			if (taille < kLisibleMinPx) continue;
			if (haut.x < zone.x || droite.x > zone.x + zone.largeur || haut.y < zone.y ||
				bas.y > zone.y + zone.hauteur) {
				continue; // la ligne déborderait chez l'autre œil
			}
			texte->DrawText(haut, ligne, police, taille, fournee ? kBleuClair : (i == 0 || i >= kLignesFixes) ? kJaune : kBlanc);
		}
	}

} // namespace fournil
