// =============================================================================
// TempsImage.cpp
// =============================================================================
#include "TempsImage.h"

#include "NKContainers/String/NkFormat.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFile.h"
#include "NKLogger/NkLog.h"

namespace fournil {

	void TempsImage::Debut() {
		(void)mChrono.Reset();
	}

	void TempsImage::Fin() {
		const float64 ms = mChrono.Elapsed().ToMilliseconds();
		++mImages;
		if (mTermine || mImages <= kChauffe) {
			return;
		}
		mSommeMs += ms;
		if (ms < mMinMs) mMinMs = ms;
		if (ms > mMaxMs) mMaxMs = ms;
		++mCompte;
		if (mCompte == kEchantillons) {
			mTermine = true;
			Ecrire();
		}
	}

	void TempsImage::Ecrire() const {
		const float64 moyenne = MoyenneMs();
		logger.Infof("[temps d'image] %u images apres %u de chauffe : moyenne %.3f ms, min %.3f ms, max %.3f ms",
					 mCompte, kChauffe, moyenne, mMinMs, mMaxMs);

		nkentseu::NkString texte = nkentseu::NkFormat(
			"Temps d'image (calcul d'une image : tete + deux yeux)\n"
			"images mesurees : {0} (apres {1} images de chauffe)\n"
			"moyenne : {2:.3f} ms\nminimum : {3:.3f} ms\nmaximum : {4:.3f} ms\n",
			mCompte, kChauffe, moyenne, mMinMs, mMaxMs);
		nkentseu::NkDirectory::Create("mesures");
		nkentseu::NkFile::WriteAllText("mesures/temps_image.txt", texte.CStr());
	}

} // namespace fournil
