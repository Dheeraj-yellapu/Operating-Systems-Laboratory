// CUSTOMER SCRIPT
#include <bits/stdc++.h>

#include <time.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>

using namespace std;
int Tickets_bought = 0, child_id, temp = 0;

void customer_signal_handler(int sig){
    if(sig == SIGUSR1) {  // Request sending and success msg
        if(temp == 0){
            int dont_buy = rand() % 2;
            if(Tickets_bought == 2 || (Tickets_bought == 1 && dont_buy)){
                cout << "           Customer  " << child_id << " leaves the booking system\n";
                kill(getppid(), SIGUSR2);
                temp = 0;
                exit(1);
                return;
            }
            
            int r = rand()%4 + 1;
            FILE* request = fopen("request.txt", "w");
            fprintf(request, "%d %d\n", child_id, r);
            fclose(request);

            cout << "           Customer   " << child_id << " Request for " << r << " tickets\n";
            kill(getppid(), SIGUSR1);
            temp = 1;
        } else {  
            cout << "           Booking " << Tickets_bought + 1 << " successful\n";
            Tickets_bought++;
            temp = 0;
        }
        // waitpid(getppid(), NULL, 0);

    } else if(sig == SIGUSR2) {  // Tickets not available
        cout << "           Customer   " << child_id << ": Booking " << Tickets_bought + 1 << " failed\n";
        temp = 0;
    }
}

int main(int argc, char* argv[]){
    child_id = stoi(argv[1]);
    srand(getpid());

    signal(SIGUSR1, customer_signal_handler);
    signal(SIGUSR2, customer_signal_handler);

    while(1) pause();

}