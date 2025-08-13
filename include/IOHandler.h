#ifndef IOHANDLER_H
#define IOHANDLER_H

#include <iostream>
#include <string>
#include <fstream>
#include "Lattice.h"
#include <any>
#include <type_traits>

// TODO: Add more outpout methods, like outputting propensities, correlations, movies
// TODO: Implement it so that each species gets its own output file
// TODO: Comment this code nicely


// Base Parameter struct, this is used to define a vector of parameters without specifying the typename

class IOHandler {
	
	public:
		IOHandler(const std::string &path, const std::string &filename = "");
		~IOHandler();
		void set_output_files(std::vector<std::string> filetypes);
		void print_output(int t, Lattice& lattice, bool print_header = false, bool reset_after_printing = true);

	private:
		// Private members
		std::string m_path;
		std::string m_line = "";
		std::string m_filename;
		std::unordered_map<std::string, std::ofstream> m_files;
		bool m_output_to_terminal;

		// Private methods
		void create_path();
		void set_out(std::ostream*& out, bool clear_file, std::string filetype = "");
		void print_lattice(int t, Lattice& lattice, bool print_header = false);
		void print_N(int t, Lattice& lattice, bool print_header = false);
		void print_reactions(int t, Lattice& lattice, bool print_header = false, bool reset_after_printing = true);
		void print_usage();

	public:
};

#endif // !IOHANDLER_H
