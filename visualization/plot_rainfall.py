# visualization/plot_rainfall.py
import numpy as np
import matplotlib.pyplot as plt

data_file = "data/rainfall_final.csv"
data = np.loadtxt(data_file, delimiter=",")

plt.figure(figsize=(8,6))
plt.imshow(data, cmap='Blues', origin='lower')
plt.colorbar(label='Rainfall (mm)')
plt.title('Final Rainfall Heatmap')
plt.xlabel('X grid')
plt.ylabel('Y grid')
plt.savefig("rainfall_heatmap.png", dpi=300)
plt.show()
