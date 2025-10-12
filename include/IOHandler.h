#ifndef IOHANDLER_H
#define IOHANDLER_H

#include <string>
#include <vector>
#include "highfive/H5File.hpp"
#include <filesystem>

// Forward declarations
class Lattice;
class Reaction;

class IOHandler {
public:
    /// @brief Constructs the handler and creates/opens the HDF5 file.
    /// @param filepath Path to the output file (e.g., "output/run1.h5").
    IOHandler(const std::string& filepath);

    /// @brief Writes simulation parameters and sets up the HDF5 file structure.
    /// This should be called ONCE after the Lattice is fully initialized.
    void initialize_file(const Lattice& lattice);

    /// @brief Appends a single row of time-series data (species counts, reaction counts).
    void write_timeseries_data(int t, const Lattice& lattice);

    /// @brief Saves a full, n-dimensional snapshot of the lattice state.
    void write_lattice_snapshot(int t, const Lattice& lattice);

private:
	static const std::string& create_parent_directories(const std::string& filepath);

    HighFive::File m_file; // The HDF5 file object

    // Cached names for quick lookup
    std::vector<std::string> m_species_names;
    std::vector<std::string> m_reaction_names;

    // Keep track of the current size of our timeseries data
    size_t m_timeseries_row_index = 0;
};

#endif // IOHANDLER_H

