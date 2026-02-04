NYC Road Accident Hotspot Analyzer

![NYC Accident Heatmap](assets/html.png)

A high-performance data analytics engine built to identify traffic accident hotspots in New York City using parallel computing paradigms (MPI and OpenMP).

🚀 Overview

Analyzing millions of records manually is computationally expensive. This project implements a parallelized hash-based frequency counting algorithm to process the NYPD Motor Vehicle Collisions dataset (1.95M+ records). By leveraging distributed and shared memory parallelism, we achieved a significant reduction in execution time compared to traditional serial processing.

🛠️ Technical Stack

Language: C++, Python

Parallelism: MPI (Message Passing Interface), OpenMP

Libraries: STL (unordered_map, vector), Pandas, Folium, Geopandas

Analysis: Geospatial Hotspot Detection, Temporal Trend Analysis

📈 Performance Highlights

Serial Baseline: ~3.04 seconds

MPI-Only (8 Processes): ~2.47 seconds

Hybrid MPI + OpenMP (8 Processes): 2.23 seconds

Peak Identification: Consistently identified 16:00 (4 PM) as the peak accident hour across all models.

📂 Project Structure

serial.cpp: Serial baseline implementation.

mpi_only.cpp: Distributed memory parallel model using MPI.

hybrid_mpi_openmp_hotspot_analyzer.cpp: Hybrid parallel model (MPI + OpenMP) for maximum hardware utilization.

NYC_accident pipeline.py: Data cleaning and interactive geospatial visualization using Folium.

🗺️ Visualization

The final output includes an interactive heatmap of NYC, highlighting dense accident clusters in Manhattan, Brooklyn, and Queens, with specific hubs exceeding 16,000 recorded collisions.

**Hybrid (MPI + OpenMP) Logs:**
![Hybrid Performance](assets/mpi+open_mp-1.png)

**MPI-Only Logs:**
![MPI Performance](assets/mpi_only-1.png)

📝 How to Run

C++ Compilation

# For Serial

g++ -O3 serial.cpp -o serial

# For Hybrid MPI + OpenMP

mpic++ -O3 -fopenmp hybrid_mpi_openmp_hotspot_analyzer.cpp -o hybrid_mpi_openmp_hotspot_analyzer
mpirun -np 8 ./hybrid_mpi_openmp_hotspot_analyzer collision_data.csv

Python Visualization

python NYC_accident pipeline.py
