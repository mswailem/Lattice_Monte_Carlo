#include "Lattice.h"
#include "IOHandler.h"
#include "Reaction.h"
#include "cxxopts.hpp"

bool file_provided = false;

int main (int argc, char *argv[]) {
	cxxopts::Options options("Coagulation", "Runs the coagulation model on a lattice.");
	options.add_options()
		("debug", "Enable debug output", cxxopts::value<bool>()->default_value("false"))
		("d", "Dimension of the lattice", cxxopts::value<int>()->default_value("1"))
		("L", "Size of the lattice", cxxopts::value<int>()->default_value("100"))
		("n0", "Initial number of particles", cxxopts::value<int>()->default_value("100"))
		("t_max", "Maximum number of time steps", cxxopts::value<int>()->default_value("1000"))
		("lambda", "Coagulation rate constant", cxxopts::value<double>()->default_value("1.0"))
		// ("out_path", "Output path for results", cxxopts::value<std::string>()->default_value("../output/coag_test.h5"))
		("out_path", "Output path for results", cxxopts::value<std::string>()->default_value("/output.h5")) // Testing this for web deployment for now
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

	Lattice l(u_args["d"].as<int>(), u_args["L"].as<int>(), 1, 1);
	auto s = std::make_unique<Species>("A", true, u_args["n0"].as<int>());
	Species* s_ptr = s.get();
	std::vector<ReactionComponent> coag_reactants = {{s_ptr, 1, ComponentLocality::ON_SITE}, {s_ptr, 1, ComponentLocality::NEIGHBORING}};
	std::vector<ReactionComponent> coag_products = {{s_ptr, 1, ComponentLocality::ON_SITE}};
	std::vector<ReactionComponent> hopping_reactants = {{s_ptr, 1, ComponentLocality::ON_SITE}};
	std::vector<ReactionComponent> hopping_products = {{s_ptr, 1, ComponentLocality::NEIGHBORING}};
	auto coag = std::make_unique<Reaction>("Coagulation", coag_reactants, coag_products, u_args["lambda"].as<double>());
	auto hopping_reaction = std::make_unique<Reaction>("Hopping", hopping_reactants, hopping_products, 1.0);

	l.add_species(std::move(s));
	l.add_reaction(std::move(coag));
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
