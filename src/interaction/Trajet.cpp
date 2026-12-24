// =============================================================================
// Trajet.cpp
// =============================================================================
#include "Trajet.h"

#include "NKMath/NkFunctions.h"

namespace fournil {

	namespace {

		// Distance au sol entre deux points du trajet, en mètres.
		float32 Ecart(const PointTrajet &a, const PointTrajet &b) {
			const float32 dx = b.x - a.x, dz = b.z - a.z;
			return nkentseu::math::NkSqrt(dx * dx + dz * dz);
		}

	} // namespace

	void Trajet::Demarrer() {
		mPoints.Clear();
		mPoints.Reserve(8192); // environ 2 minutes à 60 images/s avant d'agrandir
		mGardes.Clear();
		mDebut = -1.0;
		mLongueur = 0.f;
		mLongueurPropre = 0.f;
		mArretNote = false;
		mEnCours = true;
	}

	void Trajet::Garder(const PointTrajet &p) {
		if (mGardes.Size() > 0) mLongueurPropre += Ecart(mGardes[mGardes.Size() - 1], p);
		mGardes.PushBack(p);
	}

	void Trajet::Arreter() {
		// La position lissée est en retard sur la tête : on finit la ligne au vrai dernier point.
		if (mEnCours && mPoints.Size() > 1) Garder(mPoints[mPoints.Size() - 1]);
		mEnCours = false;
	}

	void Trajet::Ajouter(const NkVec3f &tete, float64 secondes) {
		if (!mEnCours) return;
		if (mDebut < 0.0) mDebut = secondes;
		PointTrajet p;
		p.x = tete.x;
		p.z = tete.z;
		p.t = secondes - mDebut;
		if (mPoints.Size() == 0) {
			mPoints.PushBack(p);
			mLisse = p;
			Garder(p);
			return;
		}
		const PointTrajet avant = mPoints[mPoints.Size() - 1];
		const float32 pas = Ecart(avant, p);
		mLongueur += pas;
		mPoints.PushBack(p);

		if (pas > kSaut) {
			// Téléportation : pas de lissage, la ligne va droit au point d'arrivée.
			// Si la tête marchait juste avant, on garde d'abord le point de départ du saut.
			if (Ecart(mGardes[mGardes.Size() - 1], avant) > kSeuil) Garder(avant);
			Garder(p);
			mLisse = p;
			mArretNote = false;
			return;
		}
		// 1. Le lissage. La part dépend du temps écoulé : presque le même résultat à 60 et à 144 images/s.
		const float32 dt = float32(p.t - avant.t);
		const float32 part = dt / (kTempsLissage + dt);
		mLisse.x += (p.x - mLisse.x) * part;
		mLisse.z += (p.z - mLisse.z) * part;
		mLisse.t = p.t;
		// 2. Le seuil.
		const PointTrajet dernier = mGardes[mGardes.Size() - 1];
		if (Ecart(dernier, mLisse) > kSeuil) {
			Garder(mLisse);
			mArretNote = false;
		}
		// 3. L'arrêt : la tête s'est posée, on garde une seule fois l'endroit exact.
		else if (!mArretNote && mLisse.t - dernier.t > kTempsArret) {
			Garder(mLisse);
			mArretNote = true;
		}
	}

	float64 Trajet::Duree() const { return mPoints.Size() > 0 ? mPoints[mPoints.Size() - 1].t : 0.0; }

} // namespace fournil
