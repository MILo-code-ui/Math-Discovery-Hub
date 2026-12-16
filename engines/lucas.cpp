
#include <boost/multiprecision/cpp_int.hpp>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <limits>

using namespace std;
using boost::multiprecision::cpp_int;

int main(int argc, char* argv[]) {

    const string ID = "lucas";
    const string NAME = "Lucas numbers";

    // Default: process 25 terms per run.
    uint64_t steps = 25;

    if (argc > 1) {
        try {
            steps = stoull(argv[1]);
        } catch (...) {
            cerr << "Invalid step count.\n";
            return 1;
        }
    }

    if (steps == 0) {
        cerr << "Step count must be greater than zero.\n";
        return 1;
    }

    // Create output folders.
    filesystem::create_directories("checkpoints");
    filesystem::create_directories("status");

    const string checkpoint =
        "checkpoints/" + ID + ".dat";

    const string temporary_checkpoint =
        checkpoint + ".tmp";

    // Lucas sequence:
    // L(0) = 2
    // L(1) = 1
    // L(n) = L(n-1) + L(n-2)
    //
    // a = L(index)
    // b = L(index + 1)

    uint64_t index = 0;

    cpp_int a = 2;
    cpp_int b = 1;
    cpp_int latest = 2;

    // Restore previous progress.
    {
        ifstream input(checkpoint);

        if (input) {
            if (!(input >> index >> a >> b >> latest)) {
                cerr << "Checkpoint is corrupted.\n";
                return 1;
            }
        }
    }

    cout << "Lucas engine started.\n";
    cout << "Starting sequence index: "
         << index << "\n";

    uint64_t processed = 0;

    // Generate Lucas numbers.
    while (processed < steps) {

        latest = a;

        cout << "LUCAS NUMBER FOUND: "
             << latest << "\n";

        cpp_int next = a + b;

        a = b;
        b = next;

        if (index == numeric_limits<uint64_t>::max()) {
            cerr << "Sequence index limit reached.\n";
            return 1;
        }

        ++index;
        ++processed;
    }

    // Convert latest result to decimal.
    string value = latest.convert_to<string>();

    size_t digits = value.size();

    // Save checkpoint to a temporary file first.
    {
        ofstream output(temporary_checkpoint);

        if (!output) {
            cerr << "Could not create checkpoint.\n";
            return 1;
        }

        output << index << "\n";
        output << a << "\n";
        output << b << "\n";
        output << latest << "\n";

        output.close();

        if (!output) {
            cerr << "Could not write checkpoint.\n";
            return 1;
        }
    }

    // Replace the previous checkpoint.
    if (rename(
        temporary_checkpoint.c_str(),
        checkpoint.c_str()
    ) != 0) {
        cerr << "Could not replace checkpoint.\n";
        return 1;
    }

    // Write dashboard status.
    const string status_file =
        "status/" + ID + ".json";

    {
        ofstream output(status_file);

        if (!output) {
            cerr << "Could not create status file.\n";
            return 1;
        }

        output << "{\n";

        output << "  \"family\": \""
               << ID << "\",\n";

        output << "  \"name\": \""
               << NAME << "\",\n";

        output << "  \"index\": "
               << index << ",\n";

        output << "  \"value\": \""
               << value << "\",\n";

        output << "  \"digits\": "
               << digits << ",\n";

        output << "  \"note\": "
               << "\"Exact Lucas number using arbitrary-precision integers.\",\n";

        output << "  \"updated_at_utc\": "
               << static_cast<unsigned long long>(time(nullptr))
               << "\n";

        output << "}\n";

        output.close();

        if (!output) {
            cerr << "Could not write status file.\n";
            return 1;
        }
    }

    cout << "\nSearch complete!\n";

    cout << "Terms processed: "
         << processed << "\n";

    cout << "Current sequence index: "
         << index << "\n";

    cout << "Latest Lucas number: "
         << latest << "\n";

    cout << "Digits: "
         << digits << "\n";

    return 0;
}
