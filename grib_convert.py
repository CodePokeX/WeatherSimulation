import pandas as pd
import numpy as np
from scipy.interpolate import griddata

# --- Load the 100x100 dataset ---
data = pd.read_csv("data/weather_data.csv")
T = data["T"].values.reshape(100, 100)
q = data["q"].values.reshape(100, 100)
u = data["u"].values.reshape(100, 100)
v = data["v"].values.reshape(100, 100)

# --- Original grid coordinates (normalized 0-1) ---
Nx, Ny = 100, 100
x = np.linspace(0, 1, Nx)
y = np.linspace(0, 1, Ny)
xx, yy = np.meshgrid(x, y)
points = np.column_stack((xx.ravel(), yy.ravel()))

# --- Target high-resolution grid 1000x1000 ---
Nx2, Ny2 = 1000, 1000
x2 = np.linspace(0, 1, Nx2)
y2 = np.linspace(0, 1, Ny2)
xx2, yy2 = np.meshgrid(x2, y2)
grid_points = np.column_stack((xx2.ravel(), yy2.ravel()))

def upscale(var):
    """
    Interpolates a 100x100 field to 1000x1000 using cubic interpolation.
    Falls back to nearest for edge NaNs.
    """
    print(f"Upscaling variable of shape {var.shape} ...")
    interp_values = griddata(points, var.ravel(), grid_points, method='cubic')
    
    # Handle NaN edges from cubic interpolation
    if np.isnan(interp_values).any():
        print("⚠️ NaNs found, filling with nearest-neighbor interpolation...")
        interp_nn = griddata(points, var.ravel(), grid_points, method='nearest')
        interp_values[np.isnan(interp_values)] = interp_nn[np.isnan(interp_values)]
    
    return interp_values.reshape(Nx2, Ny2)

# --- Perform upscaling ---
T2 = upscale(T)
q2 = upscale(q)
u2 = upscale(u)
v2 = upscale(v)

# --- Save to CSV ---
out = np.stack([T2, q2, u2, v2], axis=-1)
df_out = pd.DataFrame(out.reshape(-1, 4), columns=["T", "q", "u", "v"])
df_out.to_csv("data/weather_data_1000x1000.csv", index=False)

print("✅ Upscaled 1000x1000 dataset saved to data/weather_data_1000x1000.csv")
print(f"Final shape: {Nx2} x {Ny2} grid → {Nx2 * Ny2:,} points")
