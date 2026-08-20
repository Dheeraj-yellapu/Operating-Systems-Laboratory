#include <iostream>
#include <vector>
#include <unistd.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <signal.h>
#include <ctime>
#include <cstdlib>
#include <string>

using namespace std;

int p_limit;
int *brd_mem;
int *pos_mem;
int w_pipe;
pid_t brd_pid;
vector<pid_t> subs;
int curr_turn = 0;

void stub(int s) {}

void turn_coordinator(int s) {
    int attempts = 0;
    while (attempts < p_limit) {
        if (pos_mem[curr_turn] < 100) break;
        curr_turn = (curr_turn + 1) % p_limit;
        attempts++;
    }
    if (attempts < p_limit) {
        kill(subs[curr_turn], SIGUSR1);
        curr_turn = (curr_turn + 1) % p_limit;
    }
}

void shutdown_all(int s) {
    for (pid_t p : subs) kill(p, SIGKILL);
    for (int i = 0; i < p_limit; i++) wait(nullptr);
    shmdt(brd_mem);
    shmdt(pos_mem);
    exit(0);
}

pair<int, string> roll_logic() {
    int total = 0;
    int six_cnt = 0;
    string disp = "";
    
    for (;;) {
        int val = (rand() % 6) + 1;
        
        if (disp != "") disp += " + ";
        disp += to_string(val);
        
        if (val == 6) {
            six_cnt++;
            if (six_cnt == 3) {
                return {0, disp + " (Three 6s)"};
            }
            total += val;
        } else {
            total += val;
            break;
        }
    }
    return {total, disp};
}

void routine(int id) {
    srand(getpid() ^ time(NULL)); 

    for (;;) {
        pause();

        int now_at = pos_mem[id];
        char p_char = 'A' + id;
        
        pair<int, string> d_res = roll_logic();
        int move_val = d_res.first;
        string move_str = d_res.second;

        printf("Player %c: %s\n", p_char, move_str.c_str());

        int target = now_at;
        if (move_val > 0) {
            if (now_at + move_val <= 100) {
                target = now_at + move_val;
                
                while (target <= 100 && brd_mem[target] != 0) {
                    target += brd_mem[target];
                }

                if (target < 100) {
                    for (int i = 0; i < p_limit; i++) {
                        if (i != id && pos_mem[i] == target) {
                            target = now_at; 
                            break;
                        }
                    }
                }
            }
        }

        printf("Player %c moves to cell %d\n", p_char, target);
        printf("**************************************************\n");
        fflush(stdout);

        pos_mem[id] = target;

        if (target == 100 && now_at != 100) {
            pos_mem[p_limit]--; 
        }

        kill(brd_pid, SIGUSR1);

        if (pos_mem[id] == 100) signal(SIGUSR1, SIG_IGN);
    }
}

int main(int argc, char *argv[]) {
    if (argc != 6) return 1;

    p_limit = atoi(argv[1]);
    int k1 = atoi(argv[2]);
    int k2 = atoi(argv[3]);
    w_pipe = atoi(argv[4]);
    brd_pid = atoi(argv[5]);

    brd_mem = (int *)shmat(k1, nullptr, 0);
    pos_mem = (int *)shmat(k2, nullptr, 0);

    dprintf(w_pipe, "%d\n", getpid());

    signal(SIGUSR1, stub); 

    for (int i = 0; i < p_limit; i++) {
        pid_t ch = fork();
        if (ch == 0) {
            routine(i);
            exit(0);
        }
        subs.push_back(ch);
    }

    signal(SIGUSR1, turn_coordinator);
    signal(SIGUSR2, shutdown_all);

    for (;;) pause();
    return 0;
}