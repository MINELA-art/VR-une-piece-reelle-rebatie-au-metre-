// =============================================================================
// EssaiTrajet.cpp
// =============================================================================
#include "EssaiTrajet.h"

#include "NKMath/NkFunctions.h"

namespace fournil {

	namespace {

		// Un point de passage au sol (mètres), et le temps d'arrêt (secondes).
		struct Passage {
			float32 x, z, arret;
		};

		// La fournée de data/fournee.txt, en contournant la table.
		const Passage kPassages[] = {
			{ 2.50f, -0.60f, 2.f }, // la porte
			{ 3.80f, -1.20f, 5.f }, // le bac
			{ 3.30f, -2.55f, 0.f },
			{ 1.20f, -2.80f, 5.f }, // le pétrin
			{ 2.00f, -2.65f, 5.f }, // la table
			{ 0.80f, -2.65f, 0.f },
			{ 0.80f, -1.30f, 5.f }, // l'étagère
			{ 3.30f, -1.30f, 0.f },
			{ 3.60f, -2.45f, 5.f }, // le four
			{ 3.20f, -1.30f, 0.f },
			{ 2.00f, -1.30f, 5.f }, // la table
		};

		constexpr float32 kVitesse = 1.20f;      // m/s
		constexpr float64 kPas = 1.0 / 72.0;     // la cadence du simulateur

		// La tête à l'instant t : le chemin, plus les balancements (3 cm au plus par axe).
		void Ajouter(Trajet &trajet, float32 x, float32 z, float64 t) {
			using nkentseu::math::NkSin;
			const float32 s = float32(t);
			trajet.Ajouter(NkVec3f(x + 0.02f * NkSin(5.0f * s) + 0.01f * NkSin(12.0f * s), 1.70f,
								   z + 0.02f * NkSin(4.1f * s + 1.f) + 0.01f * NkSin(13.7f * s)),
						   t);
		}

	} // namespace

	float32 JouerEssai(Trajet &trajet) {
		constexpr uint32 kNombre = uint32(sizeof(kPassages) / sizeof(kPassages[0]));
		trajet.Demarrer();
		float32 vraie = 0.f;
		float64 t = 0.0;
		for (uint32 i = 0; i < kNombre; ++i) {
			const Passage &p = kPassages[i];
			for (float32 s = 0.f; s < p.arret; s += float32(kPas), t += kPas) Ajouter(trajet, p.x, p.z, t);
			if (i + 1 == kNombre) break;

			const Passage &q = kPassages[i + 1];
			const float32 dx = q.x - p.x, dz = q.z - p.z;
			const float32 longueur = nkentseu::math::NkSqrt(dx * dx + dz * dz);
			vraie += longueur;
			for (float32 d = 0.f; d < longueur; d += kVitesse * float32(kPas), t += kPas)
				Ajouter(trajet, p.x + dx * d / longueur, p.z + dz * d / longueur, t);
		}
		trajet.Arreter();
		return vraie;
	}

} // namespace fournil
