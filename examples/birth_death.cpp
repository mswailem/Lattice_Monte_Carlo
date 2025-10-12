#include "Lattice.h"
#include "IOHandler.h"
#include "Reaction.h"
#include "cxxopts.hpp"

bool file_provided = false;

int main (int argc, char *argv[]) {
	cxxopts::Options options("Birth_Death", "Runs the birth-death model on a lattice.");
	options.add_options()
		("debug", "Enable debug output", cxxopts::value<bool>()->default_value("false"))
		("d", "Dimension of the lattice", cxxopts::value<int>()->default_value("1"))
		("L", "Size of the lattice", cxxopts::value<int>()->default_value("100"))
		("n0", "Initial number of particles", cxxopts::value<int>()->default_value("100"))
		("K", "Carrying capacity", cxxopts::value<int>()->default_value("5"))
		("t_max", "Maximum number of time steps", cxxopts::value<int>()->default_value("1000"))
		("sigma", "Birth rate constant", cxxopts::value<double>()->default_value("1.0"))
		("Delta", "Death rate constant", cxxopts::value<double>()->default_value("1.0"))
		("out_path", "Output path for results", cxxopts::value<std::string>()->default_value("../output/bd_test.h5"))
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

	Lattice l(u_args["d"].as<int>(), u_args["L"].as<int>(), 1, u_args["K"].as<int>());
	auto s = std::make_unique<Species>("A", true, u_args["n0"].as<int>());
	Species* s_ptr = s.get();
	std::vector<ReactionComponent> birth_reactants = {{s_ptr, 1, ComponentLocality::ON_SITE}};
	std::vector<ReactionComponent> birth_products = {{s_ptr, 1, ComponentLocality::ON_SITE}, {s_ptr, 1, ComponentLocality::NEIGHBORING}};
	std::vector<ReactionComponent> death_reactants = {{s_ptr, 1, ComponentLocality::ON_SITE}};
	std::vector<ReactionComponent> death_products = {};
	std::vector<ReactionComponent> hopping_reactants = {{s_ptr, 1, ComponentLocality::ON_SITE}};
	std::vector<ReactionComponent> hopping_products = {{s_ptr, 1, ComponentLocality::NEIGHBORING}};
	auto birth = std::make_unique<Reaction>("Birth", birth_reactants, birth_products, u_args["sigma"].as<double>());
	auto death = std::make_unique<Reaction>("Death", death_reactants, death_products, u_args["Delta"].as<double>());
	auto hopping_reaction = std::make_unique<Reaction>("Hopping", hopping_reactants, hopping_products, 1.0);

	l.add_species(std::move(s));
	l.add_reaction(std::move(birth));
	l.add_reaction(std::move(death));
	l.add_reaction(std::move(hopping_reaction));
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
