#include <iostream>
#include <sys/statvfs.h>
#include <iomanip>
using namespace std;

int main() {
    struct statvfs disk;

    if (statvfs("/", &disk) != 0) {
        cout << "Error reading disk information!" << endl;
        return 1;
    }

    unsigned long long total =
        disk.f_blocks * disk.f_frsize;

    unsigned long long free =
        disk.f_bavail * disk.f_frsize;

    unsigned long long used = total -
        (disk.f_bfree * disk.f_frsize);

    double totalGB = total / (1024.0 * 1024 * 1024);
    double usedGB = used / (1024.0 * 1024 * 1024);
    double freeGB = free / (1024.0 * 1024 * 1024);

    cout << "\n===== LINUX DISK SPACE ANALYZER =====\n";

    cout << fixed << setprecision(2);

    cout << "\nTotal Storage     : " << totalGB << " GB";
    cout << "\nUsed Storage      : " << usedGB << " GB";
    cout << "\nAvailable Storage : " << freeGB << " GB";

    double percentage = (used * 100.0) / total;

    cout << "\nUsage Percentage  : " << percentage << "%\n";

    return 0;
}
