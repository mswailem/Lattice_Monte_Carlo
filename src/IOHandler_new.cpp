#include "IOHandler_new.h"
#include "Lattice.h"
#include "Reaction.h"
#include <fmt/core.h>   // For the core fmt::format function

namespace fs = std::filesystem;

const std::string& IOHandler::create_parent_directories(const std::string& filepath) {
    // Convert the string path to a filesystem path object
    fs::path path_obj(filepath);

    // Check if the path has a parent directory
    if (path_obj.has_parent_path()) {
        fs::path parent_dir = path_obj.parent_path();

        // Create the directory and any necessary intermediate directories.
        // This function does nothing if the directory already exists.
        fs::create_directories(parent_dir);
    }
    // Return the original path to be passed to the next constructor
    return filepath;
}

IOHandler::IOHandler(const std::string& filepath)
    : m_file(create_parent_directories(filepath), // This now runs first!
             HighFive::File::ReadWrite | HighFive::File::Create | HighFive::File::Truncate) {
    // The constructor body can remain empty or contain other logic
}

void IOHandler::initialize_file(const Lattice& lattice) {
    // --- Store Parameters and Metadata ---
    auto params_group = m_file.createGroup("parameters");
    params_group.createAttribute("dimension", lattice.get_d());
    params_group.createAttribute("linear_size", lattice.get_L());
    params_group.createAttribute("site_capacity", lattice.get_K());

    // --- Create a dedicated group for each reaction ---
    auto reactions_group = m_file.createGroup("reactions");

    // CORRECTED: Create properties for 1D extendable datasets
    HighFive::DataSetCreateProps props_1d;
    props_1d.add(HighFive::Chunking(std::vector<hsize_t>{128}));

    for (const auto& r_ptr : lattice.get_reactions_view()) {
        m_reaction_names.push_back(r_ptr->get_name());
        auto reaction_group = reactions_group.createGroup(r_ptr->get_name());
        reaction_group.createAttribute("rate", r_ptr->get_propensity());

        // Create an extendable dataset for this specific reaction's counts (1D).
        reaction_group.createDataSet<int>("counts", HighFive::DataSpace({0}, {HighFive::DataSpace::UNLIMITED}), props_1d);
    }

    // --- Prepare Datasets for Timeseries Data ---
    auto ts_group = m_file.createGroup("timeseries");

    for (const auto& s_ptr : lattice.get_species_view()) {
        m_species_names.push_back(s_ptr->get_name());
    }

    // Use the 1D properties for the 1D 'time' dataset.
    ts_group.createDataSet<int>("time", HighFive::DataSpace({0}, {HighFive::DataSpace::UNLIMITED}), props_1d);

    // CORRECTED: Create new properties specifically for the 2D 'population' dataset
    HighFive::DataSetCreateProps props_2d;
    // The chunk shape must be 2D, e.g., {128 rows, all columns}
    props_2d.add(HighFive::Chunking(std::vector<hsize_t>{128, m_species_names.size()}));

    // Use the new 2D properties when creating the 2D 'population' dataset.
    ts_group.createDataSet<int>("population", HighFive::DataSpace({0, m_species_names.size()}, {HighFive::DataSpace::UNLIMITED, m_species_names.size()}), props_2d);

    // Store the column names as an attribute on the population dataset.
    ts_group.getDataSet("population").createAttribute("names", m_species_names);

    // --- Prepare Group for Lattice Snapshots ---
    m_file.createGroup("snapshots");
}

void IOHandler::write_timeseries_data(int t, const Lattice& lattice) {
    // --- Extend and Write Time and Population Data ---
    auto time_ds = m_file.getDataSet("/timeseries/time");
    auto species_ds = m_file.getDataSet("/timeseries/population");

    m_timeseries_row_index++; // Increment the shared row index
    time_ds.resize({m_timeseries_row_index});
    species_ds.resize({m_timeseries_row_index, m_species_names.size()});

    // This is your original 1D vector
    std::vector<int> species_counts;
    species_counts.reserve(m_species_names.size());
    for (const auto& s_ptr : lattice.get_species_view()) {
        species_counts.push_back(s_ptr->get_N());
    }

    // Write time data (this is usually fine as it's a scalar-to-1D-selection)
    time_ds.select({m_timeseries_row_index - 1}, {1}).write(t);

    // --- CORRECTED SECTION ---
    // 1. Wrap the 1D vector in another vector to make it 2D with a shape of {1, N}
    std::vector<std::vector<int>> data_to_write = {species_counts};

    // 2. Write the new 2D buffer to the 2D selection. The dimensions now match!
    species_ds.select({m_timeseries_row_index - 1, 0}, {1, m_species_names.size()}).write(data_to_write);
    // --- END CORRECTION ---


    // --- Extend and Write Reaction Count Data ---
    for (const auto& r_ptr : lattice.get_reactions_view()) {
        std::string dset_path = fmt::format("/reactions/{}/counts", r_ptr->get_name());
        auto reaction_ds = m_file.getDataSet(dset_path);
        
        reaction_ds.resize({m_timeseries_row_index});
        reaction_ds.select({m_timeseries_row_index - 1}, {1}).write(r_ptr->get_number());
    }

    m_file.flush();
}

// write_lattice_snapshot remains unchanged
void IOHandler::write_lattice_snapshot(int t, const Lattice& lattice) {
    // Create a new group for this specific timestep, e.g., "/snapshots/t_100"
    auto snapshot_group = m_file.createGroup(fmt::format("/snapshots/t_{}", t));

    // Define the dimensions of the lattice (e.g., {100, 100} for a 2D 100x100 lattice)
    std::vector<size_t> dims;
    for (int i = 0; i < lattice.get_d(); ++i) {
        dims.push_back(static_cast<size_t>(lattice.get_L()));
    }
    // If lattice is 0D, dims would be empty. Make it a single value.
    if (dims.empty()) {
        dims.push_back(1);
    }

    // For each species, write its n_x vector as a dataset, correctly shaped.
    for (const auto& s_ptr : lattice.get_species_view()) {
        auto dataset = snapshot_group.createDataSet<int>(s_ptr->get_name(), HighFive::DataSpace(dims));
        // HighFive can write directly from the vector's data pointer.
        dataset.write_raw(s_ptr->get_n_x_view().data());
    }

    m_file.flush();
}


