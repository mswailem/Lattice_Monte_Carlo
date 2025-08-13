#!/bin/bash

# Use fzf as default, but if it doesn't exist, fallback to fzy
fuzzy_select() {
    if command -v fzf >/dev/null 2>&1; then
        printf "%s\n" "${@}" | fzf
    else
        printf "%s\n" "${@}" | fzy
    fi
}

echo "Enter number of runs: "
read runs

if ! [[ $runs =~ ^[0-9]+$ ]]
then
    echo "Invalid input"
    exit 1
fi

# Define programs available
program_options=("coagulation")

# Use fzy to select output type
echo "Please choose program to run:"
selected_program=$(fuzzy_select "${program_options[@]}")
echo "You chose to run the program: $selected_program"

# This is the path to the parameter file
param_path=""
param_file=""

# Loop until a file is selected
while true; do
    # List contents of current directory
    items=($(ls -p "params/$param_path"))

    # Use fzy to select an item
    echo "Please choose a directory or parameter file:"
	selected_item=$(fuzzy_select "${items[@]}")

    # Check if the selection is empty
    if [ -z "$selected_item" ]; then
        echo "No item selected. Exiting."
        exit 1
    fi

    # If a file is selected, break the loop
	echo "params/$param_path$selected_item"
    if [[ -f "params/$param_path$selected_item" ]]; then
		param_file=$selected_item
        break
    fi

    # Append selected item to param_path
    param_path+="$selected_item"
done

# Function that writes the main.sh file that will be used to submit to slurm
write_file () {
    >main.cmd
    echo "Executable = ../build/"$selected_program >> main.cmd
    echo "universe = Vanilla" >> main.cmd
	# Define the directory
	output_dir="../output/$param_path"$(echo $param_file | sed 's/.txt//' | sed 's/.dat//')/$(echo $@ | sed -e 's/ /_/g')
    mkdir -p $output_dir/logs

	# Find the highest numbered run file
	last_run=$(find "$output_dir/logs" -type f -name 'run*.log' | sed -e 's/^.*run\([0-9]*\).log$/\1/' | sort -n | tail -n 1)

	# If no files were found, start with 0
	if [ -z "$last_run" ]; then
		last_run=0
	fi

	# Calculate the start and end for the new run files
	start=$((last_run + 1))
	end=$((last_run + runs))
	echo "my_index = \$(Process) + $start" >> main.cmd
	echo "arguments = $@ $output_dir \$INT(my_index)" >> main.cmd
	echo "output = $output_dir/logs/run\$INT(my_index).log" >> main.cmd
    echo "Requirements = (OpSys == \"LINUX\") && ((OpSysAndVer == \"LINUX0\" || OpSysAndVer == \"CentOS8\"))" >> main.cmd
    echo "notification = error" >> main.cmd
    echo "queue $runs" >> main.cmd
    echo "" >> main.cmd

	# Submit the job with the new array range
	condor_submit main.cmd
}

while IFS= read -r line; do
    write_file $line
done < "params/$param_path/$param_file"
