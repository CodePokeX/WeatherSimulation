import matplotlib.pyplot as plt
import matplotlib.animation as animation
import numpy as np
import glob
import os

# --- Load temperature and rainfall CSV file lists ---
temp_files = sorted(glob.glob("data/temp_steps/temp_step_*.csv"))
rain_files = sorted(glob.glob("data/rain_steps/rain_step_*.csv"))

if not temp_files or not rain_files:
    print("❌ No simulation step files found! Check folders: data/temp_steps and data/rain_steps")
    exit()

# --- Verify both have same number of timesteps ---
n_frames = min(len(temp_files), len(rain_files))
print(f"✅ Found {n_frames} simulation timesteps")

# --- Setup figure and subplots ---
fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(12,6))
fig.suptitle("Weather Simulation Animation", fontsize=16)

# --- Initialize temperature plot ---
temp_data = np.loadtxt(temp_files[0], delimiter=",")
img1 = ax1.imshow(temp_data, cmap='hot', origin='lower')
cbar1 = fig.colorbar(img1, ax=ax1, fraction=0.046, pad=0.04)
cbar1.set_label("Temperature (K)")
ax1.set_title("Temperature")
ax1.set_xlabel("X grid index")
ax1.set_ylabel("Y grid index")

# --- Initialize rainfall plot ---
rain_data = np.loadtxt(rain_files[0], delimiter=",")
img2 = ax2.imshow(rain_data, cmap='Blues', origin='lower')
cbar2 = fig.colorbar(img2, ax=ax2, fraction=0.046, pad=0.04)
cbar2.set_label("Rainfall (mm)")
ax2.set_title("Rainfall")
ax2.set_xlabel("X grid index")
ax2.set_ylabel("Y grid index")

# --- Update function ---
def update(frame):
    temp_data = np.loadtxt(temp_files[frame], delimiter=",")
    rain_data = np.loadtxt(rain_files[frame], delimiter=",")
    img1.set_data(temp_data)
    img2.set_data(rain_data)
    fig.suptitle(f"Weather Simulation — Timestep {frame+1}/{n_frames}", fontsize=16)
    return [img1, img2]

# --- Create animation ---
ani = animation.FuncAnimation(fig, update, frames=n_frames, interval=300, blit=False, repeat=True)

# --- Save animation ---
output_file = "weather_animation.mp4"
ani.save(output_file, dpi=200)
print(f"🎬 Animation saved as {output_file}")

plt.tight_layout()
plt.show()
