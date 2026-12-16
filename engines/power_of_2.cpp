
#include <iostream>
#include <fstream>
#include <string>
#include <filesystem>
#include <chrono>
#include <ctime>
#include <boost/multiprecision/cpp_int.hpp>

using namespace std;
using boost::multiprecision::cpp_int;
namespace fs = std::filesystem;

const string CHECKPOINT = "checkpoints/power_of_2.dat";
const string STATUS = "status/power_of_2.json";

string current_time() {
    auto now = chrono::system_clock::now();
    time_t time = chrono::system_clock::to_time_t(now);

    tm utc{};
#ifdef _WIN32
    gmtime_s(&utc, &time);
#else
    gmtime_r(&time, &utc);
#endif

    char buffer[40];
    strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%SZ", &utc);
    return buffer;
}

int main(int argc, char* argv[]) {
    fs::create_directories("checkpoints");
    fs::create_directories("status");

    unsigned long long steps = 25;

    if (argc > 1) {
        try {
            steps = stoull(argv[1]);
        } catch (...) {
            cerr << "Invalid step count.\n";
            return 1;
        }
    }

    cpp_int exponent = 0;
    cpp_int value = 1;
    cpp_int latest = 1;
    unsigned long long total_generated = 0;

    // Restore previous progress.
    ifstream input(CHECKPOINT);

    if (input) {
        string saved_exponent, saved_value, saved_latest;
        input >> saved_exponent >> saved_value
              >> saved_latest >> total_generated;

        try {
            exponent = cpp_int(saved_exponent);
            value = cpp_int(saved_value);
            latest = cpp_int(saved_latest);
        } catch (...) {
            cerr << "Checkpoint is invalid.\n";
            return 1;
        }
    }

    // Generate the next powers of 2.
    for (unsigned long long i = 0; i < steps; i++) {
        latest = value;

        cout << "2^" << exponent << " = " << value << '\n';

        value *= 2;
        exponent++;
        total_generated++;
    }

    // Save progress.
    {
        ofstream output(CHECKPOINT + ".tmp");

        if (!output) {
            cerr << "Could not write checkpoint.\n";
            return 1;
        }

        output << exponent << '\n'
               << value << '\n'
               << latest << '\n'
               << total_generated << '\n';
    }

    fs::rename(CHECKPOINT + ".tmp", CHECKPOINT);

    // Save dashboard status.
    ofstream status(STATUS);

    if (!status) {
        cerr << "Could not write status file.\n";
        return 1;
    }

    string latest_text = latest.convert_to<string>();

    status << "{\n"
           << "  \"index\": \"" << exponent << "\",\n"
           << "  \"value\": \"" << latest_text << "\",\n"
           << "  \"digits\": " << latest_text.size() << ",\n"
           << "  \"total_generated\": " << total_generated << ",\n"
           << "  \"updated_at_utc\": \"" << current_time() << "\"\n"
           << "}\n";

    cout << "\nPower of 2 engine completed its batch.\n";
    cout << "Next exponent: " << exponent << '\n';
    cout << "Total generated: " << total_generated << '\n';

    return 0;
}
