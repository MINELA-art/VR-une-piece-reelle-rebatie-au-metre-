// =============================================================================
// EssaiTrajet.h
// Un trajet fabriqué, de longueur connue, pour vérifier la longueur et mesurer
// le dessin toujours dans les mêmes conditions (option --essai-trajet 1).
//
// Une tête marche à 1,20 m/s de poste en poste, s'arrête 5 s à chacun, et se
// balance tout le temps de quelques centimètres, à 72 images par seconde. Le
// chemin et les balancements sont des formules, sans hasard : deux lancements
// donnent les mêmes points. Ce n'est PAS le trajet d'une vraie personne.
// =============================================================================
#pragma once

#include "Trajet.h"

namespace fournil {

	// Vide le trajet, y met les points de l'essai et l'arrête.
	// Rend la vraie longueur du chemin, sans les balancements, en mètres.
	float32 JouerEssai(Trajet &trajet);

} // namespace fournil
