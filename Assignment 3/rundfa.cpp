// 23CS10081 Yellapu Dheeraj Babu
// Please make sure to run the command with g++ instead of gcc (since this is a .cpp code)

#include <bits/stdc++.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
using namespace std;

int n, s;
int fd[101][2];
int pc[2];
int saved_stdin, saved_stdout;

void process_the_input(char is_final[],int transition_state[101][26], string input_file){
    ifstream DFA(input_file);
    if(DFA.is_open()){
        int i = 0;
        string line;
        while(getline(DFA, line)){
            stringstream ss(line);
            if(i == 0) ss >> s;
            else if(i == 1) ss >> n;
            else {
                int y;
                char var_f;
                for(int j = 0; j < s+2; j++){
                    if(j != 1) ss >> y;
                    else ss >> var_f;
                    if(j){
                        if(j == 1) is_final[i-2] = var_f;
                        else {
                            transition_state[i-2][j-2] = y;
                        }
                    }
                }
            }
            i++;
        }
    }
    DFA.close();
}

void S_State_loop(int state){
    signal(SIGINT, SIG_IGN);
    dup2(fd[state][0], 0);
    
    char is_final;
    cin >> is_final;
    vector<int> next_move_info(s);
    for(int i=0; i < s; i++) {
        cin >> next_move_info[i];
    }
    
    while(true){
        string cmd;
        cin >> cmd;
        if(cmd == "QUIT"){
            #ifdef _VERBOSE
            dup2(saved_stdout, 1);
            cout << " +++ State " << state << " going to quit\n";
            cout.flush();
            #endif
            exit(0);
        }

        if(cmd == "TRANSITION"){
            int t=dup(1);
            dup2(pc[1], 1);
            // close(0);
            cout << state << '\n';
            // cout << " baenaasd";
            cout.flush();
            dup2(t, 1);
            close(t);
            
            char ch;
            cin >> ch;
            
            if(ch == '&'){
                dup2(saved_stdout, 1);
                if(is_final == 'F') cout << " ACCEPT\n";
                else cout << " REJECT\n";
                cout.flush();
                dup2(fd[state][0], 0);
                continue;
            }
            
            if(ch < 'a' || ch >= 'a'+s){
                dup2(saved_stdout,1);
                cout << " INVALID INPUT SYMBOL: " << ch << "\n";
                cout.flush();
                
                int t = dup(1);
                dup2(pc[1], 1);
                cout << -1 << '\n';
                cout.flush();
                dup2(t, 1);
                close(t);
                
                dup2(fd[state][0], 0);
                continue;
            }
            
            int next=next_move_info[ch-'a'];
            dup2(saved_stdout, 1);
            // if(state == 0) cout << '0';
            cout << " -- " << ch << " --> " << next ;
            cout.flush();
            dup2(fd[state][0], 0);
            
            int t2 = dup(1);
            dup2(fd[next][1], 1);
            cout << "TRANSITION" << '\n';
            cout.flush();
            dup2(t2, 1);
            close(t2);
        }
    }
}

void C_user_loop(){
    int first = 1;
    while(1) {
        dup2(saved_stdin, 0);
        dup2(saved_stdout, 1);
        
        cin.clear();
        if(!first) {
            if(cin.peek() == '\n') cin.ignore();
        } // infinite loop eliminator
        else first = 0;
            
        cout << "Enter next string: ";
        usleep(100);
        cout.flush();
        
        string str;
        if(!getline(cin,str)) return;
        cout << 0 << ' ';
        cout.flush();
        int t = dup(1);
        dup2(fd[0][1],1);
        cout << "TRANSITION" << '\n'; // send signal to child
        cout.flush();
        dup2(t, 1);
        close(t);
        int var = 0;
        for(char ch: str){
            int cur;
            int tin = dup(0);
            dup2(pc[0], 0);
            cin >> cur;
            if(cur == -1){
                var = 1;
                break;
            }
            dup2(tin, 0);
            close(tin);
            
            int tout=dup(1);
            dup2(fd[cur][1],1);
            cout << ch << '\n';
            cout.flush();
            dup2(tout,1);
            close(tout);
        }

        if(var) continue;
        int cur;
        int tin=dup(0);
        dup2(pc[0],0);
        cin >> cur;
        dup2(tin,0);
        close(tin);

        if(cur == -1) continue;
        
        int tout=dup(1);
        dup2(fd[cur][1], 1);
        cout << '&' << '\n';
        // cout << "sdigfusdgnidsug";
        cout.flush();
        dup2(tout,1);
        close(tout);
    }
}



void sigint_handler(int){
    dup2(saved_stdout,1);
    #ifdef _VERBOSE
        cout << "\n\n +++ Coordinator going to terminate all state processes\n";
        cout.flush();
    #endif
    
    for(int i=0; i<n; i++){
        int t=dup(1);
        dup2(fd[i][1], 1);
        cout << "QUIT" << '\n';
        cout.flush();
        dup2(t, 1);
        close(t);
        wait(NULL);
    }
    #ifdef _VERBOSE
        cout << " +++ Coordinator: Bye\n";
        cout.flush();
    #endif

    #ifndef _VERBOSE
        cout << " \n+++ Coordinator: All state processes terminated. Bye.\n";
        cout.flush();
    #endif
    
    exit(0);
}

int main(int argc,char* argv[]){
    
    string input_file;
    if(argc == 2){
        input_file = strdup(argv[1]);
    } else input_file = "dfa.txt";
    
    char is_final[101];
    int transition_state[101][26];
    process_the_input(is_final, transition_state, input_file);
    
    saved_stdin=dup(0);
    saved_stdout=dup(1);
    
    pipe(pc);
    for(int i=0;i<n;i++) pipe(fd[i]);
    
    signal(SIGINT, sigint_handler);
    
    for(int i=0; i<n; i++){
        if(fork() == 0) {
            #ifdef _VERBOSE
                dup2(saved_stdout,1);
                cout << " +++ " << (is_final[i] == 'F' ? "Final" : "Non-final") << " state " << i << " created\n";
                cout.flush();
                dup2(fd[i][0],0);
            #endif
            S_State_loop(i);
            exit(0);
        }
    }
    sleep(1);
    
    cout << " +++ Coordinator: " << n << " state processes are created\n";
    #ifdef _VERBOSE
    cout << " +++ Coordinator: Going to user loop\n";
    #endif
    
    for(int i=0; i<n; i++) {
        int t = dup(1);
        dup2(fd[i][1], 1);
        cout << is_final[i] << " ";
        for(int j=0; j < s; j++) {
            cout << transition_state[i][j] << " ";
        }
        cout << '\n';
        cout.flush();
        dup2(t, 1);
        close(t);
    }
    
    C_user_loop();
}