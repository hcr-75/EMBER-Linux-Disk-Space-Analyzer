#include <iostream>
#include <fstream>
#include <sys/inotify.h>
#include <unistd.h>
#include <ctime>
#include <limits.h>
#include <cstdio>

using namespace std;

int main() {

    string folder;

    cout << "Enter directory to monitor: ";
    getline(cin, folder);

    int fd = inotify_init();

    if (fd < 0) {
        perror("inotify_init");
        return 1;
    }

    int watch = inotify_add_watch(
        fd, folder.c_str(),
        IN_CREATE | IN_MODIFY | IN_DELETE |
        IN_MOVED_FROM | IN_MOVED_TO
    );

    if (watch < 0) {
        perror("inotify_add_watch");
        close(fd);
        return 1;
    }

    ofstream log("activity_log.txt", ios::app);

    if (!log) {
        cerr << "Unable to create log file.\n";
        inotify_rm_watch(fd, watch);
        close(fd);
        return 1;
    }

    cout << "\nMonitoring started: " << folder << endl;
    cout << "Press Ctrl+C to stop monitoring.\n\n";

    char buffer[4096];

    while (true) {

        int length = read(fd, buffer, sizeof(buffer));

        if (length < 0) {
            perror("read");
            break;
        }

        int i = 0;

        while (i < length) {

            struct inotify_event *event =
                (struct inotify_event *)&buffer[i];

            string action;

            if (event->mask & IN_CREATE)
                action = "FILE CREATED";

            else if (event->mask & IN_MODIFY)
                action = "FILE MODIFIED";

            else if (event->mask & IN_DELETE)
                action = "FILE DELETED";

            else if (event->mask & IN_MOVED_FROM)
                action = "FILE MOVED OUT";

            else if (event->mask & IN_MOVED_TO)
                action = "FILE MOVED IN";

            if (!action.empty()) {

                time_t now = time(nullptr);

                char timestamp[30];

                strftime(timestamp, sizeof(timestamp),
                         "%Y-%m-%d %H:%M:%S",
                         localtime(&now));

                string filename = event->len ?
                                  event->name : "Unknown";

                string record = string(timestamp) + " | " +
                                action + " | " + filename;

                cout << record << endl;

                log << record << endl;
                log.flush();
            }

            i += sizeof(struct inotify_event) + event->len;
        }
    }

    inotify_rm_watch(fd, watch);
    close(fd);

    log.close();

    return 0;
}
