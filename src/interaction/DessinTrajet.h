// =============================================================================
// DessinTrajet.h
// Le trajet de la tête dessiné au sol, en orange, vu par un œil.
//
// Le trajet propre (par défaut) ne trace que la ligne des points gardés. Le
// trajet brut trace un segment par image enregistrée : c'est l'« avant » de la
// mesure de S4 (option --trace brut).
// =============================================================================
#pragma once

#include "Rendu.h"
#include "Trajet.h"

namespace fournil {

	void DessinerTrajet(nkentseu::renderer::NkRender2D *cible, Rendu &rendu, const Trajet &trajet, bool brut,
						const Oeil &oeil, const Zone &zone);

} // namespace fournil
