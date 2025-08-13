# %%
import numpy as np
import pandas as pd
import matplotlib.pyplot as plt
from scipy.stats import linregress

# Load data
df = pd.read_csv('../../../output/1d/L_10000_l_1_reactions.csv')
L = 10000
log_Time = np.log10(df["Time"][10:])
log_A = np.log10(df["A"][10:]/L)

# Linear regression
slope, intercept, r_value, p_value, std_err = linregress(log_Time, log_A)

# Plot
fig = plt.figure(figsize=(6, 6))
plt.scatter(df["Time"][10:], df["A"][10:]/L, label='Simulation', color='black')
plt.plot(df["Time"][10:], 10**intercept * df["Time"][10:]**slope, label=rf'$\alpha$={-slope:.2f}', color = 'red', linewidth = 4)
plt.xlabel('t', fontsize=17)
plt.ylabel(r'$n_A$', fontsize=17, rotation=0)
plt.tick_params(axis='both', which='major', labelsize=17)
plt.legend(prop={'size': 17})
plt.xscale('log')
plt.yscale('log')
plt.tight_layout()
plt.savefig('L_10000_l_1_nA.png', dpi=1000)
# %%
