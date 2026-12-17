#define _GNU_SOURCE

#include <iostream>
#include <fstream>
#include <sys/fanotify.h>
#include <fcntl.h>
#include <unistd.h>
#include <ctime>
#include <cstdio>
#include <cstring>
#include <limits.h>

using namespace std;

int main(int argc, char* argv[]) {

    if (argc != 2) {
        cout << "Usage: sudo ./file_open_monitor <directory>\n";
        return 1;
    }

    string folder = argv[1];

    int fd = fanotify_init(
        FAN_CLOEXEC | FAN_CLASS_NOTIF,
        O_RDONLY | O_LARGEFILE
    );

    if (fd == -1) {
        perror("fanotify_init");
        return 1;
    }

    int result = fanotify_mark(
        fd,
        FAN_MARK_ADD,
        FAN_OPEN | FAN_EVENT_ON_CHILD,
        AT_FDCWD,
        folder.c_str()
    );

    if (result == -1) {
        perror("fanotify_mark");
        close(fd);
        return 1;
    }

    ofstream log("open_activity_log.txt", ios::app);

    if (!log) {
        cerr << "Cannot create log file.\n";
        close(fd);
        return 1;
    }

    cout << "\nFile Opening Monitor Started!\n";
    cout << "Monitoring directory: " << folder << endl;
    cout << "Press Ctrl+C to stop.\n\n";

    char buffer[4096];

    while (true) {

        ssize_t length = read(fd, buffer, sizeof(buffer));

        if (length < 0) {
            perror("read");
            break;
        }

        struct fanotify_event_metadata* metadata =
            (struct fanotify_event_metadata*)buffer;

        while (FAN_EVENT_OK(metadata, length)) {

            if (metadata->vers != FANOTIFY_METADATA_VERSION) {
                cerr << "Metadata version mismatch.\n";
                break;
            }

            if (metadata->mask & FAN_OPEN) {

                char path[PATH_MAX];
                char procPath[64];

                snprintf(
                    procPath,
                    sizeof(procPath),
                    "/proc/self/fd/%d",
                    metadata->fd
                );

                ssize_t size = readlink(
                    procPath,
                    path,
                    sizeof(path) - 1
                );

                if (size >= 0) {

                    path[size] = '\0';

                    time_t now = time(nullptr);
                    char timestamp[30];

                    strftime(
                        timestamp,
                        sizeof(timestamp),
                        "%Y-%m-%d %H:%M:%S",
                        localtime(&now)
                    );

                    string record =
                        string(timestamp) +
                        " | FILE OPENED | " + path;

                    cout << record << endl;

                    log << record << endl;
                    log.flush();
                }
            }

            if (metadata->fd >= 0) {
                close(metadata->fd);
            }

            metadata = FAN_EVENT_NEXT(metadata, length);
        }
    }

    close(fd);

    return 0;
}
