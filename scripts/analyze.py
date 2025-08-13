# TODO: Implement computation of correlation functions
# TODO: Remove the average_N function, since I will also include the particle number in the reaction file

import pandas as pd
import glob
import subprocess
from tqdm import tqdm
from prompt_toolkit import prompt
from prompt_toolkit.completion import PathCompleter


def find_fuzzy_finder():
    fzf_available = subprocess.call("command -v fzf", shell=True, stdout=subprocess.DEVNULL, stderr=subprocess.STDOUT) == 0
    fzf_prompt_option = ""

    # Use fzy if fzf is not available
    fuzzy_finder = "fzf" if fzf_available else "fzy"
    if fzf_available:
        fzf_prompt_option = "-prompt"
    else:
        fzf_prompt_option = "--prompt"
    return fuzzy_finder, fzf_prompt_option

# Let the usre fuzzy pick the working directory for the processing of the csv files
def fuzzy_pick_working_dir(initial_dir):
    fuzzy_finder, fzf_prompt_option = find_fuzzy_finder()

    while True:
        # Run the fuzzy finder command
        fuzzy_finder_command = f"find {initial_dir} -mindepth 1 -maxdepth 1 -type d | {fuzzy_finder} {fzf_prompt_option} 'Select the working directory: '"
        selected_dir = subprocess.check_output(fuzzy_finder_command, shell=True).decode().strip()

        # Get a list of all csv files in the selected directory
        csv_files = glob.glob(f'{selected_dir}/run*.csv')

        # If csv files are found, break the loop
        if csv_files:
            return csv_files
        else:
            initial_dir = selected_dir

def fuzzy_pick_analysis_type(analysis_types):
    fuzzy_finder, fzf_prompt_option = find_fuzzy_finder()
    fuzzy_finder_options = "\n".join(analysis_types.keys())
    analysis_type = subprocess.check_output(f"echo '{fuzzy_finder_options}' | {fuzzy_finder} {fzf_prompt_option} 'Select the analysis type: '", shell=True).decode().strip()

    return analysis_type

# Average reactions
def average(csv_files):
    # Create an empty DataFrame to store the averages
    out_df = pd.DataFrame()

    # Loop over the csv files
    for csv_file in tqdm(csv_files, desc="Processing csv files"):
        # Read the csv file into a DataFrame
        df = pd.read_csv(csv_file)

        # Next, divide the number of reactions column, by the number of particles of that species column
        # Identify the species columns (single capital letters)
        species_columns = [col for col in df.columns if len(col) == 1 and col.isupper()]
        reaction_columns = [col for col in df.columns if any(col.startswith(species) and col != species for species in species_columns)]

        # Divide each {Species name} {Reaction name} column by the corresponding {Species name} column
        for reaction_col in reaction_columns:
            species_col = next(species for species in species_columns if reaction_col.startswith(species))
            df[reaction_col] = df[reaction_col] / df[species_col]

        # Compute the squared of each column to get correlations/errors
        for col in df.columns:
            if col != 'Time':
                df[f'{col} squared'] = df[col]**2

        # Append the DataFrame to the average DataFrame
        out_df = pd.concat([out_df, df], ignore_index=True)

    # Group by 'Time' and calculate the mean
    out_df = out_df.groupby('Time').mean().reset_index()

    return out_df

def main():

    # Let the user choose the analysis type
    analysis_type = fuzzy_pick_analysis_type(analysis_types)

    csv_files = fuzzy_pick_working_dir("./output/")

    average_df = analysis_types[analysis_type](csv_files)

    # Let the user choose the output filename:
    output_filename = prompt("Enter the output filename: ", completer=PathCompleter())

    # Write the result to a csv file without the index
    average_df.to_csv(output_filename, index=False)

# Analysis types that the user can choose from
analysis_types = {
    'average': average,
    # TODO: Implement more things here?
}

if __name__ == "__main__":
    main()
