#include "Lattice.h"
#include "IOHandler.h"
#include "Reaction.h"
#include "cxxopts.hpp"

bool file_provided = false;

int main (int argc, char *argv[]) {
	cxxopts::Options options("Annihilation", "Runs the two species annihilation model on a lattice.");
	options.add_options()
		("debug", "Enable debug output", cxxopts::value<bool>()->default_value("false"))
		("d", "Dimension of the lattice", cxxopts::value<int>()->default_value("1"))
		("L", "Size of the lattice", cxxopts::value<int>()->default_value("100"))
		("n0", "Initial number of particles", cxxopts::value<int>()->default_value("100"))
		("c0", "Difference between particles", cxxopts::value<int>()->default_value("0"))
		("t_max", "Maximum number of time steps", cxxopts::value<int>()->default_value("1000"))
		("lambda", "Annihilation rate constant", cxxopts::value<double>()->default_value("1.0"))
		("out_path", "Output path for results", cxxopts::value<std::string>()->default_value("../output/ann_test.h5"))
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

	int a0 = ceil((double)(u_args["n0"].as<int>() + u_args["c0"].as<int>()) / 2);
	int b0 = floor((double)(u_args["n0"].as<int>() + u_args["c0"].as<int>()) / 2);

	Lattice l(u_args["d"].as<int>(), u_args["L"].as<int>(), 2, 1);
	auto a = std::make_unique<Species>("A", true, a0);
	auto b = std::make_unique<Species>("B", true, b0);
	Species* a_ptr = a.get();
	Species* b_ptr = b.get();
	std::vector<ReactionComponent> ann_reactants_a = {{a_ptr, 1, ComponentLocality::ON_SITE}, {b_ptr, 1, ComponentLocality::NEIGHBORING}};
	std::vector<ReactionComponent> ann_reactants_b = {{b_ptr, 1, ComponentLocality::ON_SITE}, {a_ptr, 1, ComponentLocality::NEIGHBORING}};
	std::vector<ReactionComponent> ann_products = {};
	std::vector<ReactionComponent> hopping_reactants_a = {{a_ptr, 1, ComponentLocality::ON_SITE}};
	std::vector<ReactionComponent> hopping_products_a = {{a_ptr, 1, ComponentLocality::NEIGHBORING}};
	std::vector<ReactionComponent> hopping_reactants_b = {{b_ptr, 1, ComponentLocality::ON_SITE}};
	std::vector<ReactionComponent> hopping_products_b = {{b_ptr, 1, ComponentLocality::NEIGHBORING}};
	auto ann_a = std::make_unique<Reaction>("Annihilation A", ann_reactants_a, ann_products, u_args["lambda"].as<double>());
	auto ann_b = std::make_unique<Reaction>("Annihilation B", ann_reactants_b, ann_products, u_args["lambda"].as<double>());
	auto hopping_reaction_a = std::make_unique<Reaction>("Hopping A", hopping_reactants_a, hopping_products_a, 1.0);
	auto hopping_reaction_b = std::make_unique<Reaction>("Hopping B", hopping_reactants_b, hopping_products_b, 1.0);

	l.add_species(std::move(a));
	l.add_species(std::move(b));
	l.add_reaction(std::move(ann_a));
	l.add_reaction(std::move(ann_b));
	l.add_reaction(std::move(hopping_reaction_a));
	l.add_reaction(std::move(hopping_reaction_b));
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
