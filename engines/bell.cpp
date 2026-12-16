
#include <boost/multiprecision/cpp_int.hpp>

#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using boost::multiprecision::cpp_int;

int main(int argc, char* argv[]) {
    const std::string checkpoint = "checkpoints/bell.dat";
    const std::string status_file = "status/bell.json";

    unsigned int steps = 25;

    if (argc > 1) {
        steps = static_cast<unsigned int>(
            std::strtoul(argv[1], nullptr, 10)
        );
    }

    unsigned int n = 0;
    cpp_int previous = 1;
    cpp_int current = 1;

    // Restore the previous checkpoint.
    {
        std::ifstream input(checkpoint);

        if (input) {
            input >> n;
            input >> previous;
            input >> current;
        }
    }

    std::vector<cpp_int> found;

    for (unsigned int step = 0; step < steps; ++step) {
        if (n == 0) {
            found.push_back(current);
            std::cout << "BELL NUMBER B(0): " << current << '\n';
            ++n;
            continue;
        }

        // Bell triangle:
        // B(n+1) = sum of the entries in the current row.
        cpp_int next = 0;
        cpp_int row_first = current;

        for (unsigned int k = 0; k < n; ++k) {
            next += row_first;
            row_first = previous;
        }

        // Use the Bell-number recurrence:
        // B(n+1) = sum(C(n,k) * B(k)).
        // The triangle is stored directly below.
        std::vector<cpp_int> row(n + 1);
        row[0] = current;

        // Generate the next Bell number with the recurrence.
        cpp_int binomial = 1;
        cpp_int bell_next = 0;

        // This implementation keeps the last Bell numbers in memory.
        // The recurrence is calculated from the stored sequence.
        static std::vector<cpp_int> bell = {cpp_int(1)};

        if (bell.size() <= n) {
            bell.push_back(current);
        }

        for (unsigned int k = 0; k <= n; ++k) {
            if (k > 0) {
                binomial *= (n + 1 - k);
                binomial /= k;
            }

            bell_next += binomial * bell[k];
        }

        previous = current;
        current = bell_next;
        bell.push_back(current);

        ++n;

        found.push_back(current);

        std::cout << "NEW BELL NUMBER B("
                  << n << "): " << current << '\n';
    }

    {
        std::ofstream output(checkpoint);

        if (!output) {
            std::cerr << "Could not save checkpoint.\n";
            return 1;
        }

        output << n << '\n';
        output << previous << '\n';
        output << current << '\n';
    }

    {
        std::ofstream output(status_file);

        if (!output) {
            std::cerr << "Could not write status file.\n";
            return 1;
        }

        output << "{\n";
        output << "  \"family\": \"bell\",\n";
        output << "  \"name\": \"Bell Numbers\",\n";
        output << "  \"index\": " << n << ",\n";
        output << "  \"value\": \"" << current << "\",\n";
        output << "  \"digits\": " << current.str().size() << ",\n";
        output << "  \"matches_found_this_run\": " << found.size() << ",\n";
        output << "  \"updated_at_utc\": "
               << static_cast<unsigned long long>(std::time(nullptr))
               << "\n";
        output << "}\n";
    }

    std::cout << "\nBell-number search complete.\n";
    std::cout << "Current index: " << n << '\n';
    std::cout << "Current Bell number: " << current << '\n';

    return 0;
}
