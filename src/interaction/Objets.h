// =============================================================================
// Objets.h
// Les meubles du fournil, chargés depuis des fichiers.
// - data/arrangement.txt : un objet par ligne (nom, fichier .obj, position au
//   sol en cm, rotation en degrés, fixe ou mobile, libellé affiché).
// - data/objets/*.obj : la forme de chaque meuble en fil de fer (lignes « v »
//   pour les sommets, « l » pour les arêtes, « f » pour les faces pleines), en
//   mètres, origine au sol au centre de l'objet. Sans aucune ligne « l », les
//   arêtes sont celles des faces.
// La rotation est un quart de tour (0, 90, 180, 270) autour de la verticale :
// la boîte englobante reste alignée sur les axes de la pièce.
// =============================================================================
#pragma once

#include "NKMath/NKMath.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"

namespace fournil {

	using nkentseu::float32;
	using nkentseu::int32;
	using nkentseu::uint32;
	using nkentseu::NkString;
	using nkentseu::NkVector;
	using nkentseu::math::NkVec3f;

	// Une face pleine (S5) : ses sommets sont indices[premier .. premier + nombre - 1].
	struct Face {
		uint32 premier = 0;
		uint32 nombre = 0;
	};

	// Un morceau de meuble (un plateau, un pied, une arête seule...) : ce qui se
	// dessine d'un bloc, du plus loin au plus proche. Il est calculé au chargement :
	// les faces qui partagent des sommets forment un morceau.
	struct Morceau {
		NkVec3f min{ 0.f, 0.f, 0.f }; // repère de l'objet
		NkVec3f max{ 0.f, 0.f, 0.f };
		NkVector<uint32> faces;  // indices dans Objet::faces
		NkVector<uint32> aretes; // paires d'indices dans Objet::sommets
	};

	struct Objet {
		NkString nom;
		NkString libelle;            // nom affiché, avec son article
		NkString fichier;
		NkVector<NkVec3f> sommets;   // repère de l'objet, en mètres
		NkVector<uint32> aretes;     // paires d'indices dans sommets
		NkVector<uint32> indices;    // sommets des faces, bout à bout
		NkVector<Face> faces;
		NkVector<Morceau> morceaux;
		NkVec3f localMin{ 0.f, 0.f, 0.f };
		NkVec3f localMax{ 0.f, 0.f, 0.f };
		NkVec3f position{ 0.f, 0.f, 0.f }; // centre au sol, repère de la pièce
		int32 quartsDeTour = 0;            // 0..3
		bool fixe = false;

		// Un point du repère de l'objet dans le repère de la pièce.
		NkVec3f VersPiece(const NkVec3f &local) const;
		// Boîte englobante dans la pièce, pour une position donnée.
		void Boite(const NkVec3f &centre, NkVec3f &min, NkVec3f &max) const;
		void Boite(NkVec3f &min, NkVec3f &max) const { Boite(position, min, max); }
		// Demi-emprise au sol (x, z) dans la pièce, rotation comprise.
		float32 DemiX() const;
		float32 DemiZ() const;
	};

	// Une ligne d'un fichier d'arrangement.
	struct LigneArrangement {
		NkString nom;
		NkString fichier;
		NkString libelle;
		float32 x = 0.f, z = 0.f; // mètres
		int32 quarts = 0;
		bool fixe = false;
	};

	class Objets {
		public:
			// Lit l'arrangement puis chaque fichier .obj qu'il nomme.
			bool Charger(const char *arrangement);

			NkVector<Objet> &Liste() noexcept { return mObjets; }
			const NkVector<Objet> &Liste() const noexcept { return mObjets; }

		private:
			bool ChargerObj(Objet &objet) const;
			static void Decouper(Objet &objet); // remplit morceaux

			NkVector<Objet> mObjets;
	};

	// Lit un fichier d'arrangement (data/arrangement.txt, ou celui que garde
	// Sauvegarde). illisibles : le nombre de lignes ignorées. Faux s'il est introuvable.
	bool LireArrangement(const char *chemin, NkVector<LigneArrangement> &lignes, uint32 &illisibles);

	// Cherche un fichier depuis le dossier courant puis en remontant de trois
	// dossiers. TrouverFichier rend son chemin, LireFichierTexte son texte. Faux
	// s'il est introuvable.
	bool TrouverFichier(const char *chemin, NkString &complet);
	bool LireFichierTexte(const char *chemin, NkString &texte);

} // namespace fournil
