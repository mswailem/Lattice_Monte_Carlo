#ifndef SPECIES_H
#define SPECIES_H

#include <vector>
#include "Reaction.h"
#include <cmath>

class Species {

	public:
		Species(bool is_restricted, int N);
		// Default constructor for using this in maps
		Species() {}
		~Species();
		void increment_n_x(int site, int n);
		void add_reaction(Reaction r);
		int get_N() const { return m_N; }
		int get_N_prev() const {return m_N_prev; }
		std::vector<Reaction>& get_reactions() { return m_reactions; }
		double get_propensity() const { return total_propensity; }
		void Initialize(int num_of_sites);
		int get_n_x(int site) const { return n_x[site]; }
		bool is_restricted() const { return q_restricted; }
		void reset_N() { m_N = 0; }
		void swap_N() { m_N_prev = m_N;}

	private:
		std::vector<Reaction> m_reactions;
		std::vector<int> n_x;
		int m_N, m_N_prev; // m_N_prev is used to store the previous value of m_N this is used to calculate the effective reaction rates
		double total_propensity;
		bool q_restricted = false; // If true, then the species is restricted by K

};

#endif
