#include "Species.h"

Species::Species(bool is_restricted, int N) : q_restricted(is_restricted), m_N(N), m_N_prev(N) {
}

Species::~Species() {
}

void Species::Initialize(int num_of_sites) {
	for (auto &r : m_reactions) {
		total_propensity += r.get_propensity();
	}
	n_x.resize(num_of_sites);
}

void Species::increment_n_x(int site, int n) {
	n_x[site] += n;
	m_N += n;
}

void Species::add_reaction(Reaction r) {
	m_reactions.push_back(r);
}
