import cfgrib
import xarray as xr
import numpy as np
import pandas as pd
from scipy.interpolate import griddata

# --- Load GRIB file ---
ds = xr.open_dataset("data/weather_data.grib", engine="cfgrib")

# --- Choose variables (temperature 2m, u10, v10) ---
T = ds["t2m"].isel(time=0).values   # shape ~81x81
u = ds["u10"].isel(time=0).values
v = ds["v10"].isel(time=0).values

# Initialize rainfall to zeros
R = np.zeros_like(T)

# --- Original grid ---
lat = ds.latitude.values
lon = ds.longitude.values
lon2d, lat2d = np.meshgrid(lon, lat)

# --- Target 100x100 grid ---
Nx, Ny = 100, 100
lat_new = np.linspace(lat.min(), lat.max(), Nx)
lon_new = np.linspace(lon.min(), lon.max(), Ny)
lon_new2d, lat_new2d = np.meshgrid(lon_new, lat_new)

# --- Interpolation function ---
def interp_2d(var):
    points = np.column_stack((lon2d.flatten(), lat2d.flatten()))
    values = var.flatten()
    new_values = griddata(points, values, (lon_new2d, lat_new2d), method='cubic')
    return new_values

# --- Interpolate all variables to 100x100 ---
T100 = interp_2d(T)
u100 = interp_2d(u)
v100 = interp_2d(v)
R100 = np.zeros_like(T100)  # rainfall starts at zero

# --- Save CSV with 4 columns: T, q=0.01, u, v ---
csv_data = np.stack([T100, np.full_like(T100, 0.01), u100, v100], axis=-1)
df = pd.DataFrame(csv_data.reshape(-1, 4), columns=["T","q","u","v"])
df.to_csv("data/weather_data.csv", index=False)

print("✅ CSV saved: data/weather_data.csv (100x100 interpolated)")
