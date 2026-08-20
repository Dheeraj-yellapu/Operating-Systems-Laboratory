#include <bits/stdc++.h>
#include <sys/ipc.h>
#include <sys/shm.h>

using namespace std;

#define BLOCK_SIZE 1024
#define TOTAL_BLOCKS 65536
#define SHM_KEY 0x12345678

struct metadata {
    char type;
    char name[23];
    unsigned int size;
    unsigned int firstblock;
};

void create_disk() {
    int shmid = shmget(SHM_KEY, TOTAL_BLOCKS * BLOCK_SIZE, IPC_CREAT | 0666);
    if (shmid < 0) {
        perror("shmget failed");
        exit(1);
    }
    unsigned char *disk = (unsigned char *)shmat(shmid, NULL, 0);

    unsigned int nblocks = TOTAL_BLOCKS;
    unsigned int nfreeblocks = TOTAL_BLOCKS - 266;
    unsigned int rbn = 265;

    memcpy(disk, &nblocks, 4);
    memcpy(disk + 4, &nfreeblocks, 4);
    memcpy(disk + 8, &rbn, 4);

    memset(disk + BLOCK_SIZE, 0, 8 * BLOCK_SIZE);
    for (int i = 0; i <= 265; i++) {
        unsigned int byte_idx = BLOCK_SIZE + (i / 8);
        int bit_idx = i % 8;
        disk[byte_idx] |= (1 << bit_idx);
    }

    memset(disk + 9 * BLOCK_SIZE, 0, 256 * BLOCK_SIZE);

    struct metadata self_md;
    self_md.type = 'd';
    strcpy(self_md.name, ".");
    self_md.size = 2;
    self_md.firstblock = 265;

    struct metadata parent_md;
    parent_md.type = 'd';
    strcpy(parent_md.name, "..");
    parent_md.size = 2;
    parent_md.firstblock = 265;

    memcpy(disk + 265 * BLOCK_SIZE, &self_md, 32);
    memcpy(disk + 265 * BLOCK_SIZE + 32, &parent_md, 32);

    shmdt(disk);
    cout << "Virtual Disk initialized successfully.\n";
}

void remove_disk() {
    int shmid = shmget(SHM_KEY, TOTAL_BLOCKS * BLOCK_SIZE, 0666);
    if (shmid >= 0) {
        shmctl(shmid, IPC_RMID, NULL);
        cout << "Virtual Disk removed successfully.\n";
    } else {
        cout << "Virtual disk not found.\n";
    }
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        cout << "Usage: " << argv[0] << " [create|remove]\n";
        return 1;
    }
    if (strcmp(argv[1], "create") == 0) {
        create_disk();
    } else if (strcmp(argv[1], "remove") == 0) {
        remove_disk();
    } else {
        cout << "Unknown command.\n";
    }
    return 0;
}