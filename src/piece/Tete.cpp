// =============================================================================
// Tete.cpp
// =============================================================================
#include "Tete.h"

#include "NKLogger/NkLog.h"

namespace fournil {

	using namespace nkentseu::xr;

	NkMat4f Multiplier(const NkMat4f &a, const NkMat4f &b) {
		NkMat4f r;
		for (int c = 0; c < 4; ++c) {
			for (int l = 0; l < 4; ++l) {
				float32 somme = 0.f;
				for (int k = 0; k < 4; ++k) {
					somme += a.mat[k][l] * b.mat[c][k];
				}
				r.mat[c][l] = somme;
			}
		}
		return r;
	}

	bool Tete::Creer(nkentseu::NkWindow *fenetre, float32 ipdMm, const NkVec3f &depart) {
		NkXrSessionDesc desc;
		desc.backend = NkXrBackendType::NK_XR_BACKEND_SIMULATOR;
		desc.window = fenetre;
		desc.ipdMeters = ipdMm * 0.001f;
		desc.simulator.position = depart;
		desc.simulator.eyeHeightMeters = depart.y;
		NkXrApplyEnvOverrides(desc);

		mSession = NkXrSession::Create(desc);
		if (!mSession) {
			logger.Error("Session NKXR impossible a creer");
			return false;
		}
		ReglerIpd(ipdMm);

		NkXrActionDesc saisir;
		saisir.name = "saisir";
		saisir.type = NkXrActionType::NK_XR_ACTION_BOOL;
		saisir.usage = NkXrActionUsage::NK_XR_USAGE_GRAB;
		mActSaisir = mActions.CreateAction(saisir);
		NkXrActionDesc teleporter;
		teleporter.name = "teleporter";
		teleporter.type = NkXrActionType::NK_XR_ACTION_BOOL;
		teleporter.usage = NkXrActionUsage::NK_XR_USAGE_SELECT;
		mActTeleporter = mActions.CreateAction(teleporter);
		if (!mSession->AttachActionSet(mActions)) {
			logger.Warn("Actions XR non attachees : seul le clavier sert");
		}

		const NkXrSystemInfo info = mSession->GetSystemInfo();
		logger.Infof("Systeme XR : %s, vue %ux%u par oeil", info.systemName, info.views[0].recommendedWidth,
					 info.views[0].recommendedHeight);
		return true;
	}

	void Tete::Detruire() {
		if (mSession) {
			NkXrSession::Destroy(mSession);
		}
	}

	void Tete::Teleporter(const NkVec3f &cible) {
		mDecalage.x += cible.x - mCentre.x;
		mDecalage.z += cible.z - mCentre.z;
		logger.Infof("Teleportation en (%.0f cm, %.0f cm)", cible.x * 100.f, cible.z * 100.f);
	}

	void Tete::LireActions() {
		mActionSaisir = false;
		mActionTeleporter = false;
		if (!mSession->SyncActions()) return;
		NkXrActionStateBool etat;
		if (mSession->GetActionStateBool(mActSaisir, etat) && etat.changed && etat.current) mActionSaisir = true;
		if (mSession->GetActionStateBool(mActTeleporter, etat) && etat.changed && etat.current) mActionTeleporter = true;
	}

	void Tete::ReglerIpd(float32 ipdMm) {
		if (ipdMm < kIpdMinMm) ipdMm = kIpdMinMm;
		if (ipdMm > kIpdMaxMm) ipdMm = kIpdMaxMm;
		mIpdMm = ipdMm;
		logger.Infof("Ecart interpupillaire : %.1f mm", mIpdMm);
	}

	bool Tete::MettreAJour() {
		if (!mSession) {
			return false;
		}

		NkXrEvent evenement;
		while (mSession->PollEvent(evenement)) {
			if (evenement.type != NkXrEventType::NK_XR_EVENT_STATE_CHANGED) {
				continue;
			}
			switch (evenement.state) {
				case NkXrSessionState::NK_XR_STATE_READY:
					mSession->Begin();
					break;
				case NkXrSessionState::NK_XR_STATE_STOPPING:
					mSession->End();
					break;
				case NkXrSessionState::NK_XR_STATE_EXITING:
					mFin = true;
					break;
				default:
					break;
			}
		}
		if (mFin) {
			return false;
		}

		const NkXrSessionState etat = mSession->GetState();
		const bool boucleActive = etat == NkXrSessionState::NK_XR_STATE_SYNCHRONIZED ||
								  etat == NkXrSessionState::NK_XR_STATE_VISIBLE ||
								  etat == NkXrSessionState::NK_XR_STATE_FOCUSED;
		if (!boucleActive) {
			return true;
		}

		NkXrFrameState image;
		if (!mSession->WaitFrame(image)) {
			return true;
		}
		mSession->BeginFrame();
		LireActions();

		mPoseValide = false;
		NkXrView vues[NK_XR_EYE_COUNT];
		const NkXrSpace stage(NkXrSpaceType::NK_XR_SPACE_STAGE);
		if (image.shouldRender && mSession->LocateViews(stage, image.predictedDisplayTime, vues)) {
			CalculerYeux(vues);
			mPoseValide = true;
		}
		if (mPoseValide != mPoseNotee) {
			mPoseNotee = mPoseValide;
			logger.Infof("[tete] pose %s (etat XR %u, a dessiner %u)", mPoseValide ? "valide" : "perdue", uint32(etat),
						 image.shouldRender ? 1u : 0u);
		}

		// Semaine 1 : l'image est dessinée dans la fenêtre du simulateur, aucune
		// couche n'est encore soumise au compositeur XR.
		NkXrFrameEndInfo fin;
		fin.displayTime = image.predictedDisplayTime;
		mSession->EndFrame(fin);
		return true;
	}

	Oeil Tete::OeilCentre(float32 elargir) const {
		Oeil oeil = mYeux[0];
		oeil.position = mCentre;
		NkXrPose pose;
		pose.position = mCentre;
		pose.orientation = mOrientation;
		oeil.vue = pose.ToViewMatrix();
		oeil.projection = NkXrProjectionFromFov(oeil.fov, kProche, kLoin, false);
		oeil.projection.mat[0][0] /= elargir; // champ horizontal : tangentes x elargir
		oeil.projection.mat[2][0] = 0.f;      // vue centrée, sans le décentrage d'un œil
		oeil.vueProjection = Multiplier(oeil.projection, oeil.vue);
		return oeil;
	}

	void Tete::CalculerYeux(const NkXrView vues[NK_XR_EYE_COUNT]) {
		// Centre de la tête : milieu des deux yeux rendus par le simulateur.
		mCentre = (vues[0].position + vues[1].position) * 0.5f + mDecalage;
		mOrientation = vues[0].orientation;
		mRegard = NkXrForward(vues[0].orientation);
		mHaut = NkXrUp(vues[0].orientation);
		const float32 demiIpd = mIpdMm * 0.001f * 0.5f;

		for (uint32 i = 0; i < NK_XR_EYE_COUNT; ++i) {
			const NkXrView &v = vues[i];
			const NkVec3f droite = NkXrRight(v.orientation);
			const float32 cote = (i == 0) ? -1.f : 1.f;

			NkXrPose pose;
			pose.position = mCentre + droite * (cote * demiIpd);
			pose.orientation = v.orientation;

			Oeil &oeil = mYeux[i];
			oeil.position = pose.position;
			oeil.fov = v.fov;
			oeil.vue = pose.ToViewMatrix();
			oeil.projection = NkXrProjectionFromFov(v.fov, kProche, kLoin, false);
			oeil.vueProjection = Multiplier(oeil.projection, oeil.vue);
		}
	}

} // namespace fournil
