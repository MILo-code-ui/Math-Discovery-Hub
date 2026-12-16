#include <boost/multiprecision/cpp_int.hpp>

#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

using boost::multiprecision::cpp_int;
namespace fs = std::filesystem;

static std::string utc_now() {
    return std::to_string(static_cast<unsigned long long>(std::time(nullptr)));
}

int main(int argc, char* argv[]) {
    fs::create_directories("checkpoints");
    fs::create_directories("status");

    unsigned long long steps = 25;
    if (argc > 1) {
        try {
            steps = std::stoull(argv[1]);
        } catch (...) {
            std::cerr << "Invalid step count.\n";
            return 1;
        }
    }

    const std::string checkpoint = "checkpoints/powers.dat";
    const std::string statusFile = "status/powers.json";

    unsigned long long exponent = 0;
    cpp_int value = 1;
    {
        std::ifstream in(checkpoint);
        if (in) {
            std::string savedValue;
            if (!(in >> exponent >> savedValue)) {
                std::cerr << "Invalid powers checkpoint.\n";
                return 1;
            }
            try {
                value = cpp_int(savedValue);
            } catch (...) {
                std::cerr << "Invalid value in powers checkpoint.\n";
                return 1;
            }
            cpp_int expected = 1;
            for (unsigned long long i = 0; i < exponent; ++i) expected *= 2;
            if (expected != value) {
                std::cerr << "Powers checkpoint failed validation.\n";
                return 1;
            }
        }
    }

    unsigned long long generated = 0;
    cpp_int latest = value;
    unsigned long long latestExponent = exponent;

    for (unsigned long long i = 0; i < steps; ++i) {
        latest = value;
        latestExponent = exponent;
        std::cout << "2^" << exponent << " = " << value << '\n';
        value *= 2;
        ++exponent;
        ++generated;
    }

    {
        std::ofstream out(checkpoint + ".tmp");
        if (!out) {
            std::cerr << "Could not write powers checkpoint.\n";
            return 1;
        }
        out << exponent << '\n' << value << '\n';
        out.close();
        if (!out) {
            std::cerr << "Failed while writing powers checkpoint.\n";
            return 1;
        }
    }
    if (std::rename((checkpoint + ".tmp").c_str(), checkpoint.c_str()) != 0) {
        std::cerr << "Could not replace powers checkpoint.\n";
        return 1;
    }

    const std::string latestText = latest.convert_to<std::string>();
    {
        std::ofstream out(statusFile + ".tmp");
        if (!out) {
            std::cerr << "Could not write powers status.\n";
            return 1;
        }
        out << "{\n"
            << "  \"family\": \"powers\",\n"
            << "  \"name\": \"Powers of 2\",\n"
            << "  \"index\": " << latestExponent << ",\n"
            << "  \"value\": \"" << latestText << "\",\n"
            << "  \"digits\": " << latestText.size() << ",\n"
            << "  \"matches_found_this_run\": " << generated << ",\n"
            << "  \"updated_at_utc\": " << utc_now() << "\n"
            << "}\n";
        out.close();
        if (!out) {
            std::cerr << "Failed while writing powers status.\n";
            return 1;
        }
    }
    if (std::rename((statusFile + ".tmp").c_str(), statusFile.c_str()) != 0) {
        std::cerr << "Could not replace powers status.\n";
        return 1;
    }

    std::cout << "Saved 2^" << latestExponent << ". Next exponent: "
              << exponent << ".\n";
    return 0;
}
