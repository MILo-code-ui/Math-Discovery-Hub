
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

bool is_prime(uint64_t n) {
    if (n < 2) return false;
    if (n == 2 || n == 3) return true;
    if (n % 2 == 0 || n % 3 == 0) return false;

    for (uint64_t d = 5; d <= n / d; d += 6) {
        if (n % d == 0 || n % (d + 2) == 0) {
            return false;
        }
    }

    return true;
}

int main(int argc, char* argv[]) {
    const std::string checkpoint = "checkpoints/ap_primes.dat";
    const std::string status_file = "status/ap_primes.json";

    uint64_t steps = 25;

    if (argc > 1) {
        steps = std::strtoull(argv[1], nullptr, 10);
    }

    uint64_t current = 1;

    {
        std::ifstream input(checkpoint);
        if (input) input >> current;
    }

    std::vector<std::vector<uint64_t>> found;

    for (uint64_t i = 0; i < steps; ++i) {
        if (current > UINT64_MAX - 2) break;

        ++current;

        if (!is_prime(current)) continue;

        // Search for three-term progressions beginning at current.
        for (uint64_t difference = 1;
             difference <= (UINT64_MAX - current) / 2;
             ++difference) {

            uint64_t middle = current + difference;
            uint64_t last = current + 2 * difference;

            if (is_prime(middle) && is_prime(last)) {
                found.push_back({current, middle, last});

                std::cout << "PRIME PROGRESSION: "
                          << current << ", "
                          << middle << ", "
                          << last << '\n';

                // Keep the search bounded for each starting prime.
                if (found.size() >= 100) break;
            }

            // Avoid an excessively long inner search.
            if (difference >= 1000) break;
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
        output << "  \"family\": \"ap_primes\",\n";
        output << "  \"name\": \"Prime Arithmetic Progressions\",\n";
        output << "  \"index\": " << current << ",\n";
        output << "  \"value\": \"" << current << "\",\n";
        output << "  \"digits\": " << std::to_string(current).size() << ",\n";
        output << "  \"matches_found_this_run\": " << found.size() << ",\n";
        output << "  \"matches\": [";

        for (std::size_t i = 0; i < found.size(); ++i) {
            if (i) output << ", ";

            output << "["
                   << found[i][0] << ", "
                   << found[i][1] << ", "
                   << found[i][2] << "]";
        }

        output << "],\n";
        output << "  \"updated_at_utc\": "
               << static_cast<unsigned long long>(std::time(nullptr))
               << "\n";
        output << "}\n";
    }

    std::cout << "\nPrime progression search complete.\n";
    std::cout << "Checked starting values through: " << current << '\n';
    std::cout << "Progressions found: " << found.size() << '\n';

    return 0;
}
