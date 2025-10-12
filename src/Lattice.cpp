#include "Lattice.h"
#include "Reaction.h"
#include <iostream>
#include <stdexcept>

Lattice::Lattice(int d, int L, int s, int K) : m_d(d), m_L(L), m_s(s), N(0), m_K(K) {
	m_num_of_sites = pow(L, d);
}

Lattice::~Lattice() {
}

bool Lattice::Initialize() {
	if (m_species.size() == 0) {
		return false;
	}

	site_propensity.resize(m_num_of_sites);
	for (auto &sp : m_species) {
		sp->Initialize(m_num_of_sites);
		int s_N = sp->get_N();
		sp->reset_N(); // This is done so that I do not double count the initial number of individuals
		if (sp->is_restricted() && s_N > m_K*m_num_of_sites) {
			throw std::runtime_error("The number of individuals of species " + sp->get_name() + " is greater than the maximum allowed by the lattice.");
		}
		while (s_N > 0) {
			pick_site(SiteSelectionMode::Random);
			if (sp->is_restricted() && sp->get_n_x(selected_site) >= m_K) {
				continue;
			}
			sp->increment_n_x(selected_site, 1);
			increment_N(1);
			increment_propensity(selected_site, sp->get_propensity());
			s_N--;
		}	
	}
	return true;
}

void Lattice::update_lattice(bool debugging) {
	for (auto &sp : m_species) {
		sp->swap_N();
	}
	int hits = N;
	if (debugging) {
		std::cout << "Total hits this step: " << hits << std::endl;
	}
	bool r_success;
	while (hits > 0) {
		pick_site(SiteSelectionMode::Weighted);
		if (debugging) {
			std::cout << "Selected site: " << selected_site << std::endl;
		}
		Species& selected_species = pick_species(selected_site);
		if (debugging) {
			std::cout << "Selected species: " << selected_species.get_name() << " with n_x = " << selected_species.get_n_x(selected_site) << " and propensity = " << selected_species.get_propensity() << std::endl;
		}
		double dice = dist(rng) * selected_species.get_propensity();
		if (debugging) {
			std::cout << "Dice: " << dice << std::endl;
		}
		double sum_propensity = 0;
		for (auto &r : m_reactions) {
			sum_propensity += r->get_propensity() * r->involves_species(&selected_species);
			if (debugging) {
				std::cout << "Checking reaction: " << r->get_name() << " with propensity = " << r->get_propensity() << " and cumulative propensity = " << sum_propensity << std::endl;
			}
			if (dice < sum_propensity) {
				if (debugging) {
					std::cout << "Selected reaction: " << r->get_name() << std::endl;
				}
				r_success = r->execute(*this);
				if (debugging) {
					if (r_success){ 
						std::cout << "Reaction executed." << std::endl;
						std::cout << "Updated site: " << selected_site << " n_x = " << selected_species.get_n_x(selected_site) << std::endl;
					} else {
						std::cout << "Reaction not executed." << std::endl;
					}
					std::cout << "Press Enter to continue..." << std::endl;
					std::cin.get();
				}
				hits--;
				break;
			}
		}
	}
}

void Lattice::increment_propensity(int site, double propensity) {
	site_propensity[site] += propensity;
	total_propensity += propensity;
}

void Lattice::pick_site(SiteSelectionMode mode) {
	if (mode == SiteSelectionMode::Random) {
		selected_site = dist(rng) * m_num_of_sites;
		return;
	}
	double dice = dist(rng) * total_propensity;
	double sum_propensity = 0;
	for (int site = 0; site < m_num_of_sites; site++) {
		sum_propensity += site_propensity[site];
		if (dice < sum_propensity) {
			selected_site = site;
			return;
		}
	}
	throw std::runtime_error("No site selected. This should never happen.");
}

Species& Lattice::pick_species(int site) {
	double dice = dist(rng) * site_propensity[site];
	double sum_propensity = 0;
	for (auto &sp : m_species) {
		sum_propensity += sp->get_propensity()*sp->get_n_x(site);
		if (dice < sum_propensity) {
			return *sp;
		}
	}
	throw std::runtime_error("No species selected. This should never happen.");
}

void Lattice::pick_neighbor() {
	selected_neighbor = selected_site;
	int direction = dist(rng) * m_d;
	int sign = dist(rng) < 0.5 ? -1 : 1;
	selected_neighbor += sign*pow(m_L, direction);
	if (selected_neighbor < 0) {
		selected_neighbor += m_num_of_sites;
		return;
	} else if (selected_neighbor >= m_num_of_sites) {
		selected_neighbor -= m_num_of_sites;
		return;
	} else {
		return;
	}
	throw std::runtime_error("No neighbor selected. This should never happen.");
}

void Lattice::reset_reaction_numbers() {
	for (auto &reaction : m_reactions) {
		reaction->reset_number();
	}
}
