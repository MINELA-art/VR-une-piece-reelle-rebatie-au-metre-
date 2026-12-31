// =============================================================================
// main.cpp — le fournil aux cotes, vu par une tête à deux yeux dans le
// simulateur NKXR, avec ses meubles. Kit R3D 1.1.0 (NKXR + NKRenderer).
//
// Touches : souris = tourner la tête (simulateur NKXR) ;
//   E = saisir / poser le meuble visé, R = tourner le meuble tenu,
//   T = se téléporter au point du sol visé ; N = rejouer la fournée ;
//   G = garder la pièce, L = la recharger, O = revenir à l'arrangement d'origine ;
//   '=' / '-' règlent l'écart interpupillaire (±1 mm), Échap quitte.
//
// Arguments (facultatifs, voir Options.h) : --images N   s'arrête seul après
//   N images ; --yeux 1|2   une vue ou la stéréo ; --vsync 0|1 ;
//   --optim 0|1   le dessin d'avant S4 ou le dessin optimisé ;
//   --mesure FICHIER   y ajoute les temps d'image ; --fenetre 800x400 ;
//   --discret 1   la fenêtre ne prend pas le clavier et reste visible ;
//   --trace lisse|brut   le trajet au sol, propre ou point par point ;
//   --essai-trajet 1   un trajet fabriqué, de longueur connue (mesures) ;
//   --plein 0|1   le fil de fer d'avant S5, ou murs et meubles pleins ;
//   --garde 0   partir de l'arrangement d'origine, sans la pièce gardée ;
//   --essai-garde 1   vérifie l'enregistrement et le rechargement ;
//   --role guide|servie --pair 127.0.0.1 --port 47067   deux têtes en réseau ;
//   --mesure-latence FICHIER   y ajoute l'aller-retour mesuré.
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

#include "DessinTrajet.h"
#include "EssaiGarde.h"
#include "EssaiTrajet.h"
#include "Fournee.h"
#include "Interaction.h"
#include "Objets.h"
#include "Options.h"
#include "Panneau.h"
#include "Piece.h"
#include "Rendu.h"
#include "Reseau.h"
#include "Sauvegarde.h"
#include "SonPlace.h"
#include "TempsImage.h"
#include "Tete.h"
#include "Trajet.h"
#include "NKTime/NkChrono.h"

using namespace nkentseu;
using namespace nkentseu::renderer;

static void ConfigurerApplication(NkAppData &d) { d.appName = "FournilVR"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigurerApplication)

namespace {

	// Une vue à dessiner : un œil (ou le centre de la tête) et sa zone de fenêtre.
	struct Vue {
		fournil::Oeil oeil;
		fournil::Zone zone;
	};

	// Ce que l'on demande à la sauvegarde pour cette image.
	enum class Garde { RIEN, GARDER, RECHARGER, ORIGINE };

	// Une touche : E / R / T deviennent des commandes, G / L / O gardent ou
	// remettent la pièce, '=' / '-' règlent l'IPD, Échap demande l'arrêt.
	void Touche(const NkKeyPressEvent &evenement, fournil::Tete &tete, fournil::Commandes &commandes, bool &tourne,
				bool &rejouer, Garde &garde) {
		switch (evenement.GetKey()) {
			case NkKey::NK_N: rejouer = true; break;
			case NkKey::NK_G: garde = Garde::GARDER; break;
			case NkKey::NK_L: garde = Garde::RECHARGER; break;
			case NkKey::NK_O: garde = Garde::ORIGINE; break;
			case NkKey::NK_E: commandes.saisir = true; break;
			case NkKey::NK_R: commandes.tourner = true; break;
			case NkKey::NK_T: commandes.teleporter = true; break;
			case NkKey::NK_EQUALS: tete.ChangerIpd(1.f); break;
			case NkKey::NK_MINUS: tete.ChangerIpd(-1.f); break;
			case NkKey::NK_ESCAPE: tourne = false; break;
			default: break;
		}
	}

	// Garder, recharger ou revenir au départ : jamais avec un meuble en main.
	void AppliquerGarde(Garde garde, fournil::Sauvegarde &sauvegarde, fournil::Objets &objets,
						fournil::Interaction &interaction, const fournil::Cotes &cotes) {
		if (garde == Garde::RIEN) return;
		if (interaction.Tenu() >= 0) {
			interaction.Dire("Posez d'abord le meuble (E).");
			return;
		}
		if (garde == Garde::ORIGINE) {
			sauvegarde.RevenirOrigine(objets);
			interaction.Dire("Meubles remis au depart.");
			return;
		}
		if (garde == Garde::GARDER) (void)sauvegarde.Garder(objets, cotes);
		else (void)sauvegarde.Recharger(objets, cotes);
		interaction.Dire(sauvegarde.Message().CStr());
	}

} // namespace

int nkmain(const NkEntryState &state) {
	fournil::Options options;
	options.Lire(state.args);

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

	// La pièce gardée la dernière fois revient toute seule (S5).
	fournil::Sauvegarde sauvegarde;
	sauvegarde.RetenirOrigine(objets);
	if (options.essaiGarde) {
		(void)fournil::EssayerGarde(objets, piece.LesCotes());
	}
	else if (options.garde && sauvegarde.Existe()) {
		AppliquerGarde(Garde::RECHARGER, sauvegarde, objets, interaction, piece.LesCotes());
	}

	// La fournée (data/fournee.txt) et le trajet de la tête pendant la fournée.
	fournil::Fournee fournee;
	const bool fourneeLue = fournee.Charger("data/fournee.txt", objets);
	fournil::Trajet trajet;
	nkentseu::NkChrono horloge; // l'heure de chaque point du trajet
	(void)horloge.Reset();

	// Le panneau, au mur du fond entre le pétrin et le four ; le son, devant
	// la porte du four.
	fournil::Panneau panneau;
	panneau.Placer(piece.LesCotes(), 2.20f);
	NkVec3f sourceFour(0.f, 1.0f, 0.f);
	for (uint32 i = 0; i < objets.Liste().Size(); ++i) {
		const fournil::Objet &o = objets.Liste()[i];
		if (o.nom == "four") sourceFour = o.VersPiece(NkVec3f(0.f, 1.0f, o.localMax.z));
	}
	fournil::SonPlace son;
	son.Demarrer(sourceFour);

	NkWindowConfig cfg;
	cfg.title = "Fournil VR - souris : regarder | E : saisir/poser | R : tourner | T : se teleporter | G : garder | L : recharger | Echap : quitter";
	cfg.width = options.largeur;
	cfg.height = options.hauteur;
	cfg.centered = true;
	cfg.noActivate = options.discret;
	cfg.alwaysOnTop = options.discret; // cachée, elle serait bridée à la cadence de l'écran
	if (options.role != fournil::RoleReseau::AUCUN) {
		// Deux instances sur le même écran : le guide à gauche, la personne servie à droite.
		const bool guide = options.role == fournil::RoleReseau::GUIDE;
		cfg.title = guide ? "Fournil VR - guide" : "Fournil VR - personne servie";
		cfg.centered = false;
		cfg.x = guide ? 0 : int32(options.largeur) + 16;
		cfg.y = 60;
	}
	cfg.vsync = options.vsync;
	NkWindow fenetre(cfg);
	if (!fenetre.IsValid()) {
		logger.Errorf("[fournil] la fenetre n'a pas pu s'ouvrir");
		return 2;
	}

	const fournil::Cotes &c = piece.LesCotes();
	// Le guide (ou une personne seule) part du centre, la personne servie de la porte.
	const NkVec3f depart(c.solLongueur * 0.5f, 1.70f,
						 options.role == fournil::RoleReseau::SERVIE ? -0.60f : -c.solLargeur * 0.5f);
	fournil::Tete tete;
	tete.ReglerPrediction(options.prediction);
	logger.Infof("[tete] prediction de pose %s", options.prediction ? "active" : "inactive");
	if (!tete.Creer(&fenetre, c.ipdMm, depart)) {
		return 3;
	}

	NkDeviceInitInfo devInit{};
	devInit.surface = fenetre.GetSurfaceDesc();
	devInit.width = fenetre.GetSize().x;
	devInit.height = fenetre.GetSize().y;
	devInit.context.vulkan.vsync = options.vsync;
	devInit.context.dx11.vsync = options.vsync;
	devInit.context.dx12.vsync = options.vsync;
	if (!options.vsync) devInit.context.opengl.swapInterval = NkGLSwapInterval::NK_GL_SWAP_IMMEDIATE;
	NkIDevice *device = NkDeviceFactory::CreateAutoDetect(devInit);
	if (device == nullptr) {
		logger.Errorf("[fournil] aucune API graphique disponible");
		tete.Detruire();
		return 4;
	}
	NkRendererConfig configRendu = NkRendererConfig::For2D(devInit.api, devInit.width, devInit.height);
	configRendu.vsync = options.vsync;
	NkRenderer *ecran = NkRenderer::Create(device, configRendu);
	if (ecran == nullptr || !ecran->Initialize()) {
		logger.Errorf("[fournil] le renderer n'a pas pu s'initialiser");
		tete.Detruire();
		NkDeviceFactory::Destroy(device);
		return 5;
	}
	logger.Infof("[fournil] API graphique : %s", NkGraphicsApiName(devInit.api));

	const float32 l = float32(devInit.width);
	const float32 h = float32(devInit.height);
	// Stéréo : un œil par moitié de fenêtre. Une seule vue : toute la fenêtre.
	Vue vues[2];
	const uint32 nbVues = options.yeux;
	vues[0].zone = { 0.f, 0.f, nbVues == 2 ? l * 0.5f : l, h };
	vues[1].zone = { l * 0.5f, 0.f, l * 0.5f, h };

	fournil::Rendu rendu;
	rendu.Optimiser(options.optim);
	rendu.Remplir(options.plein);
	fournil::TempsImage temps;
	// À deux instances, le fichier par défaut n'est pas écrit (chacune effacerait l'autre).
	const bool seul = options.role == fournil::RoleReseau::AUCUN;
	const NkString fichierMesure = (options.mesure.Empty() && seul) ? NkString("mesures/temps_image.txt") : options.mesure;
	temps.Configurer(fichierMesure, !options.mesure.Empty(),
					 NkString::Format("yeux %u, optim %u, plein %u, vsync %u, prediction %u, fenetre %ux%u, %s%s", options.yeux, options.optim ? 1u : 0u, options.plein ? 1u : 0u,
									  options.vsync ? 1u : 0u, options.prediction ? 1u : 0u, devInit.width, devInit.height, NkGraphicsApiName(devInit.api),
									  !options.essaiTrajet ? "" : (options.traceBrute ? ", essai trajet brut" : ", essai trajet lisse")));
	fournil::Reseau reseau;
	reseau.MesurerLatence(options.latence);
	if (!seul && !reseau.Demarrer(options.role, options.pair, uint16(options.port))) {
		logger.Warn("[reseau] le programme continue seul");
	}
	// La couleur dit le rôle de l'autre : magenta = le guide, vert clair = la personne servie.
	const math::NkVec4f couleurAutre = options.role == fournil::RoleReseau::SERVIE
										   ? math::NkVec4f{ 1.00f, 0.35f, 0.90f, 1.f }
										   : math::NkVec4f{ 0.60f, 1.00f, 0.45f, 1.f };
	uint64 image = 0;
	bool tourne = true;
	bool lisibiliteNotee = false;
	while (tourne && fenetre.IsOpen()) {
		fournil::Commandes commandes;
		Garde garde = Garde::RIEN;
		bool rejouer = image == 0; // la fournée démarre seule à la première image
		NkEvent *ev = nullptr;
		while (NkEvents().PollEvent(ev)) {
			if (ev->As<NkWindowCloseEvent>() != nullptr) tourne = false;
			if (const auto *touche = ev->As<NkKeyPressEvent>()) Touche(*touche, tete, commandes, tourne, rejouer, garde);
		}
		if (rejouer && options.essaiTrajet) {
			const float32 vraie = fournil::JouerEssai(trajet);
			logger.Infof("[trajet] essai : %.2f m vrais, %.2f m bruts (%u points), %.2f m lisses (%u points)", vraie,
						 trajet.LongueurBrute(), trajet.Nombre(), trajet.Longueur(), trajet.NombreGardes());
		}
		else if (rejouer && fourneeLue) {
			fournee.Recommencer();
			trajet.Demarrer();
		}
		if (!tourne) break;

		temps.Debut();
		if (!tete.MettreAJour()) break;
		commandes.saisir = commandes.saisir || tete.ActionSaisir();
		commandes.teleporter = commandes.teleporter || tete.ActionTeleporter();
		if (tete.PoseValide()) {
			interaction.MettreAJour(tete.CentreTete(), tete.Regard(), commandes, objets, c, tete);
			AppliquerGarde(garde, sauvegarde, objets, interaction, c);
			son.Ecouter(tete.CentreTete(), tete.Regard(), tete.Haut());

			// La fournée : on enregistre le trajet tant qu'elle n'est pas finie.
			trajet.Ajouter(tete.CentreTete(), horloge.Elapsed().ToSeconds());
			if (fournee.MettreAJour(tete.CentreTete(), objets) && fournee.Finie()) {
				trajet.Arreter();
				logger.Infof("[trajet] fournee terminee en %.1f s : %.2f m lisses (%u points), %.2f m bruts (%u points)",
							 trajet.Duree(), trajet.Longueur(), trajet.NombreGardes(), trajet.LongueurBrute(),
							 trajet.Nombre());
			}
			panneau.DefinirFournee(fournee.Consigne(objets),
								   NkString::Format("Distance parcourue : %.2f m", trajet.Longueur()));
		}

		if (tete.PoseValide()) {
			reseau.MettreAJour({ tete.CentreTete(), tete.Regard(), tete.Haut() });
			if (nbVues == 2) {
				vues[0].oeil = tete.OeilGauche();
				vues[1].oeil = tete.OeilDroit();
			}
			else {
				vues[0].oeil = tete.OeilCentre(2.f); // la fenêtre fait deux fois la zone d'un œil
			}
		}
		temps.FinEtape(fournil::Etape::TETE);

		if (ecran->BeginFrame()) {
			temps.FinEtape(fournil::Etape::DEBUT);
			if (NkRender2D *r2d = ecran->GetRender2D()) {
				r2d->FillRect({ 0.f, 0.f, l, h }, { 18.f / 255.f, 18.f / 255.f, 24.f / 255.f, 1.f });
				rendu.Preparer(piece, objets);
				if (tete.PoseValide()) {
					NkTextRenderer *texte = ecran->GetTextRenderer();
					for (uint32 v = 0; v < nbVues; ++v) rendu.DessinerOeil(r2d, piece, vues[v].oeil, vues[v].zone);
					// Pleins, les meubles viennent en dernier : ils cachent ce qui est derrière eux.
					for (uint32 v = 0; v < nbVues; ++v) {
						if (rendu.Plein()) rendu.DessinerCible(r2d, interaction, vues[v].oeil, vues[v].zone);
						else rendu.DessinerObjets(r2d, objets, interaction, vues[v].oeil, vues[v].zone);
					}
					for (uint32 v = 0; v < nbVues; ++v)
						fournil::DessinerTrajet(r2d, rendu, trajet, options.traceBrute, vues[v].oeil, vues[v].zone);
					temps.FinEtape(fournil::Etape::LIGNES);
					for (uint32 v = 0; v < nbVues; ++v)
						panneau.Dessiner(r2d, texte, rendu, interaction, vues[v].oeil, vues[v].zone);
					fournil::PoseTete autre;
					const bool present = reseau.Autre(autre);
					temps.FinEtape(fournil::Etape::PANNEAU);
					if (rendu.Plein()) {
						for (uint32 v = 0; v < nbVues; ++v)
							rendu.DessinerMeublesPleins(r2d, objets, interaction, vues[v].oeil, vues[v].zone,
														present ? &autre : nullptr, couleurAutre);
						temps.FinEtape(fournil::Etape::LIGNES);
					}
					// Après le panneau : accroché au mur, il est toujours derrière la tête.
					else if (present) {
						for (uint32 v = 0; v < nbVues; ++v)
							rendu.DessinerTete(r2d, autre, vues[v].oeil, vues[v].zone, couleurAutre);
					}
					if (!lisibiliteNotee) {
						lisibiliteNotee = true;
						logger.Infof("[rendu] premiere image : %u faces pleines, %u lignes", rendu.Faces(), rendu.Lignes());
						const NkVec3f &t = tete.CentreTete();
						const NkVec3f &p = panneau.Centre();
						const float32 dx = p.x - t.x, dy = p.y - t.y, dz = p.z - t.z;
						logger.Infof("[panneau] lettres de %.1f px (premiere vue) a %.2f m du panneau",
									 panneau.HauteurLettresPx(vues[0].oeil, vues[0].zone),
									 nkentseu::math::NkSqrt(dx * dx + dy * dy + dz * dz));
					}
				}
			}
			temps.FinEtape(fournil::Etape::PANNEAU);
			ecran->Present(); // Present avant EndFrame : Present soumet l'image
			ecran->EndFrame();
			temps.FinEtape(fournil::Etape::PRESENTATION);
		}
		temps.Fin(rendu.Lignes(), tete.PoseValide());

		++image;
		if (options.images != 0 && image >= options.images) tourne = false;
	}

	logger.Infof("[fournil] %llu images, %u teleportation(s)", (unsigned long long)image, interaction.Teleportations());
	reseau.Arreter();
	son.Arreter();
	tete.Detruire();
	NkRenderer::Destroy(ecran);
	NkDeviceFactory::Destroy(device);
	return 0;
}
