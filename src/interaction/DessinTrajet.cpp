// =============================================================================
// DessinTrajet.cpp
// =============================================================================
#include "DessinTrajet.h"

namespace fournil {

	namespace {

		constexpr float32 kHauteur = 0.01f; // 1 cm au-dessus du sol

		NkVec3f AuSol(const PointTrajet &p) { return NkVec3f(p.x, kHauteur, p.z); }

	} // namespace

	void DessinerTrajet(nkentseu::renderer::NkRender2D *cible, Rendu &rendu, const Trajet &trajet, bool brut,
						const Oeil &oeil, const Zone &zone) {
		const nkentseu::math::NkVec4f orange{ 1.00f, 0.55f, 0.10f, 1.f };
		const uint32 nombre = brut ? trajet.Nombre() : trajet.NombreGardes();
		for (uint32 i = 1; i < nombre; ++i) {
			const PointTrajet &a = brut ? trajet.Point(i - 1) : trajet.Garde(i - 1);
			const PointTrajet &b = brut ? trajet.Point(i) : trajet.Garde(i);
			rendu.Segment(cible, oeil, AuSol(a), AuSol(b), zone, orange);
		}
	}

} // namespace fournil
