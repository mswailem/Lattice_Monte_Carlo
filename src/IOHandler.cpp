#include "IOHandler.h"
#include <filesystem>
#include "spdlog/spdlog.h"
#include "spdlog/sinks/basic_file_sink.h"
#include "spdlog/sinks/stdout_color_sinks.h"
#include "fmt/core.h"
#include "fmt/ranges.h"

// TODO: For now I am using cxxopts in the main src file to handle command line arguments, but I might also want to implement a way to using a config file?

IOHandler::IOHandler(const std::string &path, const std::string &filename) : 
	m_path(path), m_filename(filename)
{
	m_line = "";
	if (m_path.empty()) {
		// Create a console logger if no path is provided
        m_loggers["console"] = spdlog::stdout_color_mt("console");
		m_loggers["console"]->set_pattern("%v"); // The following line removes that pattern to only log the message itself.
	}
}

IOHandler::~IOHandler() {
	spdlog::drop_all(); // Clean up loggers
}

void IOHandler::print_output(int t, Lattice& lattice, bool print_header, bool reset_after_printing) {
	for (const auto& filetype : m_filetypes) {
		if (filetype == "N") {
			print_N(t, lattice);
		} else if (filetype == "reactions") {
			// Pass the reset flag along to the specific function that needs it.
			print_reactions(t, lattice, reset_after_printing);
		} else if (filetype == "lattice") {
			print_lattice(t, lattice);
		}
	}
}

void IOHandler::set_output_loggers(std::vector<std::string> filetypes) {
	m_filetypes = filetypes;

	if (m_path.empty()) {
		return;
	}

	for (auto &filetype : filetypes) {
		const std::filesystem::path full_path = std::filesystem::path(m_path) / filetype / m_filename;
		std::filesystem::create_directories(full_path.parent_path());
		m_loggers[filetype] = spdlog::basic_logger_mt(filetype, full_path.string());
		m_loggers[filetype]->set_pattern("%v"); // The following line removes that pattern to only log the message itself.
	}
}

void IOHandler::print_lattice(int t, Lattice& lattice) {
    // Determine which logger to use: a specific file or the console fallback.
    std::shared_ptr<spdlog::logger> logger;
    if (m_loggers.count("lattice")) {
        logger = m_loggers["lattice"];
    } else if (m_loggers.count("console")) {
        logger = m_loggers["console"];
    } else {
        return; // No suitable logger found.
    }

	int L = lattice.get_L();
	int d = lattice.get_d();
	int num_sites = static_cast<int>(pow(L, d));
	std::unordered_map<std::string, Species>& species = lattice.get_species();

	// Use a static bool to ensure the header is only printed once per run.
	static bool header_written = false;
	if (!header_written) {
		std::string header = "Time,Species name";
		for (int i = 0; i < num_sites; ++i) {
			header += fmt::format(",{}", i);
		}
		logger->info(header);
		header_written = true;
	}

	// Build and log data rows for each species.
	for (const auto& [name, sp] : species) {
		std::string data_row = fmt::format("{},{}", t, name);
		for (int i = 0; i < num_sites; i++) {
			data_row += fmt::format(",{}", sp.get_n_x(i));
		}
		logger->info(data_row);
	}
}

void IOHandler::print_N(int t, Lattice& lattice) {
    // Determine which logger to use: a specific file or the console fallback.
    std::shared_ptr<spdlog::logger> logger;
    if (m_loggers.count("N")) {
        logger = m_loggers["N"];
    } else if (m_loggers.count("console")) {
        logger = m_loggers["console"];
    } else {
        return; // No suitable logger found.
    }

	// Use a static bool to ensure the header is only printed once per run.
	static bool header_written = false;
	if (!header_written) {
		std::vector<std::string> headers;
		headers.push_back("Time");
		for (const auto& [name, species] : lattice.get_species()) {
			headers.push_back(name);
		}
		// Use fmt::join to create a clean, comma-separated header string.
		logger->info("{}", fmt::join(headers, ","));
		header_written = true;
	}

	// Build the data row string.
	std::string data_row = fmt::format("{},", t);
	for (const auto& [name, species] : lattice.get_species()) {
		data_row += fmt::format("{},", species.get_N());
	}
	data_row.pop_back(); // Remove the trailing comma.

	// Log the complete row.
	logger->info(data_row);
}

void IOHandler::print_reactions(int t, Lattice& lattice, bool reset_after_printing) {
    // Determine which logger to use.
    std::shared_ptr<spdlog::logger> logger;
    if (m_loggers.count("reactions")) {
        logger = m_loggers["reactions"];
    } else if (m_loggers.count("console")) {
        logger = m_loggers["console"];
    } else {
        return; // TODO: Implement error message here.
    }

	std::unordered_map<std::string, Species>& species = lattice.get_species();

	// Use a static bool to ensure the header is only printed once.
	static bool header_written = false;
	if (!header_written) {
		std::vector<std::string> headers;
		headers.push_back("Time");
		for (auto& [name, sp] : species) {
			headers.push_back(name); // Column for particle count
			for (auto& r : sp.get_reactions()) {
				headers.push_back(fmt::format("{} {}", name, r.get_name()));
			}
		}
		logger->info("{}", fmt::join(headers, ","));
		header_written = true;
	}

	std::string data_row = fmt::format("{},", t);
	for (auto& [name, sp] : species) {
		data_row += fmt::format("{},", sp.get_N_prev());
		for (const auto& r : sp.get_reactions()) {
			data_row += fmt::format("{},", r.get_number());
		}
	}
	data_row.pop_back(); // Remove the final trailing comma.

	// Log the formatted row to the selected logger (file or console).
	logger->info(data_row);

	if (reset_after_printing) {
		lattice.reset_reaction_numbers();
	}
}
