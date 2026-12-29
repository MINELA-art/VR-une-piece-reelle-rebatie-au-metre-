// =============================================================================
// Murs.h
// L'aspect des murs (S5) : du carrelage blanc en bas, de l'enduit gris en haut,
// comme sur les photos du fournil (docs/photos/porte-fermee.jpeg, mur-1.jpeg).
//
// NkRender2D ne sait pas poser une image sur une surface vue en perspective :
// ses images sont des rectangles d'écran. La matière est donc dessinée, à la
// vraie taille : un aplat par mur pour le carrelage et un pour l'enduit, des
// carreaux jaunis et des taches par-dessus, puis les joints, qui sont des lignes.
// Un carreau par facette serait plus simple, mais le moteur envoie chaque triangle
// à part, alors qu'il regroupe les lignes (DECISIONS.md, S5).
// Tout est calculé une seule fois au lancement. Carreaux et hauteur du
// carrelage : data/piece.txt.
// =============================================================================
#pragma once

#include "Piece.h"

namespace fournil {

	struct Facette {
		NkVec3f p[4];
		nkentseu::math::NkVec4f couleur;
	};

	// Un joint de carrelage, dans la pièce.
	struct Joint {
		NkVec3f a, b;
	};

	// Un morceau de mur vu de l'intérieur : ses facettes et ses joints se suivent dans les listes.
	struct Pan {
		NkVec3f coins[4];
		NkVec3f normale{ 0.f, 0.f, 0.f }; // vers l'intérieur de la pièce
		uint32 premiere = 0;
		uint32 nombre = 0;
		uint32 premierJoint = 0;
		uint32 nombreJoints = 0;
		nkentseu::math::NkVec4f couleurJoint;
	};

	class Murs {
		public:
			void Construire(const Piece &piece);
			const NkVector<Pan> &Pans() const noexcept { return mPans; }
			const NkVector<Facette> &Facettes() const noexcept { return mFacettes; }
			const NkVector<Joint> &Joints() const noexcept { return mJoints; }

		private:
			NkVector<Pan> mPans;
			NkVector<Facette> mFacettes;
			NkVector<Joint> mJoints;
	};

} // namespace fournil
