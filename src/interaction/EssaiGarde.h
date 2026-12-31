// =============================================================================
// EssaiGarde.h
// L'essai de la pièce gardée (S5, option --essai-garde 1), sur la vraie
// sauvegarde (Sauvegarde.h) mais dans un fichier à part, sous logs/ : la pièce
// gardée par la personne servie n'est pas touchée.
// =============================================================================
#pragma once

#include "Objets.h"
#include "Piece.h"

namespace fournil {

	// Déplace et tourne les meubles mobiles, garde, remet l'origine, recharge et
	// compare ; puis vérifie que trois fichiers faux sont refusés sans que rien ne
	// bouge. Vrai si tout est juste. Le résultat va au journal.
	bool EssayerGarde(Objets &objets, const Cotes &cotes);

} // namespace fournil
