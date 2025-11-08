# visualization/plot_heatmap.py
import numpy as np
import matplotlib.pyplot as plt

data_file = "data/temperature_final.csv"
data = np.loadtxt(data_file, delimiter=",")

plt.figure(figsize=(8,6))
plt.imshow(data, cmap='hot', origin='lower')
plt.colorbar(label='Temperature (°C)')
plt.title('Final Temperature Heatmap')
plt.xlabel('X grid')
plt.ylabel('Y grid')
plt.savefig("temperature_heatmap.png", dpi=300)
plt.show()
