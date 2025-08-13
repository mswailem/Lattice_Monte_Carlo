#include "IOHandler.h"
#include <filesystem>

// TODO: For now I am using cxxopts in the main src file to handle command line arguments, but I might also want to implement a way to using a config file?

// TODO: Add another function to intialize the headers of the files, so that I do not have to check if t=0 to print the header

IOHandler::IOHandler(const std::string &path, const std::string &filename) : 
	m_path(path), m_filename(filename)
{
	m_line = "";
	if (m_path.empty()) {
		m_output_to_terminal = true;
	} else {
		create_path();
	}
}

IOHandler::~IOHandler() {
}


void IOHandler::create_path() {
	// First check if path exists, and if it doesn't, the create it
    std::filesystem::path fs_path(m_path);
    if (!std::filesystem::exists(fs_path)) {
        std::filesystem::create_directories(fs_path);
    }
}

void IOHandler::set_out(std::ostream*& out, bool clear_file, std::string filetype) {
	if (m_output_to_terminal) {
		out = &std::cout;
		return;
	}

	std::filesystem::path full_path = std::filesystem::path(m_path) / filetype / m_filename;

	// Determine the file opening mode just once
	const auto mode = clear_file ? std::ios::trunc : std::ios::app;

	// Open the file and assign the stream pointer
	m_files[filetype].open(full_path, mode);
	out = &m_files[filetype];
}

void IOHandler::print_output(int t, Lattice& lattice, bool print_header, bool reset_after_printing) {
	for (auto &[filetype, _] : m_files) {
		if (filetype == "lattice") {
			print_lattice(t, lattice, print_header);
		} else if (filetype == "N") {
			print_N(t, lattice, print_header);
		} else if (filetype == "reactions") {
			print_reactions(t, lattice, print_header, reset_after_printing);
		} else {
			throw std::invalid_argument("Invalid filetype provided");
		}
	}
}

void IOHandler::set_output_files(std::vector<std::string> filetypes) {
	for (auto &filetype : filetypes) {
		// Handle situation where m_path is empty (assuming output is to terminal)
        if (m_path.empty()) {
            m_files[filetype] = std::ofstream(); // Throwaway ofstream
            continue;
        }

		// Check if path exists for subdirectories, and if it doesn't, create it
		const std::filesystem::path full_path = std::filesystem::path(m_path) / filetype / m_filename;
		std::filesystem::create_directories(full_path.parent_path());
		m_files[filetype] = std::ofstream(full_path);
		m_files[filetype].close();
	}
}

void IOHandler::print_lattice(int t, Lattice& lattice, bool print_header) {
	std::ostream* out;
	std::string filetype = "lattice";

	int L = lattice.get_L();
	int d = lattice.get_d();
	std::unordered_map<std::string, Species>& species = lattice.get_species();
	// Create header
	if (print_header) {
		set_out(out, true, filetype);
		m_line += "Time,";
		m_line += "Species name,";
		for (int i = 0; i < pow(L, d); i++) {
			m_line += std::to_string(i) + ",";
		}
		m_line.pop_back(); // Remove the last comma
		*out << m_line << std::endl;
		m_line = "";
	} else {
		set_out(out, false, filetype);
	}
	for (auto &[name, sp] : species) {
		m_line += std::to_string(t) + "," + name + ",";
		for (int i = 0; i < pow(L, d); i++) {
			m_line += std::to_string(sp.get_n_x(i)) + ",";
		}
		m_line.pop_back(); // Remove the last comma
		*out << m_line << std::endl;
		m_line = "";
	}
	if (!m_output_to_terminal) {
		m_files[filetype].close();
	}
}

void IOHandler::print_N(int t, Lattice& lattice, bool print_header) {
	std::ostream* out;
	std::string filetype = "N";

	std::unordered_map<std::string, Species>& species = lattice.get_species();

	if (print_header) {
		set_out(out, true, filetype);
		m_line += "Time,";
		for (auto &[name, sp] : species) {
			m_line += name + ",";
		}
		m_line.pop_back(); // Remove the last comma
		*out << m_line << std::endl;
		m_line = "";
	} else {
		set_out(out, false, filetype);
	}

	*out << t << ",";
	for (auto &[name, sp] : species) {
		m_line += std::to_string(sp.get_N()) + ",";
	}
	m_line.pop_back(); // Remove the last comma
	*out << m_line << std::endl;
	m_line = "";
	
	if (!m_output_to_terminal) {
		m_files[filetype].close();
	}
}


void IOHandler::print_reactions(int t, Lattice& lattice, bool print_header, bool reset_after_printing) {
	std::ostream* out;
	std::unordered_map<std::string, Species>& species = lattice.get_species();
	bool printed_N = false;
	std::string filetype = "reactions";

	if (print_header) {
		set_out(out, true, filetype);
		*out << "Time,";
		for (auto &[name, sp] : species) {
			if (!printed_N) {
				m_line += name + ",";
				printed_N = true;
			}
			for (auto &r : sp.get_reactions()) {
				m_line += name + " " + r.get_name() + ",";
			}
			printed_N = false;
		}
		m_line.pop_back(); // Remove the last comma
		*out << m_line << std::endl;
		m_line = "";
	} else {
		set_out(out, false, filetype);
	}

	*out << t << ",";
	for (auto &[name, sp] : species) {
		if (!printed_N) {
			m_line += std::to_string(sp.get_N_prev()) + ",";
			printed_N = true;
		}
		for (auto &r : sp.get_reactions()) {
			m_line += std::to_string(r.get_number()) + ",";
		}
		printed_N = false;
	}
	m_line.pop_back(); // Remove the last comma
	*out << m_line << std::endl;
	m_line = "";
	
	if (!m_output_to_terminal) {
		m_files[filetype].close();
	}
	if (reset_after_printing) {
		lattice.reset_reaction_numbers();
	}
}
