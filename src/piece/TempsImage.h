// =============================================================================
// TempsImage.h
// Temps d'image : le temps pour calculer une image, chronométré à chaque image
// avec NkChrono, au total et étape par étape :
//   - tête : attente de la cadence NKXR, pose de la tête, interaction, son ;
//   - début : BeginFrame du moteur (attente de la carte graphique) ;
//   - lignes, panneau : le temps CPU des appels à Rendu, puis à Panneau ;
//     leur somme est le « dessin CPU » ;
//   - présentation : Present et EndFrame (envoi à la carte, attente de l'écran
//     si la synchronisation verticale est active).
// Les 100 premières images (chauffe) sont ignorées ; la médiane, la moyenne,
// le minimum et le maximum portent sur les 1000 suivantes. La médiane résiste
// aux à-coups du système (une image à 15 ms parmi 1000). Le résultat est écrit dans la
// console et dans un fichier (mesures/temps_image.txt par défaut).
// =============================================================================
#pragma once

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKTime/NkChrono.h"

namespace fournil {

	using nkentseu::float64;
	using nkentseu::uint32;

	enum class Etape : uint32 { TETE = 0, DEBUT, LIGNES, PANNEAU, PRESENTATION, NOMBRE };

	class TempsImage {
		public:
			static constexpr uint32 kChauffe = 100;
			static constexpr uint32 kEchantillons = 1000;

			// fichier : où écrire (vide = la console seulement). ajouter : vrai = à la suite (plusieurs
			// lancements dans un fichier), faux = le fichier est remplacé.
			// configuration : une ligne qui décrit le lancement.
			void Configurer(const nkentseu::NkString &fichier, bool ajouter, const nkentseu::NkString &configuration);

			void Debut();
			// L'étape « e » vient de finir : son temps court depuis la précédente.
			void FinEtape(Etape e);
			// lignes : segments envoyés au moteur pendant cette image.
			// posee : faux si la tête n'avait pas de pose (rien n'est dessiné) ;
			// l'image est alors écartée de la mesure, et comptée à part.
			void Fin(uint32 lignes, bool posee);

			bool Termine() const noexcept { return mTermine; }

		private:
			struct Serie {
				nkentseu::NkVector<float64> valeurs;
				void Ajouter(float64 v) { valeurs.PushBack(v); }
				// « nom : mediane ..., moyenne ..., min ..., max ... »
				nkentseu::NkString Ligne(const char *nom) const;
			};
			void Ecrire() const;

			nkentseu::NkString mFichier = "mesures/temps_image.txt";
			nkentseu::NkString mConfiguration;
			bool mAjouter = false;
			nkentseu::NkChrono mChrono;
			float64 mRepere = 0.0;                     // fin de l'étape précédente
			float64 mImage[uint32(Etape::NOMBRE)] = {}; // étapes de l'image en cours
			uint32 mImages = 0;
			uint32 mCompte = 0;
			uint32 mEcartees = 0;
			Serie mTotal;
			Serie mDessin; // lignes + panneau
			Serie mEtapes[uint32(Etape::NOMBRE)];
			Serie mLignes;
			bool mTermine = false;
	};

} // namespace fournil
