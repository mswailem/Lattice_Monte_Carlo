#include "IOHandler.h"
#include "Lattice.h"
#include "Reaction.h"
#include "cxxopts.hpp"

bool file_provided = false;

int main (int argc, char *argv[]) {
	cxxopts::Options options("May Leonard", "Runs the three species cyclic may_leonard model on a lattice.");
	options.add_options()
		("debug", "Enable debug output", cxxopts::value<bool>()->default_value("false"))
		("d", "Dimension of the lattice", cxxopts::value<int>()->default_value("1"))
		("L", "Size of the lattice", cxxopts::value<int>()->default_value("100"))
		("n0", "Initial number per-species", cxxopts::value<int>()->default_value("100"))
		("t_max", "Maximum number of time steps", cxxopts::value<int>()->default_value("1000"))
		("sigma", "Birth rate", cxxopts::value<double>()->default_value("1.0"))
		("lambda", "Predation rate", cxxopts::value<double>()->default_value("1.0"))
		("K", "Prey carrying capacity", cxxopts::value<int>()->default_value("1"))
		("out_path", "Output path for results", cxxopts::value<std::string>()->default_value("../output/ml_test.h5"))
		("h,help", "Print usage");
	auto u_args = options.parse(argc, argv);
	if (u_args.count("help")) {
		std::cout << options.help() << std::endl;
		return 0;
	}
	if (u_args["debug"].as<bool>()) {
		std::cout << "Debugging enabled." << std::endl;
	}

	std::string out_path = u_args["out_path"].as<std::string>();
	IOHandler io(out_path);

	Lattice l(u_args["d"].as<int>(), u_args["L"].as<int>(), 3, u_args["K"].as<int>());
	auto a = std::make_unique<Species>("A", true, u_args["n0"].as<int>());
	auto b = std::make_unique<Species>("B", true, u_args["n0"].as<int>());
	auto c = std::make_unique<Species>("C", true, u_args["n0"].as<int>());
	Species* a_ptr = a.get();
	Species* b_ptr = b.get();
	Species* c_ptr = c.get();
	std::vector<ReactionComponent> birth_reactants_a = {{a_ptr, 1, ComponentLocality::ON_SITE}};
	std::vector<ReactionComponent> birth_products_a = {{a_ptr, 1, ComponentLocality::ON_SITE}, {a_ptr, 1, ComponentLocality::NEIGHBORING}};
	std::vector<ReactionComponent> birth_reactants_b = {{b_ptr, 1, ComponentLocality::ON_SITE}};
	std::vector<ReactionComponent> birth_products_b = {{b_ptr, 1, ComponentLocality::ON_SITE}, {b_ptr, 1, ComponentLocality::NEIGHBORING}};
	std::vector<ReactionComponent> birth_reactants_c = {{c_ptr, 1, ComponentLocality::ON_SITE}};
	std::vector<ReactionComponent> birth_products_c = {{c_ptr, 1, ComponentLocality::ON_SITE}, {c_ptr, 1, ComponentLocality::NEIGHBORING}};
	std::vector<ReactionComponent> predation_reactants_a = {{a_ptr, 1, ComponentLocality::ON_SITE}, {b_ptr, 1, ComponentLocality::NEIGHBORING}};
	std::vector<ReactionComponent> predation_products_a = {{a_ptr, 1, ComponentLocality::ON_SITE}};
	std::vector<ReactionComponent> predation_reactants_b = {{b_ptr, 1, ComponentLocality::ON_SITE}, {c_ptr, 1, ComponentLocality::NEIGHBORING}};
	std::vector<ReactionComponent> predation_products_b = {{b_ptr, 1, ComponentLocality::ON_SITE}};
	std::vector<ReactionComponent> predation_reactants_c = {{c_ptr, 1, ComponentLocality::ON_SITE}, {a_ptr, 1, ComponentLocality::NEIGHBORING}};
	std::vector<ReactionComponent> predation_products_c = {{c_ptr, 1, ComponentLocality::ON_SITE}};
	auto birth_a = std::make_unique<Reaction>("Birth A", birth_reactants_a, birth_products_a, u_args["sigma"].as<double>());
	auto birth_b = std::make_unique<Reaction>("Birth B", birth_reactants_b, birth_products_b, u_args["sigma"].as<double>());
	auto birth_c = std::make_unique<Reaction>("Birth C", birth_reactants_c, birth_products_c, u_args["sigma"].as<double>());
	auto predation_a = std::make_unique<Reaction>("Predation A", predation_reactants_a, predation_products_a, u_args["lambda"].as<double>());
	auto predation_b = std::make_unique<Reaction>("Predation B", predation_reactants_b, predation_products_b, u_args["lambda"].as<double>());
	auto predation_c = std::make_unique<Reaction>("Predation C", predation_reactants_c, predation_products_c, u_args["lambda"].as<double>());

	l.add_species(std::move(a));
	l.add_species(std::move(b));
	l.add_species(std::move(c));
	l.add_reaction(std::move(birth_a));
	l.add_reaction(std::move(birth_b));
	l.add_reaction(std::move(birth_c));
	l.add_reaction(std::move(predation_a));
	l.add_reaction(std::move(predation_b));
	l.add_reaction(std::move(predation_c));
	l.Initialize();
	io.initialize_file(l);
	io.write_timeseries_data(0, l);
	io.write_lattice_snapshot(0, l);
	for (int t = 1; t <= u_args["t_max"].as<int>(); t++) {
		l.update_lattice(u_args["debug"].as<bool>());
		io.write_timeseries_data(t, l);
		io.write_lattice_snapshot(t, l);
	}
	return 0;
}
