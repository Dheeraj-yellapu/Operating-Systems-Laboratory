#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <bits/stdc++.h>

using namespace std;

#define MAX_NODES 51

int n;
vector<vector<int>> adjlist(MAX_NODES);

int main(int argc, char *argv[]){
    string line;
    ifstream GRAPH("graph.txt");
    if (GRAPH.is_open()) {
        int t = 0;
        while (getline(GRAPH, line)) {
            stringstream ss(line);
            if(t == 0) {
                ss >> n;
                t = 1;
            } else {
                int x;
                ss >> x;
                string dummy;
                ss >> dummy;
                int y;
                while(ss >> y){
                    adjlist[x].push_back(y);
                }
            }
        }
        GRAPH.close();
    } else {
        cout << "Unable to open file" << '\n';
        return 0;
    }

    if(argc == 1){ // PARENT PROCESS
        pid_t pid_id = fork();
        int status;
        cout << "Process " << getpid() << ":\n";
        if(pid_id == 0){
            char* newargs[3];
            newargs[0] = strdup("./a.out");
            newargs[1] = strdup("1");
            newargs[2] = NULL;
            execv(newargs[0], newargs);
            exit(1);
        }

        wait(&status);
        int return_type = WEXITSTATUS(status);
        if(return_type == 1){
            cout << "No Hamiltonian cycle found\n";
            exit(1);
        } else exit(0);
    } 
    else if(argc == n+1){ // Check of last child and the cycle
        cout << "Process " << getpid() << ": ";
        for(int i = 1; i < argc; i++){
            cout << argv[i] << " ";
        }
        cout << "\n";

        int first_node = stoi(argv[1]);
        int last_node = stoi(argv[n]);
        for(auto v : adjlist[last_node]){
            if(v == first_node) {
                cout << "Hamiltonian cycle found: ";
                for(int i = 1; i < argc; i++){
                    cout << argv[i] << " ";
                }
                cout << first_node << '\n';
                exit(0);
            }
        }
        exit(1);
    } 
    else {  // Recursive logic
        cout << "Process " << getpid() << ": ";
        for(int i = 1; i < argc; i++){
            cout << argv[i] << " ";
        }
        cout << "\n";

        int last_node = stoi(argv[argc-1]);
        for(auto v : adjlist[last_node]){
            int out = 0;
            for(int i = 1; i < argc; i++){
                if(stoi(argv[i]) == v) out = 1;
            }
            if(out == 1) continue;

            pid_t pid_id = fork();
            int status;
            if(pid_id == 0){
                char** newargs = (char**)malloc((argc + 2) * sizeof(char*));
                for(int i = 0; i < argc; i++){
                    newargs[i] = argv[i];
                }
                string s = to_string(v);
                newargs[argc] = strdup(s.c_str());
                newargs[argc+1] = NULL;
                execv(newargs[0], newargs);
                exit(1);
            }
            wait(&status);
            int return_type = WEXITSTATUS(status);
            if(return_type == 0){
                exit(0);
            }
        }
        exit(1);
    }

    return 0;
}
