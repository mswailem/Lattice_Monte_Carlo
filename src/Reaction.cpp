#include "Reaction.h"
#include "Lattice.h"

Reaction::Reaction(std::string name, std::function<bool(Lattice &lattice, Species &species)> condition, std::function<void(Lattice &lattice, Species &species)> change_state, double propensity) 
: m_name(name), m_condition(condition), m_change_state(change_state), m_propensity(propensity) {
	m_number = 0;
}

Reaction::~Reaction() {
}

void Reaction::execute(Lattice &lattice, Species &species) {
	// NOTE: Might instead add a bool to check if reaction requires picking a neighbor, might improve performance?
	lattice.pick_neighbor();
	if (m_condition(lattice, species)) {
		m_change_state(lattice, species);
		m_number += 1;
	}
}
