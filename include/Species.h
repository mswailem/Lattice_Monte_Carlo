#ifndef SPECIES_H
#define SPECIES_H

#include <vector>
#include <cmath>
#include <string>


class Species {

	public:
		Species(std::string name, bool is_restricted, int N);
		// Default constructor for using this in maps
		Species() {}
		~Species();
		void increment_n_x(int site, int n);
		void Initialize(int num_of_sites);

		int get_N() const { return m_N; }
		int get_N_prev() const {return m_N_prev; }
		double get_propensity() const { return total_propensity; }
		const std::string& get_name() const { return m_name; }
		bool is_restricted() const { return q_restricted; }

		const int& get_n_x(int site) const { return n_x[site]; }
		const std::vector<int>& get_n_x_view() const { return n_x; }

		void reset_N() { m_N = 0; }
		void swap_N() { m_N_prev = m_N;}
		void increment_propensity(double p) { total_propensity += p; }


	private:
		std::string m_name;
		std::vector<int> n_x;
		int m_N, m_N_prev; // m_N_prev is used to store the previous value of m_N this is used to calculate the effective reaction rates
		double total_propensity;
		bool q_restricted = false; // If true, then the species is restricted by K

};

#endif
