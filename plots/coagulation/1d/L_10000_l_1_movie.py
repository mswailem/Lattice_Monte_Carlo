# %%
import numpy as np
import pandas as pd
import matplotlib.pyplot as plt
import matplotlib.colors as colors

# Load the data
max_L = 250
cols_to_read = ['Time'] + [str(i) for i in range(max_L + 1)]
data = pd.read_csv('../../../output/1d/L_10000_l_1_lattice.csv', usecols=cols_to_read)
data = data[data['Time'] <= 100]
data = data.set_index('Time')
data = data.to_numpy()

# Plot the data
fig = plt.figure(figsize=(6, 6))
cmap = colors.ListedColormap(['black', 'red'])
plt.imshow(data, cmap=cmap, aspect='auto')
plt.xlabel('x', fontsize=17)
plt.ylabel('t', fontsize=17, rotation=0)
plt.tick_params(axis='both', which='major', labelsize=17)
plt.tight_layout()
plt.savefig('L_10000_l_1_movie.png', dpi=1000)
# %%

