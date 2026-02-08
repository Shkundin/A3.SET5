#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <string>
#include <unordered_set>
#include <vector>

#include "stream/random_stream_gen.h"
#include "hash/hash_func_gen.h"
#include "hll/hyperloglog.h"
#include "hll/hyperloglog_packed.h"

struct Args {
    uint8_t B = 14;               // number of index bits => m=2^B registers
    uint8_t packed_bits = 6;      // bits/register for packed version
    size_t stream_len = 200000;   // number of items in each stream
    int streams = 30;             // number of independent streams
    double step = 0.05;           // prefix step (0.05 => 5%,10%,...,100%)
    uint64_t seed = 123456789ULL; // base seed
    std::string out_csv = "data/results/results.csv";
};

static void print_usage() {
    std::cerr
        << "Usage: hll [--B <int>] [--packed_bits <int>] [--n <int>] [--streams <int>] "
           "[--step <float>] [--seed <int>] [--out <path>]\n";
}

static bool parse_args(int argc, char** argv, Args& a) {
    for (int i = 1; i < argc; ++i) {
        std::string k = argv[i];
        auto need = [&](const char* name) -> const char* {
            if (i + 1 >= argc) { std::cerr << "Missing value for " << name << "\n"; return nullptr; }
            return argv[++i];
        };
        if (k == "--B") {
            const char* v = need("--B"); if (!v) return false;
            int x = std::stoi(v);
            if (x < 4 || x > 20) { std::cerr << "B must be in [4,20]\n"; return false; }
            a.B = static_cast<uint8_t>(x);
        } else if (k == "--packed_bits") {
            const char* v = need("--packed_bits"); if (!v) return false;
            int x = std::stoi(v);
            if (x < 4 || x > 8) { std::cerr << "packed_bits must be in [4,8]\n"; return false; }
            a.packed_bits = static_cast<uint8_t>(x);
        } else if (k == "--n") {
            const char* v = need("--n"); if (!v) return false;
            a.stream_len = static_cast<size_t>(std::stoull(v));
        } else if (k == "--streams") {
            const char* v = need("--streams"); if (!v) return false;
            a.streams = std::stoi(v);
            if (a.streams <= 0) { std::cerr << "streams must be positive\n"; return false; }
        } else if (k == "--step") {
            const char* v = need("--step"); if (!v) return false;
            a.step = std::stod(v);
            if (a.step <= 0.0 || a.step > 1.0) { std::cerr << "step must be in (0,1]\n"; return false; }
        } else if (k == "--seed") {
            const char* v = need("--seed"); if (!v) return false;
            a.seed = static_cast<uint64_t>(std::stoull(v));
        } else if (k == "--out") {
            const char* v = need("--out"); if (!v) return false;
            a.out_csv = v;
        } else if (k == "--help" || k == "-h") {
            print_usage();
            return false;
        } else {
            std::cerr << "Unknown arg: " << k << "\n";
            print_usage();
            return false;
        }
    }
    return true;
}

static size_t exact_F0(const std::vector<std::string>& stream, size_t prefix) {
    std::unordered_set<std::string> s;
    s.reserve(prefix * 2);
    for (size_t i = 0; i < prefix; ++i) s.insert(stream[i]);
    return s.size();
}

static void ensure_parent_dir(const std::string& path) {
    // minimal: rely on user creating directories or use system call in scripts.
    // Here we just do nothing; output paths in this repo already exist.
    (void)path;
}

int main(int argc, char** argv) {
    Args a;
    if (!parse_args(argc, argv, a)) return 1;

    ensure_parent_dir(a.out_csv);

    const uint32_t m = 1u << a.B;
    const double theo1 = std::sqrt(1.04 / static_cast<double>(m));
    const double theo2 = std::sqrt(1.30 / static_cast<double>(m));

    std::cout << "Params: B=" << int(a.B) << " (m=" << m << "), packed_bits=" << int(a.packed_bits)
              << ", n=" << a.stream_len << ", streams=" << a.streams << ", step=" << a.step
              << ", seed=" << a.seed << "\n";
    std::cout << "Theoretical relative std range ~ [sqrt(1.04/m), sqrt(1.30/m)] = ["
              << theo1 << ", " << theo2 << "]\n";

    std::vector<size_t> prefixes = RandomStreamGen::prefix_sizes(a.stream_len, a.step);

    // We'll store per stream, per step: exact F0 and two estimates.
    struct Row { int stream_id; int step_id; size_t prefix; size_t F0; double est_std; double est_packed; };
    std::vector<Row> rows;
    rows.reserve(static_cast<size_t>(a.streams) * prefixes.size());

    for (int s = 0; s < a.streams; ++s) {
        uint64_t seed_stream = a.seed + 1337ULL * static_cast<uint64_t>(s);
        RandomStreamGen gen(seed_stream);
        auto stream = gen.generate_stream(a.stream_len, 30);

        HashFuncGen hf(static_cast<uint32_t>(seed_stream ^ 0x9E3779B9u));

        HyperLogLog hll(a.B);
        HyperLogLogPacked hllp(a.B, a.packed_bits);

        size_t prev = 0;
        for (size_t j = 0; j < prefixes.size(); ++j) {
            size_t pref = prefixes[j];
            for (size_t i = prev; i < pref; ++i) {
                uint32_t h = hf.hash32(stream[i]);
                hll.add(h);
                hllp.add(h);
            }
            prev = pref;

            size_t f0 = exact_F0(stream, pref);
            double est1 = hll.estimate();
            double est2 = hllp.estimate();

            rows.push_back(Row{ s, static_cast<int>(j), pref, f0, est1, est2 });
        }
        std::cout << "Done stream " << s+1 << "/" << a.streams << "\r" << std::flush;
    }
    std::cout << "\n";

    // Aggregate across streams by step: mean and std of estimates.
    struct Agg { size_t prefix; double mean_std; double sd_std; double mean_packed; double sd_packed; double mean_f0; };
    std::vector<Agg> agg(prefixes.size());

    for (size_t j = 0; j < prefixes.size(); ++j) {
        std::vector<double> xs, ys, zs;
        xs.reserve(a.streams); ys.reserve(a.streams); zs.reserve(a.streams);
        for (const auto& r : rows) if (static_cast<size_t>(r.step_id) == j) {
            xs.push_back(r.est_std);
            ys.push_back(r.est_packed);
            zs.push_back(static_cast<double>(r.F0));
        }
        auto mean = [](const std::vector<double>& v) {
            return std::accumulate(v.begin(), v.end(), 0.0) / static_cast<double>(v.size());
        };
        auto stdev = [&](const std::vector<double>& v, double mu) {
            double acc = 0.0;
            for (double t : v) { double d = t - mu; acc += d*d; }
            return std::sqrt(acc / static_cast<double>(v.size())); // population stdev (consistent for our comparison)
        };
        double mu_x = mean(xs), mu_y = mean(ys), mu_z = mean(zs);
        agg[j] = Agg{
            prefixes[j],
            mu_x, stdev(xs, mu_x),
            mu_y, stdev(ys, mu_y),
            mu_z
        };
    }

    // Write CSV with both "raw" per stream and aggregated stats.
    std::ofstream out(a.out_csv);
    if (!out) {
        std::cerr << "Cannot open output: " << a.out_csv << "\n";
        return 2;
    }

    out << "type,stream_id,step_id,prefix,F0,est_std,est_packed,mean_F0,mean_est_std,sd_est_std,mean_est_packed,sd_est_packed\n";
    out << std::fixed << std::setprecision(6);

    for (const auto& r : rows) {
        const auto& A = agg[static_cast<size_t>(r.step_id)];
        out << "raw," << r.stream_id << "," << r.step_id << "," << r.prefix << ","
            << r.F0 << "," << r.est_std << "," << r.est_packed << ","
            << A.mean_f0 << "," << A.mean_std << "," << A.sd_std << ","
            << A.mean_packed << "," << A.sd_packed << "\n";
    }

    // Also add aggregated rows (one per step) for convenience
    for (size_t j = 0; j < agg.size(); ++j) {
        const auto& A = agg[j];
        out << "agg,-1," << j << "," << A.prefix << ",-1,-1,-1,"
            << A.mean_f0 << "," << A.mean_std << "," << A.sd_std << ","
            << A.mean_packed << "," << A.sd_packed << "\n";
    }

    out.close();

    std::cout << "Saved: " << a.out_csv << "\n";
    std::cout << "Baseline registers bytes: " << HyperLogLog(a.B).registers_bytes()
              << " ; Packed registers bytes: " << HyperLogLogPacked(a.B, a.packed_bits).registers_bytes()
              << "\n";
    return 0;
}
