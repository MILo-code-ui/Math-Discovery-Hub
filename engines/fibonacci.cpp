
#include <boost/multiprecision/cpp_int.hpp>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <ctime>
#include <cstdio>

using namespace std;
using boost::multiprecision::cpp_int;

int main(int argc, char* argv[]) {

    const string ID = "fibonacci";
    const string NAME = "Fibonacci numbers";

    // Number of sequence terms to process in this run.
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

    // Create required directories.
    filesystem::create_directories("checkpoints");
    filesystem::create_directories("status");

    const string checkpoint =
        "checkpoints/" + ID + ".dat";

    const string temporary_checkpoint =
        checkpoint + ".tmp";

    // Fibonacci state:
    // a = F(index)
    // b = F(index + 1)
    uint64_t index = 0;

    cpp_int a = 0;
    cpp_int b = 1;
    cpp_int latest = 0;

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

    cout << "Fibonacci engine started.\n";
    cout << "Starting sequence index: "
         << index << "\n";

    uint64_t processed = 0;

    // Generate Fibonacci numbers.
    while (processed < steps) {

        if (index >= 1) {

            latest = a;

            cout << "FIBONACCI NUMBER FOUND: "
                 << a << "\n";
        }

        cpp_int next = a + b;

        a = b;
        b = next;

        ++index;
        ++processed;
    }

    // Save checkpoint safely.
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

    if (rename(
        temporary_checkpoint.c_str(),
        checkpoint.c_str()
    ) != 0) {
        cerr << "Could not replace checkpoint.\n";
        return 1;
    }

    // Convert latest result to a decimal string.
    string value = latest.convert_to<string>();

    // Count decimal digits.
    size_t digits = value.size();

    // Save dashboard status.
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
               << "\"Exact Fibonacci number using arbitrary-precision integers.\",\n";

        output << "  \"updated_at_utc\": "
               << static_cast<unsigned long long>(time(nullptr))
               << "\n";

        output << "}\n";
    }

    cout << "\nSearch complete!\n";

    cout << "Terms processed: "
         << processed << "\n";

    cout << "Current sequence index: "
         << index << "\n";

    cout << "Latest Fibonacci number: "
         << latest << "\n";

    cout << "Digits: "
         << digits << "\n";

    return 0;
}
