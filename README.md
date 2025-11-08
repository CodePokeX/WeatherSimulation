```
python3 grib_convert.py

cd frontend/
pip install -r requirements.txt
cd ..

make
export OPM_NUM_THREADS=4
mpirun --host shubhro:8,nikhil:4 -np 12 -x OMP_NUM_THREADS ./build/weather_sim


python3 visualization/animate_sim.py

cd frontend/
streamlit run app.py
```