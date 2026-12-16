// =============================================================================
// main.cpp — le fournil aux cotes, vu par une tête à deux yeux dans le
// simulateur NKXR, avec ses meubles. Kit R3D 1.1.0 (NKXR + NKRenderer).
//
// Touches : souris = tourner la tête (simulateur NKXR) ;
//   E = saisir / poser le meuble visé, R = tourner le meuble tenu,
//   T = se téléporter au point du sol visé ;
//   '=' / '-' règlent l'écart interpupillaire (±1 mm), Échap quitte.
//
// Arguments (facultatifs) : --images N   s'arrête seul après N images.
// Variables : NK_GFX_BACKEND choisit l'API graphique, NK_GPU la carte.
// =============================================================================
#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKLogger/NkLog.h"

#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"

#include "Interaction.h"
#include "Objets.h"
#include "Piece.h"
#include "Rendu.h"
#include "TempsImage.h"
#include "Tete.h"

using namespace nkentseu;
using namespace nkentseu::renderer;

static void ConfigurerApplication(NkAppData &d) { d.appName = "FournilVR"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigurerApplication)

namespace {

	uint64 LireImages(const NkEntryState &state) {
		for (usize i = 0; i + 1 < state.args.Size(); ++i) {
			uint64 n = 0;
			if (state.args[i] == "--images" && state.args[i + 1].ToUInt64(n)) return n;
		}
		return 0;
	}

	// Une touche : E / R / T deviennent des commandes, '=' / '-' règlent
	// l'IPD, Échap demande l'arrêt.
	void Touche(const NkKeyPressEvent &evenement, fournil::Tete &tete, fournil::Commandes &commandes, bool &tourne) {
		switch (evenement.GetKey()) {
			case NkKey::NK_E: commandes.saisir = true; break;
			case NkKey::NK_R: commandes.tourner = true; break;
			case NkKey::NK_T: commandes.teleporter = true; break;
			case NkKey::NK_EQUALS: tete.ChangerIpd(1.f); break;
			case NkKey::NK_MINUS: tete.ChangerIpd(-1.f); break;
			case NkKey::NK_ESCAPE: tourne = false; break;
			default: break;
		}
	}

} // namespace

int nkmain(const NkEntryState &state) {
	const uint64 imagesMax = LireImages(state);

	fournil::Piece piece;
	if (!piece.Charger("data/piece.txt")) {
		return 1;
	}
	piece.Construire();
	NkVector<fournil::Ecart> ecarts;
	const uint32 horsTolerance = piece.Verifier(ecarts);
	logger.Infof("[cotes] %u cote(s) verifiee(s), %u hors tolerance (%.0f cm)", uint32(ecarts.Size()), horsTolerance,
				 fournil::Piece::kToleranceCm);

	fournil::Objets objets;
	if (!objets.Charger("data/arrangement.txt")) {
		return 1;
	}
	fournil::Interaction interaction;

	NkWindowConfig cfg;
	cfg.title = "Fournil VR - souris : regarder | E : saisir/poser | R : tourner | T : se teleporter | Echap : quitter";
	cfg.width = 1600;
	cfg.height = 800;
	cfg.centered = true;
	cfg.vsync = true;
	NkWindow fenetre(cfg);
	if (!fenetre.IsValid()) {
		logger.Errorf("[fournil] la fenetre n'a pas pu s'ouvrir");
		return 2;
	}

	const fournil::Cotes &c = piece.LesCotes();
	const NkVec3f depart(c.solLongueur * 0.5f, 1.70f, -c.solLargeur * 0.5f);
	fournil::Tete tete;
	if (!tete.Creer(&fenetre, c.ipdMm, depart)) {
		return 3;
	}

	NkDeviceInitInfo devInit{};
	devInit.surface = fenetre.GetSurfaceDesc();
	devInit.width = fenetre.GetSize().x;
	devInit.height = fenetre.GetSize().y;
	NkIDevice *device = NkDeviceFactory::CreateAutoDetect(devInit);
	if (device == nullptr) {
		logger.Errorf("[fournil] aucune API graphique disponible");
		tete.Detruire();
		return 4;
	}
	NkRenderer *ecran = NkRenderer::Create(device, NkRendererConfig::For2D(devInit.api, devInit.width, devInit.height));
	if (ecran == nullptr || !ecran->Initialize()) {
		logger.Errorf("[fournil] le renderer n'a pas pu s'initialiser");
		tete.Detruire();
		NkDeviceFactory::Destroy(device);
		return 5;
	}
	logger.Infof("[fournil] API graphique : %s", NkGraphicsApiName(devInit.api));

	const float32 l = float32(devInit.width);
	const float32 h = float32(devInit.height);
	const fournil::Zone gauche{ 0.f, 0.f, l * 0.5f, h };
	const fournil::Zone droite{ l * 0.5f, 0.f, l * 0.5f, h };

	fournil::Rendu rendu;
	fournil::TempsImage temps;
	uint64 image = 0;
	bool tourne = true;
	while (tourne && fenetre.IsOpen()) {
		fournil::Commandes commandes;
		NkEvent *ev = nullptr;
		while (NkEvents().PollEvent(ev)) {
			if (ev->As<NkWindowCloseEvent>() != nullptr) tourne = false;
			if (const auto *touche = ev->As<NkKeyPressEvent>()) Touche(*touche, tete, commandes, tourne);
		}
		if (!tourne) break;

		temps.Debut();
		if (!tete.MettreAJour()) break;
		commandes.saisir = commandes.saisir || tete.ActionSaisir();
		commandes.teleporter = commandes.teleporter || tete.ActionTeleporter();
		if (tete.PoseValide()) {
			interaction.MettreAJour(tete.CentreTete(), tete.Regard(), commandes, objets, c, tete);
		}

		if (ecran->BeginFrame()) {
			if (NkRender2D *r2d = ecran->GetRender2D()) {
				r2d->FillRect({ 0.f, 0.f, l, h }, { 18.f / 255.f, 18.f / 255.f, 24.f / 255.f, 1.f });
				if (tete.PoseValide()) {
					rendu.DessinerOeil(r2d, piece, tete.OeilGauche(), gauche);
					rendu.DessinerOeil(r2d, piece, tete.OeilDroit(), droite);
					rendu.DessinerObjets(r2d, objets, interaction, tete.OeilGauche(), gauche);
					rendu.DessinerObjets(r2d, objets, interaction, tete.OeilDroit(), droite);
				}
			}
			ecran->Present(); // Present avant EndFrame : Present soumet l'image
			ecran->EndFrame();
		}
		temps.Fin();

		++image;
		if (imagesMax != 0 && image >= imagesMax) tourne = false;
	}

	logger.Infof("[fournil] %llu images, %u teleportation(s)", (unsigned long long)image, interaction.Teleportations());
	tete.Detruire();
	NkRenderer::Destroy(ecran);
	NkDeviceFactory::Destroy(device);
	return 0;
}
