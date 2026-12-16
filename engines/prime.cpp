
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <string>

using namespace std;

using u64 = uint64_t;
using u128 = __uint128_t;

// Multiply safely without overflowing uint64_t.
u64 multiply_mod(u64 a, u64 b, u64 mod) {
    return static_cast<u64>((u128)a * b % mod);
}

// Calculate (base ^ exponent) % mod.
u64 power_mod(u64 base, u64 exponent, u64 mod) {
    u64 result = 1;

    while (exponent > 0) {
        if (exponent & 1)
            result = multiply_mod(result, base, mod);

        base = multiply_mod(base, base, mod);
        exponent >>= 1;
    }

    return result;
}

// Deterministic Miller-Rabin primality test for uint64_t.
bool is_prime(u64 n) {
    if (n < 2)
        return false;

    const u64 small_primes[] = {
        2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37
    };

    for (u64 p : small_primes) {
        if (n % p == 0)
            return n == p;
    }

    u64 d = n - 1;
    int s = 0;

    while ((d & 1) == 0) {
        d >>= 1;
        ++s;
    }

    const u64 bases[] = {
        2ULL,
        325ULL,
        9375ULL,
        28178ULL,
        450775ULL,
        9780504ULL,
        1795265022ULL
    };

    for (u64 base : bases) {
        if (base % n == 0)
            continue;

        u64 x = power_mod(base % n, d, n);

        if (x == 1 || x == n - 1)
            continue;

        bool passed = false;

        for (int r = 1; r < s; ++r) {
            x = multiply_mod(x, x, n);

            if (x == n - 1) {
                passed = true;
                break;
            }
        }

        if (!passed)
            return false;
    }

    return true;
}

int main(int argc, char* argv[]) {

    const string ID = "prime";
    const string NAME = "Prime numbers";

    // Default: check 25 candidates per run.
    u64 steps = 25;

    if (argc > 1) {
        steps = strtoull(argv[1], nullptr, 10);
    }

    // Create output folders.
    system("mkdir -p checkpoints status");

    // Restore previous progress.
    const string checkpoint =
        "checkpoints/" + ID + ".dat";

    u64 next_candidate = 2;
    u64 latest_prime = 0;
    u64 total_checked = 0;

    {
        ifstream input(checkpoint);

        if (input) {
            input >> next_candidate
                  >> latest_prime
                  >> total_checked;
        }
    }

    if (next_candidate < 2)
        next_candidate = 2;

    cout << "Prime engine started\n";
    cout << "Starting candidate: "
         << next_candidate << "\n";

    // Search consecutive candidates.
    for (u64 i = 0; i < steps; ++i) {

        const u64 candidate = next_candidate;

        if (is_prime(candidate)) {

            latest_prime = candidate;

            cout << "NEW PRIME FOUND: "
                 << candidate << "\n";
        }

        ++total_checked;

        // Avoid unsigned integer overflow.
        if (next_candidate == UINT64_MAX) {
            cout << "Reached uint64_t search limit.\n";
            break;
        }

        ++next_candidate;
    }

    // Save progress.
    {
        ofstream output(checkpoint);

        if (!output) {
            cerr << "Could not save checkpoint.\n";
            return 1;
        }

        output << next_candidate << "\n"
               << latest_prime << "\n"
               << total_checked << "\n";
    }

    // Save dashboard information.
    const string status_file =
        "status/" + ID + ".json";

    {
        ofstream output(status_file);

        if (!output) {
            cerr << "Could not save status file.\n";
            return 1;
        }

        output << "{\n";
        output << "  \"family\": \"prime\",\n";
        output << "  \"name\": \"Prime numbers\",\n";
        output << "  \"index\": " << total_checked << ",\n";
        output << "  \"value\": \"" << latest_prime << "\",\n";
        output << "  \"digits\": "
               << (latest_prime == 0
                   ? 0
                   : to_string(latest_prime).size())
               << ",\n";

        output << "  \"match_at_last_step\": "
               << (latest_prime != 0 ? "true" : "false")
               << ",\n";

        output << "  \"note\": "
               << "\"Latest prime discovered; deterministic "
                  "Miller-Rabin for uint64_t.\",\n";

        output << "  \"updated_at_utc\": "
               << static_cast<unsigned long long>(time(nullptr))
               << "\n";

        output << "}\n";
    }

    cout << "\nSearch complete!\n";
    cout << "Candidates checked: "
         << total_checked << "\n";

    cout << "Latest prime: "
         << latest_prime << "\n";

    cout << "Next candidate: "
         << next_candidate << "\n";

    return 0;
}
