#ifndef IOHANDLER_H
#define IOHANDLER_H

#include <iostream>
#include <string>
#include <fstream>
#include "Lattice.h"
#include <memory>

// TODO: Add more outpout methods, like outputting propensities, correlations, movies
// TODO: Implement it so that each species gets its own output file
// TODO: Comment this code nicely


// Forward declaration for spdlog logger
namespace spdlog {
    class logger;
}

class IOHandler {
	
	public:
		IOHandler(const std::string &path, const std::string &filename = "");
		~IOHandler();
		void set_output_loggers(std::vector<std::string> filetypes);
		void print_output(int t, Lattice& lattice, bool print_header = false, bool reset_after_printing = true);

	private:
		// Private members
		std::string m_path;
		std::string m_line = "";
		std::string m_filename;
		std::vector<std::string> m_filetypes;
		std::unordered_map<std::string, std::ofstream> m_files;
		std::unordered_map<std::string, std::shared_ptr<spdlog::logger>> m_loggers;

		// Private methods
		void print_lattice(int t, Lattice& lattice);
		void print_N(int t, Lattice& lattice);
		void print_reactions(int t, Lattice& lattice, bool reset_after_printing = true);
		void print_usage();

	public:
};

#endif // !IOHANDLER_H
