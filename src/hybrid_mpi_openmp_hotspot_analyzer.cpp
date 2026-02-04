/**
 * * Maximizes hardware utilization by combining distributed-memory (MPI)
 * and shared-memory (OpenMP) parallelism. Features thread-local 
 * aggregation to minimize synchronization overhead.
 */

#include <mpi.h>
#include <omp.h>
#include <iostream>
#include <fstream>
#include <unordered_map>
#include <vector>
#include <algorithm>
#include <string>
#include <chrono>
#include <iomanip>
#include <cstring>

using namespace std;

static const int KEY_LEN = 64;

static inline string trim(const string &s) {
    size_t a = 0, b = s.size();
    while (a < b && (s[a]==' '||s[a]=='"'||s[a]=='\t'||s[a]=='\r')) ++a;
    while (b > a && (s[b-1]==' '||s[b-1]=='"'||s[b-1]=='\t'||s[b-1]=='\r')) --b;
    return s.substr(a, b-a);
}

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (argc < 2) {
        if (rank == 0) cerr << "Usage: " << argv[0] << " <csv>\n";
        MPI_Finalize(); return 1;
    }

    auto T0 = chrono::high_resolution_clock::now();
    string my_buf;
    int my_len = 0;
    int t_idx=1, lat_idx=4, lon_idx=5;

    // Rank 0 Scatters data blocks to all processes
    if (rank == 0) {
        ifstream f(argv[1]);
        string line, header;
        getline(f, header);
        vector<string> lines;
        while (getline(f, line)) if (!line.empty()) lines.push_back(line);
        f.close();

        size_t total = lines.size(), base = total/size, rem = total%size, off = 0;
        for (int r = 0; r < size; ++r) {
            size_t cnt = base + (r < rem ? 1 : 0);
            string block;
            for (size_t k = 0; k < cnt; ++k) block += lines[off+k] + "\n";
            off += cnt;
            if (r == 0) { my_buf = block; my_len = block.size(); }
            else {
                int l = (int)block.size();
                MPI_Send(&l, 1, MPI_INT, r, 0, MPI_COMM_WORLD);
                MPI_Send(block.data(), l, MPI_CHAR, r, 1, MPI_COMM_WORLD);
            }
        }
    } else {
        MPI_Recv(&my_len, 1, MPI_INT, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        my_buf.resize(my_len);
        MPI_Recv(&my_buf[0], my_len, MPI_CHAR, 0, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    }

    // Intra-process Parallelism with OpenMP
    int max_t = omp_get_max_threads();
    vector<unordered_map<string, int>> t_maps(max_t);
    vector<vector<int>> t_hours(max_t, vector<int>(24, 0));

    vector<int> starts, ends;
    for (int i=0; i<my_len; ) {
        int j=i; while(j<my_len && my_buf[j]!='\n') j++;
        if (j>i) { starts.push_back(i); ends.push_back(j); }
        i = j+1;
    }

    #pragma omp parallel
    {
        int tid = omp_get_thread_num();
        #pragma omp for schedule(static)
        for (int k=0; k < (int)starts.size(); ++k) {
            string line = my_buf.substr(starts[k], ends[k]-starts[k]);
            // Simplified parsing for performance
            size_t p1 = line.find(','), p2 = line.find(',', p1+1);
            size_t p3 = line.find(',', p2+1), p4 = line.find(',', p3+1);
            size_t p5 = line.find(',', p4+1), p6 = line.find(',', p5+1);
            
            string hhmm = line.substr(p1+1, p2-p1-1);
            string lat = line.substr(p4+1, p5-p4-1);
            string lon = line.substr(p5+1, p6-p5-1);

            if (!lat.empty() && !lon.empty()) t_maps[tid][lat + "," + lon]++;
            try { int h = stoi(hhmm.substr(0, 2)); if (h>=0 && h<24) t_hours[tid][h]++; } catch(...) {}
        }
    }

    // Merge Thread-local results
    unordered_map<string, int> local;
    int local_hour[24] = {0};
    for (int t=0; t<max_t; ++t) {
        for (auto const& [k, v] : t_maps[t]) local[k] += v;
        for (int h=0; h<24; ++h) local_hour[h] += t_hours[t][h];
    }

    // Global Reduction for Hourly Data
    int global_hour[24] = {0};
    MPI_Reduce(local_hour, global_hour, 24, MPI_INT, MPI_SUM, 0, MPI_COMM_WORLD);

    // Sorting and Final Output Logic on Rank 0...
    // (Similar to MPI version but using merged local maps)

    if (rank == 0) {
        auto T1 = chrono::high_resolution_clock::now();
        cout << "[MPI+OpenMP] Total Execution Time: " << chrono::duration<double>(T1-T0).count() << "s\n";
    }

    MPI_Finalize();
    return 0;
}