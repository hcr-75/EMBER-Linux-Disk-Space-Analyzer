#include <iostream>
#include <filesystem>
#include <vector>
#include <algorithm>
#include <iomanip>
#include <system_error>

using namespace std;
namespace fs = filesystem;

int main() {
    string folder;

    cout << "Enter folder path: ";
    getline(cin, folder);

    error_code ec;

    if (!fs::exists(folder, ec) || ec ||
        !fs::is_directory(folder, ec) || ec) {
        cout << "Error: Invalid folder path!\n";
        return 1;
    }

    unsigned long long totalSize = 0;
    vector<pair<unsigned long long, string>> files;

    fs::recursive_directory_iterator it(folder, ec);
    fs::recursive_directory_iterator end;

    if (ec) {
        cout << "Error: Cannot access folder. "
             << "Permission denied or folder unavailable.\n";
        return 1;
    }

    bool scanError = false;

    while (it != end) {
        const auto& entry = *it;

        error_code fileError;

        if (entry.is_regular_file(fileError) && !fileError) {
            unsigned long long size = entry.file_size(fileError);

            if (!fileError) {
                totalSize += size;

                files.push_back({
                    size,
                    entry.path().string()
                });
            }
        }

        error_code incrementError;
        it.increment(incrementError);

        if (incrementError) {
            scanError = true;
            incrementError.clear();
        }
    }

    sort(files.begin(), files.end(),
         [](const auto& a, const auto& b) {
             return a.first > b.first;
         });

    double sizeMB = totalSize / (1024.0 * 1024);

    cout << fixed << setprecision(2);

    cout << "\n===== DIRECTORY ANALYSIS =====\n";
    cout << "Folder: " << folder << endl;
    cout << "Total Folder Size: " << sizeMB << " MB\n";

    if (scanError) {
        cout << "Warning: Some directories could not be scanned.\n";
    }

    cout << "\n===== TOP 5 LARGEST FILES =====\n";

    int count = min(5, (int)files.size());

    if (count == 0) {
        cout << "No accessible files found.\n";
    }

    for (int i = 0; i < count; i++) {
        cout << i + 1 << ". "
             << files[i].second
             << " - "
             << files[i].first / (1024.0 * 1024)
             << " MB\n";
    }

    return 0;
}
