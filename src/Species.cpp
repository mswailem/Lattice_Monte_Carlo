#include "Species.h"
#include "Reaction.h"

Species::Species(std::string name, bool is_restricted, int N) :
	m_name(name),
	q_restricted(std::move(is_restricted)),
	m_N(N),
	m_N_prev(N) {
}

Species::~Species() {
}

void Species::Initialize(int num_of_sites) {
	n_x.resize(num_of_sites);
}

void Species::increment_n_x(int site, int n) {
	n_x[site] += n;
	m_N += n;
}
