#ifndef reactions_H
#define reactions_H

#include "Lattice.h"
#include "Reaction.h"

// TODO: Perhaps change the whole structure of my project to use QT signals and slots?

// Birth reaction A->2A
inline void birth_reaction(Lattice &lattice, Species &species) {
	int site = lattice.get_selected_site();
	lattice.increment_N(1);
	species.increment_n_x(site, 1);
	lattice.increment_propensity(site, species.get_propensity());
}

// Death reaction A->0
inline void death_reaction(Lattice &lattice, Species &species) {
	int site = lattice.get_selected_site();
	lattice.increment_N(-1);
	species.increment_n_x(site, -1);
	lattice.increment_propensity(site, -species.get_propensity());
}

inline void coagulation_reaction(Lattice &lattice, Species &species) {
	int neighbor = lattice.get_selected_neighbor();
	lattice.increment_N(-1);
	species.increment_n_x(neighbor, -1);
	lattice.increment_propensity(neighbor, -species.get_propensity());
}

inline void hopping_reaction(Lattice& lattice, Species &species) {
	int site = lattice.get_selected_site();
	int neighbor = lattice.get_selected_neighbor();
	species.increment_n_x(neighbor, 1);
	species.increment_n_x(site, -1);
	lattice.increment_propensity(site, -species.get_propensity());
	lattice.increment_propensity(neighbor, species.get_propensity());
}

inline bool no_condition(Lattice &lattice, Species &species) {
	return true;
}

inline bool site_restriction(Lattice &lattice, Species &species) {
	int neighbor = lattice.get_selected_neighbor();
	return species.get_n_x(neighbor) < lattice.get_K();
}

inline bool coagulation_condition(Lattice &lattice, Species &species) {
	int neighbor = lattice.get_selected_neighbor();
	return species.get_n_x(neighbor) > 0;
}

#endif // !reactions_H
