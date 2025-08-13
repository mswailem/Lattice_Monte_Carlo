#ifndef REACTIONS_H
#define REACTIONS_H

#include <functional>
#include <string>

class Lattice;
class Species;

class Reaction {

 	public:
		Reaction(std::string name, std::function<bool(Lattice &lattice, Species &species)> condition, std::function<void(Lattice &lattice, Species &species)> change_state, double propensity);
		~Reaction();
		void execute(Lattice &lattice, Species &species); // Function to execture the reaction
		double get_propensity() const { return m_propensity; }
		std::string get_name() const { return m_name; }
		int get_number() const { return m_number; }
		void reset_number() { m_number = 0; }

	private:
		std::function<bool(Lattice &lattice, Species &species)> m_condition; // The function that checks the conditions for the reaction
		std::function<void(Lattice &lattice, Species &species)> m_change_state; // The function that actually changes the state of the system by performing the reaction
		double m_propensity; // The rate of the reaction
		std::string m_name;
		int m_number;

};

#endif
