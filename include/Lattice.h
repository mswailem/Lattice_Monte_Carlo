#ifndef LATTICE_H
#define LATTICE_H

// Includes
#include "Reaction.h"
#include "Species.h"
#include <vector>
#include <math.h>
#include <random>
#include <memory>

// This is used to specify the ways of selecting random sites:
enum class SiteSelectionMode {
    Random,   // completely random site selection
    Weighted  // selection weighted by species propensity
};

// Class definition
// This class is a d-dimensional hypercubic lattice with periodic boundary conditions
class Lattice {
	public:
		Lattice(int d, int L, int s, int K); // d is the dimension, L is the linear size, s is the number of species, K is the site capacity (0 is infinite)
		~Lattice();

		int get_N() const { return N; }
		int get_K() const { return m_K; }
		int get_L() const { return m_L; }
		int get_d() const { return m_d; }
		int get_s() const { return m_s; }
		int get_num_of_sites() const { return m_num_of_sites; }


		void add_species(std::unique_ptr<Species> s) { m_species.push_back(std::move(s)); }
		void add_reaction(std::unique_ptr<Reaction> r) { m_reactions.push_back(std::move(r)); }
		void increment_N(int n) { N += n; }

		int get_selected_neighbor() const { return selected_neighbor; }
		int get_selected_site() const { return selected_site; }

		const std::vector<std::unique_ptr<Species>>& get_species_view() const { return m_species; }
		const std::vector<std::unique_ptr<Reaction>>& get_reactions_view() const { return m_reactions; }

		bool Initialize();
		void update_lattice(const bool debugging=false);
		void increment_propensity(int site, double propensity);
		void pick_neighbor();
		void reset_reaction_numbers();


	private:
		// Random number generator
		std::random_device rd{};
		std::mt19937 rng{rd()};
		std::uniform_real_distribution<double> dist{0.0, 1.0};
		int selected_site;
		int selected_neighbor;

		// Lattice parameters
		int m_d, m_L, m_s, N, m_K;
		int m_num_of_sites; // This is the number of sites in the lattice
		double total_propensity;

		// Lattice data
		std::vector<std::unique_ptr<Species>> m_species;
		std::vector<std::unique_ptr<Reaction>> m_reactions;

		// Lattice methods
		void pick_site(SiteSelectionMode mode); // type is 0 for completely random, anything else for random site weighted by species propensity
		Species& pick_species(int site);
		std::vector<double> site_propensity;

};

#endif
