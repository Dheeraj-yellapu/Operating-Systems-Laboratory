#include <iostream>
#include <fstream>
#include <unistd.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <signal.h>
#include <string>
#include <cstring>

using namespace std;

int mem_id_grid = -1;
int mem_id_state = -1;

void sys_cleanup() {
    if (mem_id_grid != -1) shmctl(mem_id_grid, IPC_RMID, nullptr);
    if (mem_id_state != -1) shmctl(mem_id_state, IPC_RMID, nullptr);
}

string pipe_read_str(int fd) {
    string out = "";
    char b;
    while (read(fd, &b, 1) > 0) {
        if (b == '\n') break;
        out += b;
    }
    return out;
}

int main(int argc, char *argv[]) {
    if (argc != 2) return 1;
    int ply_limit = atoi(argv[1]);

    mem_id_grid = shmget(IPC_PRIVATE, 101 * sizeof(int), IPC_CREAT | 0666);
    mem_id_state = shmget(IPC_PRIVATE, (ply_limit + 1) * sizeof(int), IPC_CREAT | 0666);

    int *grid_ptr = (int *)shmat(mem_id_grid, nullptr, 0);
    int *state_ptr = (int *)shmat(mem_id_state, nullptr, 0);

    for (int k = 0; k <= 100; k++) grid_ptr[k] = 0;

    ifstream fs("ludo.txt");
    if (fs) {
        char k;
        int x, y;
        while (fs >> k) {
            if (k == 'E') break;
            fs >> x >> y;
            if (x >= 1 && x <= 100) grid_ptr[x] = y - x;
        }
        fs.close();
    }

    for (int k = 0; k < ply_limit; k++) state_ptr[k] = 0;
    state_ptr[ply_limit] = ply_limit;

    shmdt(grid_ptr);
    shmdt(state_ptr);

    int ipc_ch[2];
    if (pipe(ipc_ch) == -1) return 1;

    pid_t brd_proc = fork();
    if (brd_proc == 0) {
        close(ipc_ch[0]);
        execlp("xterm", "xterm", "-T", "Board", "-fs", "11", 
               "-geometry", "110x35+50+50", "-bg", "#003300", "-fg", "white", "-e", "./board", 
               to_string(ply_limit).c_str(), to_string(mem_id_grid).c_str(), 
               to_string(mem_id_state).c_str(), to_string(ipc_ch[1]).c_str(), NULL);
        exit(1);
    }

    string brd_pid_s = pipe_read_str(ipc_ch[0]);
    pid_t target_brd = stoi(brd_pid_s);
    pipe_read_str(ipc_ch[0]); 

    pid_t ply_proc = fork();
    if (ply_proc == 0) {
        close(ipc_ch[0]);
        execlp("xterm", "xterm", "-T", "Players", "-fs", "11", 
               "-geometry", "80x35+800+50", "-bg", "#000033", "-fg", "white", "-e", "./players", 
               to_string(ply_limit).c_str(), to_string(mem_id_grid).c_str(), 
               to_string(mem_id_state).c_str(), to_string(ipc_ch[1]).c_str(), 
               to_string(target_brd).c_str(), NULL);
        exit(1);
    }

    string ply_pid_s = pipe_read_str(ipc_ch[0]);
    pid_t target_ply = stoi(ply_pid_s);

    close(ipc_ch[1]);
    
    bool auto_flag = false;
    int wait_dur = 1000;

    for (;;) {
        state_ptr = (int *)shmat(mem_id_state, nullptr, 0);
        int rem = state_ptr[ply_limit];
        shmdt(state_ptr);

        if (rem == 0) break;

        if (!auto_flag) {
            cout << "> ";
            string buf;
            cin >> buf;

            if (buf == "quit") break;
            if (buf == "autoplay") auto_flag = true;
            else if (buf == "delay") {
                cin >> wait_dur;
                continue;
            } else if (buf != "next") continue;
        } else {
             usleep(wait_dur * 1000);
        }

        kill(target_ply, SIGUSR1); 
        pipe_read_str(ipc_ch[0]);
    }

    kill(target_ply, SIGUSR2);
    kill(target_brd, SIGUSR2);
    waitpid(ply_proc, nullptr, 0);
    waitpid(brd_proc, nullptr, 0);
    sys_cleanup();
    
    return 0;
}