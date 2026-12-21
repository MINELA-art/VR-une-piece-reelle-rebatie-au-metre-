// =============================================================================
// TempsImage.cpp
// =============================================================================
#include "TempsImage.h"

#include "NKContainers/Utilities/NkSort.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFile.h"
#include "NKLogger/NkLog.h"
#include "NKTime/NkSystemClock.h"

namespace fournil {

	void TempsImage::Configurer(const nkentseu::NkString &fichier, bool ajouter,
								const nkentseu::NkString &configuration) {
		mFichier = fichier;
		mAjouter = ajouter;
		mConfiguration = configuration;
	}

	void TempsImage::Debut() {
		(void)mChrono.Reset();
		mRepere = 0.0;
		for (float64 &e : mImage) e = 0.0;
	}

	void TempsImage::FinEtape(Etape e) {
		const float64 ms = mChrono.Elapsed().ToMilliseconds();
		mImage[uint32(e)] += ms - mRepere;
		mRepere = ms;
	}

	void TempsImage::Fin(uint32 lignes, bool posee) {
		const float64 ms = mChrono.Elapsed().ToMilliseconds();
		++mImages;
		if (mTermine || mImages <= kChauffe) {
			return;
		}
		if (!posee) {
			++mEcartees;
			return;
		}
		mTotal.Ajouter(ms);
		mDessin.Ajouter(mImage[uint32(Etape::LIGNES)] + mImage[uint32(Etape::PANNEAU)]);
		for (uint32 i = 0; i < uint32(Etape::NOMBRE); ++i) mEtapes[i].Ajouter(mImage[i]);
		mLignes.Ajouter(float64(lignes));
		++mCompte;
		if (mCompte == kEchantillons) {
			mTermine = true;
			Ecrire();
		}
	}

	nkentseu::NkString TempsImage::Serie::Ligne(const char *nom) const {
		nkentseu::NkVector<float64> v = valeurs;
		nkentseu::NkSort(v.Begin(), v.End());
		const uint32 n = uint32(v.Size());
		if (n == 0) return nkentseu::NkString::Format("%s : aucune valeur\n", nom);
		float64 somme = 0.0;
		for (uint32 i = 0; i < n; ++i) somme += v[i];
		const float64 mediane = (n & 1u) ? v[n / 2] : 0.5 * (v[n / 2 - 1] + v[n / 2]);
		return nkentseu::NkString::Format("%s : mediane %.4f, moyenne %.4f, min %.4f, max %.4f\n", nom, mediane,
										  somme / float64(n), v[0], v[n - 1]);
	}

	void TempsImage::Ecrire() const {
		static const char *const kNoms[uint32(Etape::NOMBRE)] = {
			"  tete, attente NKXR comprise (ms)", "  debut d'image, BeginFrame (ms)", "  dessin CPU, lignes (ms)",
			"  dessin CPU, panneau (ms)", "  presentation, Present + EndFrame (ms)"
		};
		const nkentseu::NkSystemDateTime d = nkentseu::NkSystemClock::LocalNow();

		nkentseu::NkString texte = nkentseu::NkString::Format(
			"Temps d'image, %02d/%02d/%04d %02d:%02d - %s\n"
			"images mesurees : %u (apres %u images de chauffe ; %u ecartee(s), sans pose de la tete)\n",
			d.day, d.month, d.year, d.hour, d.minute, mConfiguration.CStr(), mCompte, kChauffe, mEcartees);
		texte += mTotal.Ligne("total (ms)");
		texte += mDessin.Ligne("dessin CPU (ms)");
		for (uint32 i = 0; i < uint32(Etape::NOMBRE); ++i) texte += mEtapes[i].Ligne(kNoms[i]);
		texte += mLignes.Ligne("lignes dessinees par image");
		logger.Infof("[temps d'image] %s", texte.CStr());

		if (mFichier.Empty()) return;
		nkentseu::NkDirectory::Create("mesures");
		if (mAjouter) {
			texte += "\n";
			nkentseu::NkFile::AppendAllText(mFichier.CStr(), texte.CStr());
		}
		else {
			nkentseu::NkFile::WriteAllText(mFichier.CStr(), texte.CStr());
		}
	}

} // namespace fournil
