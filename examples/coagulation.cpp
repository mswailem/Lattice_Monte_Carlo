#include "Lattice.h"
#include "reactions.h"
#include "IOHandler.h"
#include "cxxopts.hpp"

bool file_provided = false;

int main (int argc, char *argv[]) {
	cxxopts::Options options("Coagulation", "Runs the coagulation model on a lattice.");
	options.add_options()
		("d", "Dimension of the lattice", cxxopts::value<int>()->default_value("1"))
		("L", "Size of the lattice", cxxopts::value<int>()->default_value("100"))
		("n0", "Initial number of particles", cxxopts::value<int>()->default_value("100"))
		("t_max", "Maximum number of time steps", cxxopts::value<int>()->default_value("1000"))
		("lambda", "Coagulation rate constant", cxxopts::value<double>()->default_value("1.0"))
		("out_path", "Output path for results", cxxopts::value<std::string>()->default_value(""))
		("h,help", "Print usage");
	auto u_args = options.parse(argc, argv);
	if (u_args.count("help")) {
		std::cout << options.help() << std::endl;
		return 0;
	}

	std::string out_path = u_args["out_path"].as<std::string>();
	IOHandler io(out_path, "run.csv");
	if (!out_path.empty()) {
		file_provided = true;
		/* io.set_output_files({"lattice", "reactions"}); */
		io.set_output_loggers({"N"});
	} else {
		io.set_output_loggers({"reactions"});
	}
	Lattice l(u_args["d"].as<int>(), u_args["L"].as<int>(), 1, 1);
	Species s(true, u_args["n0"].as<int>());
	s.add_reaction(Reaction("Coagulation", coagulation_condition, coagulation_reaction, u_args["lambda"].as<double>()));
	s.add_reaction(Reaction("Hopping", site_restriction, hopping_reaction, 1));
	l.add_species("A", s);
	l.Initialize();
	io.print_output(0, l, true, true);
	for (int t = 0; t < u_args["t_max"].as<int>(); t++) {
		l.update_lattice();
		io.print_output(t, l, false, true);
	}
	return 0;
}
