
#include <boost/multiprecision/cpp_int.hpp>

#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

using boost::multiprecision::cpp_int;

// Calculate the sum of all proper divisors of n.
cpp_int proper_divisor_sum(uint64_t n) {
    if (n <= 1) {
        return 0;
    }

    cpp_int sum = 1;

    for (uint64_t d = 2; d <= n / d; ++d) {
        if (n % d == 0) {
            sum += d;

            uint64_t other = n / d;

            if (other != d) {
                sum += other;
            }
        }
    }

    return sum;
}

int main(int argc, char* argv[]) {
    const std::string id = "abundant";
    const std::string checkpoint = "checkpoints/abundant.dat";
    const std::string status_file = "status/abundant.json";

    uint64_t steps = 25;

    if (argc > 1) {
        steps = std::strtoull(argv[1], nullptr, 10);
    }

    // Restore the previous search position.
    uint64_t current = 0;

    {
        std::ifstream input(checkpoint);

        if (input) {
            input >> current;
        }
    }

    uint64_t last_checked = current;
    bool last_was_abundant = false;

    std::vector<uint64_t> found;

    for (uint64_t i = 0; i < steps; ++i) {
        if (current == std::numeric_limits<uint64_t>::max()) {
            break;
        }

        ++current;

        cpp_int sum = proper_divisor_sum(current);

        bool abundant = sum > current;

        last_checked = current;
        last_was_abundant = abundant;

        if (abundant) {
            found.push_back(current);

            std::cout << "NEW ABUNDANT NUMBER: "
                      << current << '\n';
        }
    }

    // Save progress.
    {
        std::ofstream output(checkpoint);

        if (!output) {
            std::cerr << "Could not save checkpoint.\n";
            return 1;
        }

        output << current << '\n';
    }

    // Write dashboard status.
    {
        std::ofstream output(status_file);

        if (!output) {
            std::cerr << "Could not write status file.\n";
            return 1;
        }

        output << "{\n";
        output << "  \"family\": \"abundant\",\n";
        output << "  \"name\": \"Abundant Numbers\",\n";
        output << "  \"index\": " << current << ",\n";
        output << "  \"value\": \"" << last_checked << "\",\n";
        output << "  \"digits\": "
               << std::to_string(last_checked).size() << ",\n";
        output << "  \"match_at_last_step\": "
               << (last_was_abundant ? "true" : "false") << ",\n";

        output << "  \"matches\": [";

        for (std::size_t i = 0; i < found.size(); ++i) {
            if (i > 0) {
                output << ", ";
            }

            output << "\"" << found[i] << "\"";
        }

        output << "],\n";

        output << "  \"updated_at_utc\": "
               << static_cast<unsigned long long>(std::time(nullptr))
               << "\n";

        output << "}\n";
    }

    std::cout << "\nAbundant-number search complete.\n";
    std::cout << "Checked through: " << last_checked << '\n';
    std::cout << "Found this run: " << found.size() << '\n';

    return 0;
}
