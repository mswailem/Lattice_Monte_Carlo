#ifndef REACTION_H
#define REACTION_H

#include <string>
#include <vector>

class Species; // Forward declaration to avoid circular dependency
class Lattice; // Forward declaration to avoid circular dependency

enum class ComponentLocality {
    ON_SITE,    // All reactants are on the same lattice site
    NEIGHBORING // Reactants are on adjacent lattice sites
};

// Represents a single component in a reaction (e.g., 'A' with stoichiometry 2, and which site it is to be changed from)
struct ReactionComponent {
    Species* species;
    int stoichiometry;
    ComponentLocality locality; 
};

// Defines where a multi-participant reaction can occur

class Reaction {
public:
    std::string name;
    std::vector<ReactionComponent> reactants;
    std::vector<ReactionComponent> products;
    double rate_constant;
    int number_of_executions; // Counter for this reaction

    Reaction(std::string name, std::vector<ReactionComponent> reactants, std::vector<ReactionComponent> products, double rate);
	virtual ~Reaction();

    void reset_number() { number_of_executions = 0; }
    int get_number() const { return number_of_executions; }
    const std::string& get_name() const { return name; }
	const double get_propensity() const { return rate_constant; }
	const int involves_species(Species* sp) const;
	bool execute(Lattice& lattice);
};

#endif // REACTION_H
