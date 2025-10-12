#include "Reaction.h"
#include "Lattice.h"
#include <iostream>
#include <unordered_map>

Reaction::Reaction(std::string name, std::vector<ReactionComponent> reactants, std::vector<ReactionComponent> products, double rate) :
	name(std::move(name)),
	reactants(std::move(reactants)),
	products(std::move(products)),
	rate_constant(rate) {

	number_of_executions = 0;
	for (auto &rc : this->reactants) {
		if (rc.locality == ComponentLocality::NEIGHBORING) {
			continue;
		}
		Species* sp = rc.species;
		sp->increment_propensity(rate);
	}
}

Reaction::~Reaction() {
}

const int Reaction::involves_species(Species* sp) const {
	for (const auto& rc : reactants) {
		if (rc.species == sp && rc.locality == ComponentLocality::ON_SITE) {
			return 1;
		}
	}
	return 0;
}

bool Reaction::execute(Lattice& lattice) {
	int site = lattice.get_selected_site();
	int neighbor = -1; // Initialize to invalid
	if (lattice.get_d() > 0) {
		lattice.pick_neighbor();
		neighbor = lattice.get_selected_neighbor();
	}

	// --- 1. Reactant Availability Check ---
	for (const auto& rc : reactants) {
		int site_to_check = (rc.locality == ComponentLocality::ON_SITE) ? site : neighbor;
		if (rc.species->get_n_x(site_to_check) < rc.stoichiometry) {
			return false; // Not enough reactants.
		}
	}

	// --- 2. Net Change and Capacity Check ---
	std::unordered_map<Species*, int> on_site_change;
	std::unordered_map<Species*, int> neighbor_change;

	for (const auto& rc : reactants) {
		if (rc.locality == ComponentLocality::ON_SITE) {
			on_site_change[rc.species] -= rc.stoichiometry;
		} else {
			neighbor_change[rc.species] -= rc.stoichiometry;
		}
	}
	for (const auto& pc : products) {
		if (pc.locality == ComponentLocality::ON_SITE) {
			on_site_change[pc.species] += pc.stoichiometry;
		} else {
			neighbor_change[pc.species] += pc.stoichiometry;
		}
	}

	for (const auto& [sp, change] : on_site_change) {
		if (sp->is_restricted() && (sp->get_n_x(site) + change > lattice.get_K())) {
			return false; // Final state would exceed capacity.
		}
	}
	if (neighbor != -1) {
		for (const auto& [sp, change] : neighbor_change) {
			if (sp->is_restricted() && (sp->get_n_x(neighbor) + change > lattice.get_K())) {
				return false; // Final state would exceed capacity.
			}
		}
	}


	// --- 3. If all checks pass, execute the reaction ---
	// A) Remove reactants
	for (auto& rc : reactants) {
		int site_to_modify = (rc.locality == ComponentLocality::ON_SITE) ? site : neighbor;
		rc.species->increment_n_x(site_to_modify, -rc.stoichiometry);
		lattice.increment_propensity(site_to_modify, -rc.species->get_propensity() * rc.stoichiometry);
		lattice.increment_N(-rc.stoichiometry);
	}

	// B) Add products
	for (auto& pc : products) {
		int site_to_modify = (pc.locality == ComponentLocality::ON_SITE) ? site : neighbor;
		pc.species->increment_n_x(site_to_modify, pc.stoichiometry);
		lattice.increment_propensity(site_to_modify, pc.species->get_propensity() * pc.stoichiometry);
		lattice.increment_N(pc.stoichiometry);
	}

	number_of_executions++;
	return true;
}
