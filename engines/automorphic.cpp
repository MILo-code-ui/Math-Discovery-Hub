
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

bool is_automorphic(uint64_t n) {
    uint64_t square = n * n;
    uint64_t divisor = 10;

    uint64_t temp = n;
    while (temp >= 10) {
        temp /= 10;
        if (divisor > std::numeric_limits<uint64_t>::max() / 10) {
            return false;
        }
        divisor *= 10;
    }

    return square % divisor == n;
}

int main(int argc, char* argv[]) {
    const std::string checkpoint = "checkpoints/automorphic.dat";
    const std::string status_file = "status/automorphic.json";

    uint64_t steps = 25;

    if (argc > 1) {
        steps = std::strtoull(argv[1], nullptr, 10);
    }

    uint64_t current = 0;

    {
        std::ifstream input(checkpoint);
        if (input) input >> current;
    }

    std::vector<uint64_t> found;

    for (uint64_t i = 0; i < steps; ++i) {
        if (current == std::numeric_limits<uint64_t>::max()) break;

        ++current;

        // Avoid overflow when calculating the square.
        if (current > std::numeric_limits<uint64_t>::max() / current) {
            break;
        }

        if (is_automorphic(current)) {
            found.push_back(current);
            std::cout << "NEW AUTOMORPHIC NUMBER: "
                      << current << '\n';
        }
    }

    {
        std::ofstream output(checkpoint);
        if (!output) {
            std::cerr << "Could not save checkpoint.\n";
            return 1;
        }
        output << current << '\n';
    }

    {
        std::ofstream output(status_file);
        if (!output) {
            std::cerr << "Could not write status file.\n";
            return 1;
        }

        output << "{\n";
        output << "  \"family\": \"automorphic\",\n";
        output << "  \"name\": \"Automorphic Numbers\",\n";
        output << "  \"index\": " << current << ",\n";
        output << "  \"value\": \"" << current << "\",\n";
        output << "  \"digits\": " << std::to_string(current).size() << ",\n";
        output << "  \"matches_found_this_run\": " << found.size() << ",\n";
        output << "  \"matches\": [";

        for (std::size_t i = 0; i < found.size(); ++i) {
            if (i > 0) output << ", ";
            output << "\"" << found[i] << "\"";
        }

        output << "],\n";
        output << "  \"updated_at_utc\": "
               << static_cast<unsigned long long>(std::time(nullptr))
               << "\n";
        output << "}\n";
    }

    std::cout << "\nAutomorphic-number search complete.\n";
    std::cout << "Checked through: " << current << '\n';
    std::cout << "Found this run: " << found.size() << '\n';

    return 0;
}
