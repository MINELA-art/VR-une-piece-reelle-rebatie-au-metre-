// =============================================================================
// Options.cpp
// =============================================================================
#include "Options.h"

#include "NKLogger/NkLog.h"

namespace fournil {

	namespace {

		// « 800x400 » ; faux si ce n'est pas une taille raisonnable.
		bool Taille(const NkString &texte, uint32 &largeur, uint32 &hauteur) {
			uint32 v[2] = { 0, 0 };
			uint32 k = 0;
			for (uint32 i = 0; i < texte.Length(); ++i) {
				const char c = texte[i];
				if (c == 'x' && k == 0) k = 1;
				else if (c >= '0' && c <= '9' && v[k] < 10000) v[k] = v[k] * 10 + uint32(c - '0');
				else return false;
			}
			if (v[0] < 200 || v[1] < 100 || v[0] > 8000 || v[1] > 8000) return false;
			largeur = v[0];
			hauteur = v[1];
			return true;
		}

	} // namespace

	void Options::Lire(const nkentseu::NkVector<NkString> &args) {
		for (nkentseu::usize i = 0; i < args.Size(); ++i) {
			const NkString &nom = args[i];
			if (nom.Length() < 3 || nom[0] != '-' || nom[1] != '-') continue; // le programme, ou une valeur
			if (i + 1 >= args.Size()) {
				logger.Warnf("[options] %s : valeur manquante", nom.CStr());
				return;
			}
			const NkString &valeur = args[++i];
			uint64 n = 0;
			const bool nombre = valeur.ToUInt64(n);
			if (nom == "--images" && nombre) images = n;
			else if (nom == "--yeux" && nombre && (n == 1 || n == 2)) yeux = uint32(n);
			else if (nom == "--vsync" && nombre && n <= 1) vsync = (n == 1);
			else if (nom == "--optim" && nombre && n <= 1) optim = (n == 1);
			else if (nom == "--fenetre" && Taille(valeur, largeur, hauteur)) continue;
			else if (nom == "--discret" && nombre && n <= 1) discret = (n == 1);
			else if (nom == "--prediction" && nombre && n <= 1) prediction = (n == 1);
			else if (nom == "--role" && valeur == "guide") role = RoleReseau::GUIDE;
			else if (nom == "--role" && valeur == "servie") role = RoleReseau::SERVIE;
			else if (nom == "--pair") pair = valeur;
			else if (nom == "--port" && nombre && n >= 1 && n <= 65534) port = uint32(n);
			else if (nom == "--mesure") mesure = valeur;
			else if (nom == "--mesure-latence") latence = valeur;
			else if (nom == "--garde") garde = valeur;
			else if (nom == "--arrangement" && valeur == "garde") origine = false;
			else if (nom == "--arrangement" && valeur == "origine") origine = true;
			else if (nom == "--essai-garde" && nombre && n <= 1) essaiGarde = (n == 1);
			else if (nom == "--plein" && nombre && n <= 1) plein = (n == 1);
			else if (nom == "--trace" && valeur == "lisse") traceBrute = false;
			else if (nom == "--trace" && valeur == "brut") traceBrute = true;
			else if (nom == "--essai-trajet" && nombre && n <= 1) essaiTrajet = (n == 1);
			else logger.Warnf("[options] ignoree : %s %s", nom.CStr(), valeur.CStr());
		}
	}

} // namespace fournil
