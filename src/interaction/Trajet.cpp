// =============================================================================
// Trajet.cpp
// =============================================================================
#include "Trajet.h"

#include "NKMath/NkFunctions.h"

namespace fournil {

	void Trajet::Demarrer() {
		mPoints.Clear();
		mPoints.Reserve(8192); // environ 2 minutes à 60 images/s avant d'agrandir
		mDebut = -1.0;
		mLongueur = 0.f;
		mEnCours = true;
	}

	void Trajet::Ajouter(const NkVec3f &tete, float64 secondes) {
		if (!mEnCours) return;
		if (mDebut < 0.0) mDebut = secondes;
		PointTrajet p;
		p.x = tete.x;
		p.z = tete.z;
		p.t = secondes - mDebut;
		if (mPoints.Size() > 0) {
			const PointTrajet &avant = mPoints[mPoints.Size() - 1];
			const float32 dx = p.x - avant.x, dz = p.z - avant.z;
			mLongueur += nkentseu::math::NkSqrt(dx * dx + dz * dz);
		}
		mPoints.PushBack(p);
	}

	float64 Trajet::Duree() const { return mPoints.Size() > 0 ? mPoints[mPoints.Size() - 1].t : 0.0; }

} // namespace fournil
