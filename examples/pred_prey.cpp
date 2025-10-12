#include "IOHandler.h"
#include "Lattice.h"
#include "Reaction.h"
#include "cxxopts.hpp"

bool file_provided = false;

int main (int argc, char *argv[]) {
	cxxopts::Options options("Lotka-Volterra Predator-Prey model", "Runs the LV predator_prey model on a lattice.");
	options.add_options()
		("debug", "Enable debug output", cxxopts::value<bool>()->default_value("false"))
		("d", "Dimension of the lattice", cxxopts::value<int>()->default_value("1"))
		("L", "Size of the lattice", cxxopts::value<int>()->default_value("100"))
		("a0", "Initial number of predators", cxxopts::value<int>()->default_value("100"))
		("b0", "Initial number of prey", cxxopts::value<int>()->default_value("100"))
		("t_max", "Maximum number of time steps", cxxopts::value<int>()->default_value("1000"))
		("sigma", "Prey birth", cxxopts::value<double>()->default_value("1.0"))
		("mu", "Predator death", cxxopts::value<double>()->default_value("1.0"))
		("lambda", "Predation reaction", cxxopts::value<double>()->default_value("1.0"))
		("K", "Prey carrying capacity", cxxopts::value<int>()->default_value("1"))
		("out_path", "Output path for results", cxxopts::value<std::string>()->default_value("../output/pred_prey_test.h5"))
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

	Lattice l(u_args["d"].as<int>(), u_args["L"].as<int>(), 2, u_args["K"].as<int>());
	auto a = std::make_unique<Species>("A", false, u_args["a0"].as<int>());
	auto b = std::make_unique<Species>("B", true, u_args["b0"].as<int>());
	Species* a_ptr = a.get();
	Species* b_ptr = b.get();
	std::vector<ReactionComponent> birth_reactants = {{b_ptr, 1, ComponentLocality::ON_SITE}};
	std::vector<ReactionComponent> birth_products = {{b_ptr, 1, ComponentLocality::ON_SITE}, {b_ptr, 1, ComponentLocality::NEIGHBORING}};
	std::vector<ReactionComponent> death_reactants = {{a_ptr, 1, ComponentLocality::ON_SITE}};
	std::vector<ReactionComponent> death_products = {};
	std::vector<ReactionComponent> predation_reactants = {{a_ptr, 1, ComponentLocality::ON_SITE}, {b_ptr, 1, ComponentLocality::NEIGHBORING}};
	std::vector<ReactionComponent> predation_products = {{a_ptr, 1, ComponentLocality::ON_SITE}, {a_ptr, 1, ComponentLocality::NEIGHBORING}};
	auto birth = std::make_unique<Reaction>("Prey Birth", birth_reactants, birth_products, u_args["sigma"].as<double>());
	auto death = std::make_unique<Reaction>("Predator Death", death_reactants, death_products, u_args["mu"].as<double>());
	auto pred = std::make_unique<Reaction>("Predation", predation_reactants, predation_products, u_args["lambda"].as<double>());

	l.add_species(std::move(a));
	l.add_species(std::move(b));
	l.add_reaction(std::move(birth));
	l.add_reaction(std::move(death));
	l.add_reaction(std::move(pred));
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
