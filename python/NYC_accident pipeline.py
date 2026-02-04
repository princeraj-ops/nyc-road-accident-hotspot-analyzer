# NYC Accident Analysis & Visualization
# Script for cleaning NYPD collision data and making an interactive map

import pandas as pd
import folium
from folium.plugins import MarkerCluster
import geopandas as gpd
from shapely.geometry import Point
import time
import os
import requests
from IPython.display import display

def perform_eda(df):
    # Quick check on the data we just loaded
    print("--- Starting EDA ---")
    print(f"Initial rows/cols: {df.shape}")
    
    # Overview and stats
    print("\n[INFO] Data types:")
    print(df.info())
    
    print("\n[INFO] Basic stats:")
    print(df.describe())
    
    # Getting rid of rows with missing coordinates or dates
    print(f"\n[CLEANING] Nulls found:\n{df.isnull().sum()}")
    df = df.dropna(subset=['LATITUDE', 'LONGITUDE', 'DATE'])
    print(f"Rows left after dropping nulls: {df.shape}")
    
    # Remove any duplicate entries
    duplicates = df.duplicated().sum()
    if duplicates > 0:
        print(f"[CLEANING] Dropping {duplicates} duplicates")
        df = df.drop_duplicates()
        
    # Check categorical columns if they exist
    if 'DAY_OF_WEEK' in df.columns:
        print(f"\n[INFO] Days present: {df['DAY_OF_WEEK'].unique()}")
        
    # Convert date strings to datetime objects
    df['DATE'] = pd.to_datetime(df['DATE'], errors='coerce')
    print(f"[INFO] Invalid dates after conversion: {df['DATE'].isnull().sum()}")
    
    print("--- EDA Complete ---\n")
    return df

def generate_nyc_map(df, sample_size=20000, output_file="nyc_collision_map.html"):
    # Generate the Folium map with accident clusters
    print(f"Building map (sampling {sample_size} points for performance)...")
    
    # Clip coordinates to NYC area to filter out outliers
    nyc_df = df[(df['LATITUDE'] > 40.4) & (df['LATITUDE'] < 40.9) & 
                (df['LONGITUDE'] > -74.3) & (df['LONGITUDE'] < -73.7)]
    
    if len(nyc_df) > sample_size:
        plot_df = nyc_df.sample(n=sample_size, random_state=42)
    else:
        plot_df = nyc_df

    # Using a dark theme to make the red markers pop
    m = folium.Map(location=[40.7128, -74.0060], zoom_start=11, tiles="CartoDB dark_matter")
    marker_cluster = MarkerCluster().add_to(m)

    start_time = time.time()
    for idx, row in plot_df.iterrows():
        popup_text = (
            f"<b>Borough:</b> {row.get('BOROUGH', 'N/A')}<br>"
            f"<b>Date:</b> {row['DATE'].date()}<br>"
            f"<b>Severity:</b> {row.get('FATAL_OR_SERIOUS', 'N/A')}"
        )
        folium.CircleMarker(
            location=[row['LATITUDE'], row['LONGITUDE']],
            radius=5,
            popup=popup_text,
            color='#E63946',
            fill=True,
            fill_color='#E63946',
            fill_opacity=0.6
        ).add_to(marker_cluster)

    m.save(output_file)
    print(f"Map saved as {output_file} ({time.time() - start_time:.2f}s)")
    return m

def filter_by_canada_border(df):
    # Spatial filter using GeoPandas (kept this from the original project)
    print("[GEO] Fetching Canada border for filtering...")
    try:
        geojson_url = "https://raw.githubusercontent.com/johan/world.geo.json/master/countries/CAN.geo.json"
        canada_shape = gpd.read_file(geojson_url)
        canada_polygon = canada_shape.geometry.unary_union
        
        # Build geodataframe from points
        geometry = [Point(lon, lat) for lon, lat in zip(df['LONGITUDE'], df['LATITUDE'])]
        gdf = gpd.GeoDataFrame(df, geometry=geometry)
        
        # Filter for points inside Canada
        filtered_gdf = gdf[gdf.within(canada_polygon)]
        print(f"[GEO] Points in Canada: {len(filtered_gdf)}")
        return filtered_gdf
    except Exception as e:
        print(f"Spatial filter failed: {e}")
        return df

if __name__ == "__main__":
    DATA_PATH = "collisions.csv"
    
    if os.path.exists(DATA_PATH):
        # Full pipeline: Load -> Clean -> Map
        raw_df = pd.read_csv(DATA_PATH)
        cleaned_df = perform_eda(raw_df)
        
        # Generate the visualization
        nyc_map = generate_nyc_map(cleaned_df)
    else:
        print(f"Couldn't find '{DATA_PATH}'")