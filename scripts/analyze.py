import argparse
import h5py
import numpy as np
import matplotlib.pyplot as plt
import matplotlib.animation as animation
import questionary
from rich.console import Console
from rich.table import Table

# TODO: Implement phase portrait plotting by selecting which two species or three species to plot.
# Also need to implement a method to output the reaction scheme (names + rates)

# Initialize rich console for beautiful printing
console = Console()

# --- View lattice parameters ---
def view_parameters(h5file):
    """
    Function to view the parameter data contained in the file
    """
    if 'parameters' not in h5file:
        console.print("[bold red]Error: 'parameters' group not found in the file.[/bold red]")
        return
    params_group = h5file['parameters']
    table = Table(title="[bold cyan]Simulation Parameters[/bold cyan]", show_header=True, header_style="bold magenta")
    table.add_column("Parameter", style="dim", width=20)
    table.add_column("Value")
    if not params_group.attrs:
        console.print("[yellow]No parameters found as attributes.[/yellow]")
        return
    for key, value in params_group.attrs.items():
        table.add_row(key, str(value))
    console.print(table)

def handle_plotting(h5file):
    """
    Function to handle plotting
    """
    if 'timeseries/populations' not in h5file or 'timeseries/time' not in h5file:
        console.print("[bold red]Error: Required timeseries data not found.[/bold red]")
        return
    plot_choice = questionary.select(
        "Select a plotting style:",
        choices=["Plot all species on one graph", "Plot all species on separate subplots", "Plot a single selected species", "Plot phase portrait", "Back"]
    ).ask()
    if plot_choice == "Plot all species on one graph":
        plot_all_single_figure(h5file)
    elif plot_choice == "Plot all species on separate subplots":
        plot_all_subplots(h5file)
    elif plot_choice == "Plot a single selected species":
        plot_single_species(h5file)
    elif plot_choice == "Plot phase portrait":
        plot_phase_portrait(h5file)
    elif plot_choice == "Back" or plot_choice is None:
        return

def plot_single_species(h5file):
    populations_group = h5file['timeseries/populations']
    species_list = list(populations_group.keys())
    if not species_list: return
    species_to_plot = questionary.select("Which species would you like to plot?", choices=species_list).ask()
    if species_to_plot is None: return
    time = h5file['timeseries/time'][:]
    population_data = populations_group[species_to_plot][:]
    plt.figure(figsize=(10, 6))
    plt.plot(time, population_data, label=species_to_plot)
    plt.title(f"Population of {species_to_plot}"); plt.xlabel("Time"); plt.ylabel("Population")
    plt.legend(); plt.grid(True); plt.show()

def plot_all_single_figure(h5file):
    """
    Plots all species
    """
    time = h5file['timeseries/time'][:]
    populations_group = h5file['timeseries/populations']
    plt.figure(figsize=(10, 6))
    for species_name in populations_group.keys():
        plt.plot(time, populations_group[species_name][:], label=species_name)
    plt.title("Population Timeseries"); plt.xlabel("Time"); plt.ylabel("Population")
    plt.legend(); plt.grid(True); plt.show()

def plot_all_subplots(h5file):
    time = h5file['timeseries/time'][:]
    populations_group = h5file['timeseries/populations']
    species_list = list(populations_group.keys())
    if not species_list: return
    num_species = len(species_list)
    fig, axes = plt.subplots(num_species, 1, figsize=(10, 2 * num_species), sharex=True)
    if num_species == 1: axes = [axes]
    fig.suptitle("Population Dynamics (Subplots)", fontsize=16)
    for i, species_name in enumerate(species_list):
        axes[i].plot(time, populations_group[species_name][:], label=species_name)
        axes[i].set_ylabel("Population"); axes[i].set_title(species_name); axes[i].grid(True)
    axes[-1].set_xlabel("Time")
    plt.tight_layout(rect=[0, 0.03, 1, 0.95]); plt.show()

def plot_phase_portrait(h5file):
    # TODO: Still need to implement this
    console.print("[cyan] Not implemented yet [/cyan]")
    return

# --- Lattice visualtization functions ---

def animate_1d_line(h5file, snapshot_times, species_to_plot):
    """
    Creates an animation by plotting the population as a function of space
    """
    fig, ax = plt.subplots(figsize=(10, 6))
    lattice_size = len(h5file[f'snapshots/t_0/{species_to_plot}'][:])
    x_axis = np.arange(lattice_size)
    
    max_pop = 0
    for t_key in snapshot_times:
        max_pop = max(max_pop, np.max(h5file[f'snapshots/{t_key}/{species_to_plot}'][:]))

    ax.set_xlim(0, lattice_size - 1)
    ax.set_ylim(0, max_pop * 1.1)
    ax.set_xlabel("Lattice Site (x)")
    ax.set_ylabel("Number of Individuals")
    
    line, = ax.plot([], [], lw=2)

    def init():
        line.set_data([], [])
        return (line,)

    def update(frame):
        time_key = snapshot_times[frame]
        data = h5file[f'snapshots/{time_key}/{species_to_plot}'][:]
        line.set_data(x_axis, data)
        ax.set_title(f"Lattice Snapshot for '{species_to_plot}' at Time = {time_key.split('_')[1]}")
        return (line,)

    ani = animation.FuncAnimation(fig, update, frames=len(snapshot_times),
                                  init_func=init, blit=False, interval=100, repeat=True)
    plt.show()

def animate_1d_line_all(h5file, snapshot_times, species_list):
    """
    Creates an animation by plotting the population of all species
    on a single plot as a function of space.
    """
    fig, ax = plt.subplots(figsize=(10, 6))
    
    lattice_size = h5file['parameters'].attrs['linear_size']
    x_axis = np.arange(lattice_size)

    if len(species_list) > 3:
        console.print('[yellow]This plot is designed for up to three species with the current color scheme.[/yellow]')
        return

    # Define the color scheme
    colors = ['blue', 'red', 'green']

    max_pop = 0
    for t_key in snapshot_times:
        for species in species_list:
            max_pop = max(max_pop, np.max(h5file[f'snapshots/{t_key}/{species}'][:]))

    ax.set_xlim(0, lattice_size - 1)
    ax.set_ylim(0, max_pop * 1.1 if max_pop > 0 else 1)
    ax.set_xlabel("Lattice Site (x)")
    ax.set_ylabel("Number of Individuals")
    
    lines = []
    for i, species_name in enumerate(species_list):
        line, = ax.plot([], [], lw=2, color=colors[i], label=species_name)
        lines.append(line)
    
    ax.legend()

    def update(frame):
        time_key = snapshot_times[frame]
        
        for i, species_name in enumerate(species_list):
            data = h5file[f'snapshots/{time_key}/{species_name}'][:]
            lines[i].set_data(x_axis, data)
            
        ax.set_title(f"Lattice Snapshot at Time = {time_key.split('_')[1]}")

    # Since blit=False, we don't need init_func or to return artists from update
    ani = animation.FuncAnimation(fig, update, frames=len(snapshot_times),
                                  blit=False, interval=100, repeat=True)
    plt.show()

def animate_color(h5file, snapshot_times, species_list, dimension):
    """
    Creates an animation of the lattice where each species gets a color
    """
    fig, ax = plt.subplots(figsize=(10, 8))
    lattice_size = h5file['parameters'].attrs['linear_size']
    # lattice_size = len(h5file[f'snapshots/t_0/{species_list[0]}'][:])

    if len(species_list) > 3:
        console.print('[yellow]This cannot work for more than three species yet[/yellow]')
        return

    color_map = np.array([[0, 0, 1], [1, 0, 0], [0, 1, 0]])[:len(species_list)]

    if dimension == 1:
        strip_height = max(100, lattice_size // 10) # Some height for visibility, adjust as needed
        image_data = np.zeros((strip_height, lattice_size, 3))
    else: # dimension == 2
        image_data = np.zeros((lattice_size, lattice_size, 3))
        
    # im = ax.imshow(image_data, interpolation='nearest')
    im = ax.imshow(image_data)
    ax.set_xticks([]); ax.set_yticks([])

    title = ax.set_title("Initializing animation...")

    epsilon = 1e-8 # Zero cutoff

    def update(frame):
        time_key = snapshot_times[frame]
        
        species_data = np.stack([h5file[f'snapshots/{time_key}/{s}'][:] for s in species_list], axis=-1)
        species_data = np.where(species_data < epsilon, 0, species_data)
        total_pop = np.sum(species_data, axis=-1, keepdims=True)
        total_pop = np.where(total_pop < epsilon, 0, total_pop)
        normalized_pop = np.divide(species_data, total_pop, where=total_pop != 0)
        normalized_pop = np.where(total_pop == 0, 0, normalized_pop) # This fixes NaNs and ensures the image is accurate
        
        colored_lattice = normalized_pop @ color_map
        
        if dimension == 1:
            im.set_data(np.broadcast_to(colored_lattice, (strip_height, lattice_size, 3)))
        else:
            im.set_data(colored_lattice)

        title.set_text(f"Lattice Color Snapshot at Time = {time_key.split('_')[1]}")

    ani = animation.FuncAnimation(fig, update, frames=len(snapshot_times),
                                  blit=False, interval=100, repeat=True)
    plt.show()

def plot_1d_space_time_image(h5file, snapshot_times, species_list):
    """
    plot_1d_space_time_image
    Creates a single image where 1D lattice sites are horizontal, and time is vertical,
    using a color scheme for species populations.
    """
    if not species_list or len(species_list) > 3:
        console.print("[bold red]Error: Color heatmap over time requires 1-3 species.[/bold red]")
        return

    lattice_size = len(h5file[f'snapshots/t_0/{species_list[0]}'][:])
    num_snapshots = len(snapshot_times)
    
    # Define the color mapping: Species 1->Blue, 2->Red, 3->Green
    color_map = np.array([[0, 0, 1], [1, 0, 0], [0, 1, 0]])[:len(species_list)]

    # Prepare a 3D array to store the full space-time color data: (Time, Space, ColorChannels)
    full_color_data = np.zeros((num_snapshots, lattice_size, 3))

    console.print("[green]Generating 1D space-time ...[/green]")

    epsilon = 1e-8 # Zero cutoff

    for i, time_key in enumerate(snapshot_times):

        species_data = np.stack([h5file[f'snapshots/{time_key}/{s}'][:] for s in species_list], axis=-1)
        species_data = np.where(species_data < epsilon, 0, species_data)
        total_pop = np.sum(species_data, axis=-1, keepdims=True)
        total_pop = np.where(total_pop < epsilon, 0, total_pop)
        normalized_pop = np.divide(species_data, total_pop, where=total_pop != 0)
        normalized_pop = np.where(total_pop == 0, 0, normalized_pop) # This fixes NaNs and ensures the image is accurate
        
        # Apply color map
        full_color_data[i, :, :] = normalized_pop @ color_map
    
    fig, ax = plt.subplots(figsize=(10, 8))
    
    # Use imshow to display the 3D array as a 2D image
    # The 'origin='lower'' ensures time increases upwards on the y-axis
    im = ax.imshow(full_color_data, aspect='auto', origin='upper',
                   extent=[0, lattice_size, int(snapshot_times[-1].split('_')[1]), int(snapshot_times[0].split('_')[1])])
    
    ax.set_title("1D Lattice Space-Time Diagram")
    ax.set_xlabel("Lattice Site (x)")
    ax.set_ylabel("Time")
    # plt.colorbar(im, ax=ax, label="Relative Species Composition (Blue=S1, Red=S2, Green=S3)")
    plt.show()


def handle_snapshot_visualization(h5file):
    """
    Handles the lattice visualization
    """
    if 'snapshots' not in h5file or 'parameters' not in h5file:
        console.print("[bold red]Error: 'snapshots' group or 'parameters' not found.[/bold red]")
        return
    
    if not h5file['snapshots']:
        console.print("[yellow]No snapshots found to visualize.[/yellow]")
        return

    snapshot_times = sorted(h5file['snapshots'].keys(), key=lambda t: int(t.split('_')[1]))
    species_list = list(h5file[f'snapshots/{snapshot_times[0]}'].keys())
    dimension = h5file['parameters'].attrs.get('dimension', -1)

    console.print(f"Showing choices for a: [bold cyan]{dimension}D[/bold cyan] lattice")

    if dimension == 1:
        choices = ["Animate single species (line plot)"]
        if 1 <= len(species_list) <= 3:
            choices.append("Animate all species (line plot)")
            choices.append("Animate all species (color strips)")
            choices.append("Single image: 1D space-time plot (color)")
        choices.append("Back")
        
        choice = questionary.select("Select a 1D visualization:", choices=choices).ask()
        
        if choice == "Animate single species (line plot)":
            species_to_plot = questionary.select("Select species to animate:", choices=species_list).ask()
            if species_to_plot:
                animate_1d_line(h5file, snapshot_times, species_to_plot)
        elif choice == "Animate all species (line plot)":
            animate_1d_line_all(h5file, snapshot_times, species_list)
        elif choice == "Animate all species (color strips)":
            animate_color(h5file, snapshot_times, species_list, dimension=1)
        elif choice == "Single image: 1D space-time plot (color)":
            plot_1d_space_time_image(h5file, snapshot_times, species_list)
        else:
            return

    elif dimension == 2:
        choices = []
        if 1 <= len(species_list) <= 3:
            choices.append("Animate all species (color grid)")
        choices.append("Back")
        
        choice = questionary.select("Select a 2D visualization:", choices=choices).ask()

        if choice == "Animate all species (color grid)":
            animate_color(h5file, snapshot_times, species_list, dimension=2)
        else:
            return

    elif dimension > 2:
        console.print("[yellow]Plotting for 3D or higher lattices is not implemented.[/yellow]")
    else:
        console.print(f"[bold red]Unknown or invalid dimension '{dimension}' found in parameters.[/bold red]")


# --- Main Application Logic ---

def list_contents(filepath, h5file):
    console.print(f"\n[bold green]Analysis of:[/] [cyan]{filepath}[/cyan]")
    if 'parameters' in h5file: console.print("  - Found [bold yellow]parameters[/bold yellow] group.")
    if 'timeseries/populations' in h5file:
        species_list = list(h5file['timeseries/populations'].keys())
        console.print(f"  - Found [bold yellow]timeseries/populations[/bold yellow] group with species: {', '.join(species_list)}")
    if 'snapshots' in h5file:
        num_snapshots = len(h5file['snapshots'].keys())
        console.print(f"  - Found [bold yellow]snapshots[/bold yellow] group with {num_snapshots} entries (e.g., t_*).")
    console.print("-" * 30)

def main():
    parser = argparse.ArgumentParser(description="Interactively analyze HDF5 simulation data.")
    parser.add_argument("filepath", type=str, help="Path to the .h5 file.")
    args = parser.parse_args()

    try:
        with h5py.File(args.filepath, 'r') as f:
            list_contents(args.filepath, f)

            while True:
                choice = questionary.select(
                    "What would you like to do?",
                    choices=[
                        "View Parameters",
                        "Plotting",
                        "Lattice Visualization",
                        "Quit"
                    ]).ask()

                if choice == "View Parameters":
                    view_parameters(f)
                elif choice == "Plotting":
                    handle_plotting(f)
                elif choice == "Lattice Visualization":
                    handle_snapshot_visualization(f)
                elif choice == "Quit" or choice is None:
                    console.print("[bold]Exiting. Goodbye![/bold]")
                    break
                console.print()

    except FileNotFoundError:
        console.print(f"[bold red]Error: File not found at '{args.filepath}'[/bold red]")
    except Exception as e:
        console.print(f"[bold red]An unexpected error occurred: {e}[/bold red]")

if __name__ == "__main__":
    main()
