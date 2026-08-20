#include "global.cpp"
#include "work.cpp"
#include "manager.cpp"

int main (int argc, char *argv[]) {
    if(argc != 5) {
        cout << "Give arguments as <no. of foocars> <no. of barcars> <demofoo.txt> <demobar.txt>\n";
        exit(1);
    }
    manager_exe(atoi(argv[1]), atoi(argv[2]), argv[3], argv[4]);
    return 0;
}