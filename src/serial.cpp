/**
 * * Processes NYC collision data line-by-line to calculate coordinate frequencies
 * and hourly accident distributions.
 */

#include <iostream>    
#include <fstream>      
#include <sstream>      
#include <unordered_map>
#include <vector>      
#include <algorithm>    
#include <string>       
#include <chrono>       
#include <iomanip>      

using namespace std;

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cerr << "Usage: " << argv[0] << " <input_csv_file>" << endl;
        return 1;
    }

    ifstream file(argv[1]);
    if (!file.is_open()) {
        cerr << "Error opening file: " << argv[1] << endl;
        return 1;
    }

    string line, header;
    getline(file, header); // Skip CSV header

    unordered_map<string, int> location_count; 
    int hour_count[24] = {0};  

    auto start = chrono::high_resolution_clock::now();

    while (getline(file, line)) {
        stringstream ss(line);
        string crash_date, crash_time, borough, zip, lat, lon, rest;

        // Parsing required fields: Date, Time, Borough, ZIP, Latitude, Longitude
        getline(ss, crash_date, ',');
        getline(ss, crash_time, ',');
        getline(ss, borough, ',');
        getline(ss, zip, ',');
        getline(ss, lat, ',');
        getline(ss, lon, ',');
        getline(ss, rest); 

        if (lat.empty() || lon.empty()) continue;

        string location = lat + "," + lon;
        location_count[location]++; 

        // Extract hour from HH:MM format
        if (crash_time.length() >= 2) {
            try {
                int hour = stoi(crash_time.substr(0, 2)); 
                if (hour >= 0 && hour < 24) hour_count[hour]++; 
            } catch (...) { /* Skip malformed time strings */ }
        }
    }
    file.close(); 

    // Sort locations by frequency
    vector<pair<string, int>> sorted_locations(location_count.begin(), location_count.end());
    sort(sorted_locations.begin(), sorted_locations.end(),
         [](const pair<string, int>& a, const pair<string, int>& b) {
             return a.second > b.second; 
         });

    // Output top 300,000 results
    ofstream output("top_hotspots_serial.csv");
    output << "LATITUDE,LONGITUDE,COUNT\n";
    for (size_t i = 0; i < min(size_t(300000), sorted_locations.size()); ++i) {
        string loc = sorted_locations[i].first;
        size_t comma = loc.find(','); 
        output << loc.substr(0, comma) << "," << loc.substr(comma + 1) << "," 
               << sorted_locations[i].second << "\n";
    }
    output.close();

    int peak_hour = 0;
    for (int i = 1; i < 24; ++i) {
        if (hour_count[i] > hour_count[peak_hour]) peak_hour = i;
    }

    auto end = chrono::high_resolution_clock::now();
    chrono::duration<double> duration = end - start;

    cout << "Total unique coordinates: " << location_count.size() << endl;
    cout << "Peak accident hour: " << setw(2) << setfill('0') << peak_hour
         << ":00 with " << hour_count[peak_hour] << " accidents" << endl;
    cout << "Execution Time: " << duration.count() << " seconds" << endl;

    return 0;
}