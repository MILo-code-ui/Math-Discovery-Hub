#include <boost/multiprecision/cpp_int.hpp>

#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using boost::multiprecision::cpp_int;
namespace fs = std::filesystem;

static cpp_int binomial(unsigned int n, unsigned int k) {
    if (k > n) return 0;
    if (k > n - k) k = n - k;
    cpp_int result = 1;
    for (unsigned int i = 1; i <= k; ++i) {
        result *= (n - k + i);
        result /= i;
    }
    return result;
}

int main(int argc, char* argv[]) {
    fs::create_directories("checkpoints");
    fs::create_directories("status");

    unsigned int steps = 25;
    if (argc > 1) {
        try {
            steps = static_cast<unsigned int>(std::stoul(argv[1]));
        } catch (...) {
            std::cerr << "Invalid step count.\n";
            return 1;
        }
    }

    const std::string checkpoint = "checkpoints/bell.dat";
    const std::string statusFile = "status/bell.json";

    // The checkpoint stores every Bell number because B(n+1)
    // depends on all earlier Bell numbers, not only the last two.
    std::vector<cpp_int> bell{cpp_int(1)};
    {
        std::ifstream in(checkpoint);
        if (in) {
            unsigned int savedN = 0;
            std::size_t count = 0;
            if (!(in >> savedN >> count) || count == 0 || count > 100000) {
                std::cerr << "Invalid Bell checkpoint header.\n";
                return 1;
            }
            std::vector<cpp_int> restored;
            restored.reserve(count);
            for (std::size_t i = 0; i < count; ++i) {
                cpp_int value;
                if (!(in >> value)) {
                    std::cerr << "Incomplete Bell checkpoint.\n";
                    return 1;
                }
                restored.push_back(value);
            }
            if (savedN + 1 != count || restored.front() != 1) {
                std::cerr << "Bell checkpoint failed validation.\n";
                return 1;
            }
            bell.swap(restored);
        }
    }

    unsigned int generated = 0;
    for (unsigned int step = 0; step < steps; ++step) {
        const unsigned int n = static_cast<unsigned int>(bell.size() - 1);
        cpp_int next = 0;
        for (unsigned int k = 0; k <= n; ++k) {
            next += binomial(n, k) * bell[k];
        }
        bell.push_back(next);
        ++generated;
        std::cout << "B(" << n + 1 << ") = " << next << '\n';
    }

    const unsigned int n = static_cast<unsigned int>(bell.size() - 1);
    const cpp_int& latest = bell.back();

    {
        std::ofstream out(checkpoint + ".tmp");
        if (!out) {
            std::cerr << "Could not write Bell checkpoint.\n";
            return 1;
        }
        out << n << ' ' << bell.size() << '\n';
        for (const auto& value : bell) out << value << '\n';
        out.close();
        if (!out) {
            std::cerr << "Failed while writing Bell checkpoint.\n";
            return 1;
        }
    }
    if (std::rename((checkpoint + ".tmp").c_str(), checkpoint.c_str()) != 0) {
        std::cerr << "Could not replace Bell checkpoint.\n";
        return 1;
    }

    {
        std::ofstream out(statusFile + ".tmp");
        if (!out) {
            std::cerr << "Could not write Bell status.\n";
            return 1;
        }
        out << "{\n"
            << "  \"family\": \"bell\",\n"
            << "  \"name\": \"Bell Numbers\",\n"
            << "  \"index\": " << n << ",\n"
            << "  \"value\": \"" << latest << "\",\n"
            << "  \"digits\": " << latest.str().size() << ",\n"
            << "  \"matches_found_this_run\": " << generated << ",\n"
            << "  \"updated_at_utc\": " << static_cast<unsigned long long>(std::time(nullptr)) << "\n"
            << "}\n";
        out.close();
        if (!out) {
            std::cerr << "Failed while writing Bell status.\n";
            return 1;
        }
    }
    if (std::rename((statusFile + ".tmp").c_str(), statusFile.c_str()) != 0) {
        std::cerr << "Could not replace Bell status.\n";
        return 1;
    }

    std::cout << "Saved Bell number B(" << n << "), with "
              << latest.str().size() << " digits.\n";
    return 0;
}
