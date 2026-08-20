// AGENT SCRIPT
#include <bits/stdc++.h>

#include <time.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>

using namespace std;

queue<int> q;
int t, n, current_child_pid;
vector<int> pid_arrays;

// Printing the agent queue
void print_function(){
    queue<int> dummy = q;
    cout << "\nAgent : Queue ( ";
    while(!dummy.empty()){
        cout << dummy.front() << ' ';
        dummy.pop();
    }
    cout << ") Available = " << t << '\n';
}


void agent_signal_handler(int sig){
    if(sig == SIGUSR1) { // Read the request of the customer from the request.cpp file
        int customer_id, r;
        FILE* request = fopen("request.txt", "r");
        fscanf(request, "%d %d", &customer_id, &r);
        fclose(request);
        
        if(r <= t){
            t -= r;
            kill(pid_arrays[customer_id], SIGUSR1);
        } else {
            kill(pid_arrays[customer_id], SIGUSR2);
        }
        q.push(customer_id);
    } else if(sig == SIGUSR2) { // For terminating the customer process
        waitpid(-1, NULL, 0);    
    }
    usleep(100000); // For synchronising printing
}


int main(int argc, char* argv[]){
    if(argc < 3 || argc > 3){
        cout << "Please give 2 commandline arguments inputs of \'Number of tickets\' and \'Number of customers respectively\'...\n";
        exit(-1);
    } else {
        t = stoi(argv[1]);
        n = stoi(argv[2]);  

        srand(getpid());
        // Formation of a random array
        vector<int> a(n);
        for(int i = 0; i < n; i++) {
            a[i] = i + 1;
        }
        for(int i = n-1; i >= 0; i--){
            int j = rand() % (i+1);
            // cout << j << ' ';
            swap(a[i], a[j]);
        }
        // for(int i = 0; i < n; i++){
        //     cout << a[i] << ' ' ;
        // }
        for(int i = 0; i < n; i++){
            q.push(a[i]);
        }
        
        pid_arrays.resize(n+1);

        signal(SIGUSR1, agent_signal_handler);
        signal(SIGUSR2, agent_signal_handler);
        
        // Start child processes
        for(int i = 1; i <= n; i++){
            cout << "           Customer   " << i << " joins the booking system\n";
            int pid_cur = fork();
            if(pid_cur == 0){ // Child process
                char* args[3];
                args[0] = strdup("./customer");
                args[1] = strdup(to_string(i).c_str());
                args[2] = NULL;

                execv(args[0], args);
                exit(1); // Some error.... Check later(debugging)
            } else { // Parent process
                pid_arrays[i] = pid_cur;
            }
        }


        sleep(1);
        while(t > 0 && !q.empty()){
            print_function();
            current_child_pid = q.front();
            q.pop();

            kill(pid_arrays[current_child_pid], SIGUSR1);

            pause();
        }

        if(t == 0){
            cout << "\nAgent terminates customers ";
            while(!q.empty()){
                int child_id = q.front();
                q.pop();
                cout << child_id << ' ';
                kill(pid_arrays[child_id], SIGKILL);
                waitpid(pid_arrays[child_id], NULL, 0);
            }
            cout << '\n';
            cout << "\nAgent: Booking session over (no more tickets available)\n";
        } else {
            // No more customers
            cout << "\nAgent: Booking session over (no more customers available)\n";

        }
    }
}