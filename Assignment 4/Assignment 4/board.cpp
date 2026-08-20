#include <iostream>
#include <vector>
#include <unistd.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <signal.h>
#include <iomanip>
#include <algorithm>

using namespace std;

int *g_layout;
int *p_status;
int total_cnt;
int ack_fd;

void render_screen() {
    cout << "\033[2J\033[1;1H"; 

    for (int i = 0; i < total_cnt; i++) {
        if (p_status[i] == 100) {
            cout << (char)('A' + i) << " ";
        }
    }
    cout << "\n";

    for (int r = 9; r >= 0; r--) {
        for (int z = 0; z < 10; z++) cout << "+---";
        cout << "+\n";

        vector<int> row_idx;
        int base = r * 10 + 1;
        for (int c = 0; c < 10; c++) row_idx.push_back(base + c);

        if (r % 2 != 0) {
            reverse(row_idx.begin(), row_idx.end());
        }

        cout << "|";
        for (int v : row_idx) {
            string mark = "";
            for (int j = 0; j < total_cnt; j++) {
                if (p_status[j] == v) {
                    mark += (char)('A' + j);
                    break;
                }
            }

            if (mark.empty()) {
                cout << setw(3) << v << "|";
            } else {
                cout << " " << mark << " |";
            }
        }

        vector<int> sorted = row_idx;
        sort(sorted.begin(), sorted.end());
        
        cout << "    "; 
        for (int v : sorted) {
            if (g_layout[v] != 0) {
                int end_pt = v + g_layout[v];
                if (g_layout[v] > 0)
                    cout << "L(" << v << " -> " << end_pt << ") ";
                else
                    cout << "S(" << v << " -> " << end_pt << ") ";
            }
        }
        cout << "\n";
    }
    
    for (int z = 0; z < 10; z++) cout << "+---";
    cout << "+\n";

    for (int i = 0; i < total_cnt; i++) {
        if (p_status[i] == 0) {
            cout << (char)('A' + i) << " ";
        }
    }
    cout << "\n";
}

void sig_update(int s) {
    render_screen();
    dprintf(ack_fd, "ACK\n");
}

int main(int argc, char *argv[]) {
    if (argc != 5) return 1;

    total_cnt = atoi(argv[1]);
    int key1 = atoi(argv[2]);
    int key2 = atoi(argv[3]);
    ack_fd = atoi(argv[4]);

    g_layout = (int *)shmat(key1, nullptr, 0);
    p_status = (int *)shmat(key2, nullptr, 0);

    dprintf(ack_fd, "%d\n", getpid());

    signal(SIGUSR1, sig_update);

    usleep(100000);
    render_screen();
    dprintf(ack_fd, "ACK\n");

    for (;;) pause();
    return 0;
}