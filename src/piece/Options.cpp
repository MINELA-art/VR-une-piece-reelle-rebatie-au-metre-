// =============================================================================
// Options.cpp
// =============================================================================
#include "Options.h"

#include "NKLogger/NkLog.h"

namespace fournil {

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
			else if (nom == "--mesure") mesure = valeur;
			else logger.Warnf("[options] ignoree : %s %s", nom.CStr(), valeur.CStr());
		}
	}

} // namespace fournil
