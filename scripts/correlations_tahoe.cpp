// Function to parse a .csv file
#include "csv.hpp"
#include <iostream>
#include <vector>
#include <string>
#include <filesystem>
#include <cstdlib>
#include <fstream>
#include <omp.h>
#include <regex>

// TODO: Generalize this so that it can handle multi species

// Function that runs a shell command and returns the output
std::string exec(const char* cmd) {
    std::array<char, 128> buffer;
    std::string result;
    std::unique_ptr<FILE, decltype(&pclose)> pipe(popen(cmd, "r"), pclose);
    if (!pipe) {
        throw std::runtime_error("popen() failed!");
    }
    while (fgets(buffer.data(), buffer.size(), pipe.get()) != nullptr) {
        result += buffer.data();
    }
    return result;
}

// Function to find the correctly installed fuzzy finder
std::pair<std::string, std::string> find_fuzzy_finder() {
    std::string fuzzy_finder, fzf_prompt_option;
    if (system("command -v fzf > /dev/null 2>&1") == 0) {
        fuzzy_finder = "fzf";
        fzf_prompt_option = "--prompt";
    } else {
        fuzzy_finder = "fzy";
        fzf_prompt_option = "--prompt";
    }
    return {fuzzy_finder, fzf_prompt_option};
}

// Function to pick a working directory to start processing files
std::vector<std::string> fuzzy_pick_working_dir(std::string initial_dir) {
    auto [fuzzy_finder, fzf_prompt_option] = find_fuzzy_finder();
    std::vector<std::string> csv_files;
	// Pattern used to decide when a directory is selected
	std::regex pattern("run[0-9]+\\.csv");


    while (true) {
        std::string fuzzy_finder_command = "find " + initial_dir + " -mindepth 1 -maxdepth 1 -type d | " + fuzzy_finder + " " + fzf_prompt_option + " 'Select the working directory: '";
        std::string selected_dir = exec(fuzzy_finder_command.c_str());
        selected_dir = selected_dir.substr(0, selected_dir.size() - 1); // Remove the newline character at the end

        for (const auto &entry : std::filesystem::directory_iterator(selected_dir)) {
            if (std::regex_match(entry.path().filename().string(), pattern)) {
                csv_files.push_back(entry.path());
            }
        }

        if (!csv_files.empty()) {
            return csv_files;
        } else {
            initial_dir = selected_dir;
        }
    }
}

// TODO: Maybe this could be optimized by combining both of these functions into one? and maybe I actually do not want to have the get_n function? maybe I can also avoid using these functions at all and just add every when I call add_vectors functions?

// This function computes n(x)n(y) for all x given a y value 
std::vector<double> get_nn (csv::CSVRow row, int y, int max_L = -1) { 
	max_L = max_L == -1 ? row.size()-2 : max_L; // By default use the whole row, but user can specify max_L for performance
	std::vector<double> nxny(max_L);
	if (row[std::to_string(y)].get<double>() == 0) {
		return nxny;
	}
	for (int i = 0; i < max_L; i++) {
		nxny[i] = row[std::to_string(y)].get<double>()*row[std::to_string(i)].get<double>();
	}
	return nxny;
}

// This function computes n(x) for all x
std::vector<double> get_n (csv::CSVRow row, int max_L = -1) {
	max_L = max_L == -1 ? row.size()-2 : max_L; // By default use the whole row, but user can specify max_L for performance
	std::vector<double> n(max_L);
	for (int i = 0; i < max_L; i++) {
		n[i] = row[std::to_string(i)].get<double>();
	}
	return n;
}

// This function adds two vectors element-wise and stores the result in the first vector
void add_vectors(std::vector<double> &a, const std::vector<double> &b) {
	for (int i = 0; i < a.size(); i++) {
		a[i] += b[i];
	}
}

// This function parses one file to get the total number of timesteps and the total lattice size
void get_max_t_and_L(std::string filename, int &max_t, int &max_L) {
	csv::CSVReader reader(filename);
	int counter = 0;
	for (auto& row : reader) {
		counter++;
	}
	max_t = counter - 1;
	max_L = reader.get_col_names().size() - 2;
}

// Overloaded function to get only max_t, if max_L is provided by the user to save performance
void get_max_t_and_L(std::string filename, int &max_t) {
    csv::CSVReader reader(filename);
    int counter = 0;
    for (auto& row : reader) {
        counter++;
    }
    max_t = counter - 1;
}

// This function processes a file and adds the n and nn values to the vectores
void process_file(std::string filename, int t_spacing, int max_L, std::vector<std::vector<double>> &n, std::vector<std::vector<double>> &nn) {
	csv::CSVReader reader(filename);
	int counter = 0;
	for (auto& row : reader) {
		if (counter % t_spacing == 0) {
			#pragma omp critical 
			{
				add_vectors(n[counter/t_spacing], get_n(row, max_L));
				add_vectors(nn[counter/t_spacing], get_nn(row, 0, max_L));
			}
		}
		counter++;
	}
}

// This computes the correlations and stors them in the nn vector
void compute_correlations(std::vector<std::vector<double>> &n, std::vector<std::vector<double>> &nn, int num_runs) {
	for (int i = 0; i < n.size(); i++) {
		for (int j = 0; j < n[i].size(); j++) {
			/* nn[i][j] = nn[i][j]/num_runs - n[i][j]*n[i][j]/(num_runs*num_runs); */
			double temp1 = nn[i][j]/num_runs;
			double temp2 = n[i][j]/num_runs;
			nn[i][j] = temp1/(temp2*temp2) - 1;
		}
	}
}


int main (int argc, char *argv[]) {
	// Setting up variables
	std::string initial_dir = "../output/";
	std::vector<std::string> csv_files = fuzzy_pick_working_dir(initial_dir);
	int max_t, max_L, t_spacing;

	// Ask user for max_L to enhance performance for large lattices
	// TODO: Make this use a default by leaving it empty
	std::cout << "Please input for how many lattice sites you want to compute the correlations (input -1 for all sites): ";
	std::cin >> max_L;

	// Get the max_t and if needed max_L
	if (max_L == -1) {
		get_max_t_and_L(csv_files[0], max_t, max_L);
	} else {
		get_max_t_and_L(csv_files[0], max_t);
	}

	// Get the time spacing
	std::cout << "Please input the time spacing: ";
	std::cin >> t_spacing;

	// Set up the vectors
	std::vector<std::vector<double>> n(max_t/t_spacing + 1);
	std::vector<std::vector<double>> nn(max_t/t_spacing + 1);
	for (int i = 0; i < n.size(); i++) {
		n[i].resize(max_L);
		nn[i].resize(max_L);
	}

	// Set up the progress bar
	int progress = 0;
	std::cout << "[0%]";

	// Set the number of threads to use in the parallel region
	omp_set_num_threads(4);

	// Process the files with OpenMP
	#pragma omp parallel for
	for (int i = 0; i < csv_files.size(); i++) {
		process_file(csv_files[i], t_spacing, max_L, n, nn);

		// Update the progress bar
		#pragma omp critical
		{
			progress++;
			std::cout << "\r[" << (progress * 100 / csv_files.size()) << "%]";
			std::cout.flush();
		}
	}

	// Compute the correlations
	compute_correlations(n, nn, csv_files.size());

	// Write the correlations to a file
	std::ofstream out_file("../correlations.csv");
	auto writer = csv::make_csv_writer(out_file);

	std::vector<std::string> headers(n.size());
	for (int i = 0; i < n.size(); i++) {
		headers[i] = std::to_string(i);
	}
	writer << headers;

	// Write the data
	for (int i = 0; i < n[0].size(); i++) {
		std::vector<std::string> row(n.size());  // Time
		for (int j = 0; j < n.size(); j++) {
			row[j] = std::to_string(nn[j][i]);  // Correlation
		}
		writer << row;
	}
	return 0;
}
