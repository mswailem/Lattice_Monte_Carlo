import pandas as pd
import numpy as np
from PIL import Image
import imageio
import glob
import re
import matplotlib.pyplot as plt
import matplotlib.colors as mcolors
import os
import sys

def extract_number(filename):
    """Extract numerical order from filenames."""
    match = re.search(r'(\d+)', filename)
    return int(match.group(0)) if match else -1

def generate_color_map(num_colors):
    """Generate a color map with the specified number of colors."""
    cmap = plt.get_cmap('hsv', num_colors)
    return [mcolors.rgb2hex(cmap(i)) for i in range(num_colors)]

def process_csv(file):
    """Read and process a CSV file."""
    df = pd.read_csv(file, header=0, index_col=0)
    
    # Extract species names from the index
    species_names = df.index.tolist()
    
    # Extract presence/absence data from the remaining columns
    data = df.values
    
    return species_names, data

def create_image(data, color_map):
    """Create an image array from presence/absence data."""
    num_species, num_sites = data.shape
    height, width = 100, num_sites
    image_array = np.zeros((height, width, 3), dtype=np.float32)  # Black background

    for i in range(num_species):
        for x in range(width):
            if data[i, x] > 0:
                for y in range(height):
                    if num_species == 1:
                        image_array[y, x] = (1.0, 1.0, 1.0)  # White for single species
                    else:
                        image_array[y, x] = color_map[i % len(color_map)]

    return Image.fromarray((image_array * 255).astype(np.uint8))

def main(save_as_gif):
    file_pattern = "*.csv"
    csv_files = sorted(glob.glob(file_pattern), key=extract_number)

    images = []

    for file in csv_files:
        try:
            species_names, data = process_csv(file)
            num_species = data.shape[0]
            color_map = [mcolors.hex2color(color) for color in generate_color_map(num_species)]
            image = create_image(data, color_map)
            images.append(image)
            if not save_as_gif:
                image.save(f"images/{os.path.splitext(file)[0]}.png")
        except Exception as e:
            print(f"Error processing file {file}: {e}")

    if save_as_gif:
        gif_path = "test.gif"
        imageio.mimsave(gif_path, images, duration=1)
        print(f"GIF saved at {gif_path}")

if __name__ == "__main__":
    if len(sys.argv) != 2:
        print("Usage: python script.py <0 for PNGs | 1 for GIF>")
        sys.exit(1)

    try:
        save_as_gif = int(sys.argv[1])
        if save_as_gif not in [0, 1]:
            raise ValueError("Argument must be 0 or 1")
    except ValueError as e:
        print(f"Invalid argument: {e}")
        sys.exit(1)

    main(save_as_gif)

