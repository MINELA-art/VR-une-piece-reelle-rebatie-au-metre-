// =============================================================================
// main.cpp — semaine 1 : la pièce vide aux cotes, vue par une tête à deux yeux
// dans le simulateur NKXR.
//
// Touches : '=' / '-' règlent l'écart interpupillaire (±1 mm), Échap quitte.
// Le déplacement et l'orientation de la tête sont ceux du simulateur NKXR.
// =============================================================================
#include "NKWindow/NKMain.h"
#include "NKCanvas/App/NkCanvasApp.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKLogger/NkLog.h"

#include "Piece.h"
#include "Rendu.h"
#include "TempsImage.h"
#include "Tete.h"

namespace fournil {

	class ApplicationPiece : public nkentseu::renderer::NkCanvasApp {
		public:
			ApplicationPiece() {
				Config().title = "Fournil VR - semaine 1 : la piece vide et les deux yeux";
				Config().width = 1600;
				Config().height = 800;
			}

		protected:
			bool OnInit() override {
				if (!mPiece.Charger("data/piece.txt")) {
					return false;
				}
				mPiece.Construire();
				NkVector<Ecart> ecarts;
				const uint32 horsTolerance = mPiece.Verifier(ecarts);
				logger.Infof("[cotes] %u cote(s) verifiee(s), %u hors tolerance (%.0f cm)", uint32(ecarts.Size()),
							 horsTolerance, Piece::kToleranceCm);

				const Cotes &c = mPiece.LesCotes();
				const NkVec3f depart(c.solLongueur * 0.5f, 1.70f, -c.solLargeur * 0.5f);
				return mTete.Creer(&Window(), c.ipdMm, depart);
			}

			void OnUpdate(float32 deltaTime) override {
				(void)deltaTime;
				mTemps.Debut();
				if (!mTete.MettreAJour()) {
					Quit();
				}
			}

			void OnRender(nkentseu::renderer::NkRenderWindow &cible) override {
				nkentseu::renderer::NkColor2D fond;
				fond.r = 18;
				fond.g = 18;
				fond.b = 24;
				fond.a = 255;
				cible.Clear(fond);

				if (mTete.PoseValide()) {
					const float32 l = float32(Layout().width);
					const float32 h = float32(Layout().height);
					Zone gauche{ 0.f, 0.f, l * 0.5f, h };
					Zone droite{ l * 0.5f, 0.f, l * 0.5f, h };
					mRendu.DessinerOeil(cible, mPiece, mTete.OeilGauche(), gauche);
					mRendu.DessinerOeil(cible, mPiece, mTete.OeilDroit(), droite);
				}
				mTemps.Fin();
			}

			bool OnKeyPress(const nkentseu::NkKeyPressEvent &evenement) override {
				switch (evenement.GetKey()) {
					case nkentseu::NkKey::NK_EQUALS:
						mTete.ChangerIpd(1.f);
						return true;
					case nkentseu::NkKey::NK_MINUS:
						mTete.ChangerIpd(-1.f);
						return true;
					case nkentseu::NkKey::NK_ESCAPE:
						Quit();
						return true;
					default:
						return false;
				}
			}

			void OnShutdown() override {
				mTete.Detruire();
			}

		private:
			Piece mPiece;
			Tete mTete;
			Rendu mRendu;
			TempsImage mTemps;
	};

} // namespace fournil

int nkmain(const nkentseu::NkEntryState &state) {
	return nkentseu::renderer::NkCanvasApp::Run<fournil::ApplicationPiece>(state);
}
