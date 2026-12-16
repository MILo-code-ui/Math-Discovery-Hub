
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

uint64_t proper_divisor_sum(uint64_t n) {
    if (n <= 1) {
        return 0;
    }

    uint64_t sum = 1;

    for (uint64_t d = 2; d <= n / d; ++d) {
        if (n % d == 0) {
            uint64_t other = n / d;

            if (sum > std::numeric_limits<uint64_t>::max() - d) {
                return std::numeric_limits<uint64_t>::max();
            }
            sum += d;

            if (other != d) {
                if (sum > std::numeric_limits<uint64_t>::max() - other) {
                    return std::numeric_limits<uint64_t>::max();
                }
                sum += other;
            }
        }
    }

    return sum;
}

int main(int argc, char* argv[]) {
    const std::string checkpoint = "checkpoints/amicable.dat";
    const std::string status_file = "status/amicable.json";

    uint64_t steps = 25;

    if (argc > 1) {
        steps = std::strtoull(argv[1], nullptr, 10);
    }

    uint64_t current = 0;

    {
        std::ifstream input(checkpoint);
        if (input) {
            input >> current;
        }
    }

    std::vector<std::pair<uint64_t, uint64_t>> found;

    for (uint64_t i = 0; i < steps; ++i) {
        if (current == std::numeric_limits<uint64_t>::max()) {
            break;
        }

        ++current;

        uint64_t partner = proper_divisor_sum(current);

        if (partner <= current || partner == std::numeric_limits<uint64_t>::max()) {
            continue;
        }

        uint64_t partner_sum = proper_divisor_sum(partner);

        if (partner_sum == current) {
            found.emplace_back(current, partner);

            std::cout << "NEW AMICABLE PAIR: "
                      << current << " and " << partner << '\n';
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
        output << "  \"family\": \"amicable\",\n";
        output << "  \"name\": \"Amicable Numbers\",\n";
        output << "  \"index\": " << current << ",\n";
        output << "  \"value\": \"" << current << "\",\n";
        output << "  \"digits\": " << std::to_string(current).size() << ",\n";
        output << "  \"pairs_found_this_run\": " << found.size() << ",\n";
        output << "  \"matches\": [";

        for (std::size_t i = 0; i < found.size(); ++i) {
            if (i > 0) {
                output << ", ";
            }

            output << "[\"" << found[i].first
                   << "\", \"" << found[i].second << "\"]";
        }

        output << "],\n";
        output << "  \"updated_at_utc\": "
               << static_cast<unsigned long long>(std::time(nullptr))
               << "\n";
        output << "}\n";
    }

    std::cout << "\nAmicable-number search complete.\n";
    std::cout << "Checked through: " << current << '\n';
    std::cout << "Pairs found this run: " << found.size() << '\n';

    return 0;
}
