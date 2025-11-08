import streamlit as st
import pandas as pd
import matplotlib.pyplot as plt
import seaborn as sns
import numpy as np
import glob
import tempfile
import matplotlib.animation as animation

st.title("🌦 Weather Simulation Demo")

# ----------------------
# 1️⃣ Load 100x100 interpolated CSV
# ----------------------
file_path = "../data/weather_data.csv"
try:
    data = pd.read_csv(file_path)
except Exception as e:
    st.error(f"Failed to read CSV: {e}")
    st.stop()

# Rename columns for clarity
data.columns = ['Temperature_K','Humidity_q','U_wind_mps','V_wind_mps']

# Display full scrollable dataset
st.write("### Weather Dataset (100x100 grid)")
st.dataframe(data)

# ----------------------
# 2️⃣ Initial Condition Maps
# ----------------------
st.write("### Initial Condition: Temperature & Rainfall")

# Initial Temperature
T_grid = data['Temperature_K'].values.reshape(100,100)
fig_init, (ax1, ax2) = plt.subplots(1,2, figsize=(12,6))

sns.heatmap(T_grid, cmap='hot', ax=ax1)
ax1.set_title("Initial Temperature (K)")
ax1.set_xlabel("X grid")
ax1.set_ylabel("Y grid")

# Initial Rainfall
rain_init_file = "../data/rain_steps/rain_step_0.csv"
rain_grid = np.loadtxt(rain_init_file, delimiter=",")
sns.heatmap(rain_grid, cmap='Blues', ax=ax2)
ax2.set_title("Initial Rainfall (mm)")
ax2.set_xlabel("X grid")
ax2.set_ylabel("Y grid")

st.pyplot(fig_init)

# ----------------------
# 3️⃣ Final Condition Maps
# ----------------------
st.write("### Final Condition: Temperature & Rainfall")

# Final Temperature
temp_final_file = "../data/temp_steps/temp_step_last.csv"
temp_files = sorted(glob.glob("../data/temp_steps/temp_step_*.csv"))
rain_files = sorted(glob.glob("../data/rain_steps/rain_step_*.csv"))

if not temp_files or not rain_files:
    st.warning("❌ No simulation step files found! Check folders: data/temp_steps and data/rain_steps")
else:
    temp_final_file = temp_files[-1]
    rain_final_file = rain_files[-1]

    T_final = np.loadtxt(temp_final_file, delimiter=",")
    R_final = np.loadtxt(rain_final_file, delimiter=",")

    fig_final, (ax1, ax2) = plt.subplots(1,2, figsize=(12,6))
    sns.heatmap(T_final, cmap='hot', ax=ax1)
    ax1.set_title("Final Temperature (K)")
    ax1.set_xlabel("X grid")
    ax1.set_ylabel("Y grid")

    sns.heatmap(R_final, cmap='Blues', ax=ax2)
    ax2.set_title("Final Rainfall (mm)")
    ax2.set_xlabel("X grid")
    ax2.set_ylabel("Y grid")

    st.pyplot(fig_final)

# ----------------------
# 4️⃣ Animation over timesteps
# ----------------------
st.write("### Simulation Animation (Temperature & Rainfall)")

if temp_files and rain_files:
    n_frames = min(len(temp_files), len(rain_files))

    fig_anim, (ax1, ax2) = plt.subplots(1,2, figsize=(12,6))
    temp_data = np.loadtxt(temp_files[0], delimiter=",")
    rain_data = np.loadtxt(rain_files[0], delimiter=",")
    img_temp = ax1.imshow(temp_data, cmap='hot', origin='lower')
    img_rain = ax2.imshow(rain_data, cmap='Blues', origin='lower')

    cbar_temp = fig_anim.colorbar(img_temp, ax=ax1, fraction=0.046, pad=0.04)
    cbar_temp.set_label("Temperature (K)")
    ax1.set_title("Temperature")
    ax1.set_xlabel("X grid")
    ax1.set_ylabel("Y grid")

    cbar_rain = fig_anim.colorbar(img_rain, ax=ax2, fraction=0.046, pad=0.04)
    cbar_rain.set_label("Rainfall (mm)")
    ax2.set_title("Rainfall")
    ax2.set_xlabel("X grid")
    ax2.set_ylabel("Y grid")

    def update(frame):
        temp_data = np.loadtxt(temp_files[frame], delimiter=",")
        rain_data = np.loadtxt(rain_files[frame], delimiter=",")
        img_temp.set_data(temp_data)
        img_rain.set_data(rain_data)
        fig_anim.suptitle(f"Weather Simulation — Timestep {frame+1}/{n_frames}", fontsize=16)
        return [img_temp, img_rain]

    ani = animation.FuncAnimation(fig_anim, update, frames=n_frames, interval=300, blit=False, repeat=True)

    tmpfile = tempfile.NamedTemporaryFile(delete=False, suffix='.mp4')
    ani.save(tmpfile.name, dpi=150)
    st.video(tmpfile.name)

st.write("✅ All data shown above are future predictions based on the simulation model.")
