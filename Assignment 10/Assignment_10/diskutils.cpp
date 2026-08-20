#include <bits/stdc++.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <time.h>

using namespace std;

#define BLOCK_SIZE 1024
#define TOTAL_BLOCKS 65536
#define SHM_KEY 0x12345678

struct metadata
{
    char type;
    char name[23];
    unsigned int size;
    unsigned int firstblock;
};

unsigned char *D;
unsigned int NBLOCKS;
unsigned int NFREEBLOCKS;
unsigned int RBN;

void set_bit(unsigned int blk, int val)
{
    unsigned int byte_idx = BLOCK_SIZE + (blk / 8);
    int bit_idx = blk % 8;
    if (val)
        D[byte_idx] |= (1 << bit_idx);
    else
        D[byte_idx] &= ~(1 << bit_idx);
}

int get_bit(unsigned int blk)
{
    unsigned int byte_idx = BLOCK_SIZE + (blk / 8);
    int bit_idx = blk % 8;
    return (D[byte_idx] & (1 << bit_idx)) ? 1 : 0;
}

void joindisk()
{
    int shmid = shmget(SHM_KEY, TOTAL_BLOCKS * BLOCK_SIZE, 0666);
    if (shmid < 0)
    {
        cout << "Error: Virtual disk not found. Run diskmanager first.\n";
        exit(1);
    }
    D = (unsigned char *)shmat(shmid, NULL, 0);
    memcpy(&NBLOCKS, D, 4);
    memcpy(&NFREEBLOCKS, D + 4, 4);
    memcpy(&RBN, D + 8, 4);
    srand(time(NULL));
}

void leavedisk()
{
    if (D)
        shmdt(D);
}

int getfreeblock()
{
    memcpy(&NFREEBLOCKS, D + 4, 4);
    if (NFREEBLOCKS == 0)
        return -1;

    while (1)
    {
        unsigned int blk = rand() % NBLOCKS;
        if (get_bit(blk) == 0)
        {
            set_bit(blk, 1);
            NFREEBLOCKS--;
            memcpy(D + 4, &NFREEBLOCKS, 4);
            return blk;
        }
    }
}

void freeblock(unsigned int blk)
{
    if (get_bit(blk) == 1)
    {
        set_bit(blk, 0);
        memcpy(&NFREEBLOCKS, D + 4, 4);
        NFREEBLOCKS++;
        memcpy(D + 4, &NFREEBLOCKS, 4);
    }
}

unsigned int read_fat(unsigned int blk)
{
    unsigned int next;
    memcpy(&next, D + 9 * BLOCK_SIZE + blk * 4, 4);
    return next;
}

void write_fat(unsigned int blk, unsigned int next)
{
    memcpy(D + 9 * BLOCK_SIZE + blk * 4, &next, 4);
}

int find_in_dir(unsigned int dir_block, const char *name, struct metadata *out_md)
{
    struct metadata self_md;
    memcpy(&self_md, D + dir_block * BLOCK_SIZE, 32);

    unsigned int curr_block = dir_block;
    for (unsigned int i = 0; i < self_md.size; i++)
    {
        if (i > 0 && i % 32 == 0)
            curr_block = read_fat(curr_block);
        struct metadata md;
        memcpy(&md, D + curr_block * BLOCK_SIZE + (i % 32) * 32, 32);
        if (strcmp(md.name, name) == 0)
        {
            if (out_md)
                *out_md = md;
            return i;
        }
    }
    return -1;
}

void add_to_dir(unsigned int dir_block, struct metadata *new_md)
{
    struct metadata self_md;
    memcpy(&self_md, D + dir_block * BLOCK_SIZE, 32);

    unsigned int curr_block = dir_block;
    unsigned int prev_block = dir_block;
    for (unsigned int i = 0; i < self_md.size; i++)
    {
        if (i > 0 && i % 32 == 0)
            curr_block = read_fat(curr_block);
        if (i % 32 == 0)
            prev_block = curr_block;
    }

    if (self_md.size > 0 && self_md.size % 32 == 0)
    {
        int new_b = getfreeblock();
        if (new_b == -1)
            return;
        write_fat(prev_block, new_b);
        write_fat(new_b, 0xFFFFFFFF);
        curr_block = new_b;
    }

    memcpy(D + curr_block * BLOCK_SIZE + (self_md.size % 32) * 32, new_md, 32);

    self_md.size++;
    memcpy(D + dir_block * BLOCK_SIZE, &self_md, 32);
}

int resolve_path(const char *path, unsigned int cbn, unsigned int *parent_block, char *last_part)
{
    if (parent_block)
        *parent_block = -1;
    if (last_part)
        last_part[0] = '\0';

    if (!path || path[0] == '\0')
    {
        if (parent_block)
            *parent_block = cbn;
        return cbn;
    }

    unsigned int curr_block = (path[0] == '/') ? RBN : cbn;

    char path_copy[1024];
    strcpy(path_copy, path);

    char *token = strtok(path_copy, "/");
    if (token == NULL)
    {
        if (parent_block)
            *parent_block = RBN;
        return RBN;
    }

    while (token != NULL)
    {
        char *next_token = strtok(NULL, "/");
        if (next_token == NULL)
        {
            if (parent_block)
                *parent_block = curr_block;
            if (last_part)
            {
                strncpy(last_part, token, 22);
                last_part[22] = '\0';
            }
        }

        struct metadata md;
        int found = find_in_dir(curr_block, token, &md);

        if (next_token == NULL)
        {
            if (found != -1)
                return md.firstblock;
            else
                return -1;
        }

        if (found == -1 || md.type != 'd')
            return -1;

        curr_block = md.firstblock;
        token = next_token;
    }
    return curr_block;
}

void disk_ls(const char *path, unsigned int cbn, bool detail)
{
    unsigned int p_block;
    char fname[23];
    int target_block = resolve_path(path, cbn, &p_block, fname);

    if (target_block == -1)
    {
        cout << "*** Error: Directory/File not found\n";
        return;
    }

    struct metadata md;
    memcpy(&md, D + target_block * BLOCK_SIZE, 32);

    if (target_block != RBN && p_block != (unsigned int)-1)
    {
        find_in_dir(p_block, fname, &md);
    }

    if (md.type == 'f')
    {
        if (detail)
        {
            cout << "Total 1 entries\n";
            cout << "----------------------------------------------------------------------\n";
            cout << "TYPE                         NAME                  SIZE     FIRST BLOCK\n";
            cout << "----------------------------------------------------------------------\n";
            cout << " f                          " << setw(16) << md.name
                 << " " << setw(16) << md.size << "          " << md.firstblock << "\n";
            cout << "----------------------------------------------------------------------\n";
        }
        else
        {
            cout << md.name << "\n";
        }
        return;
    }

    memcpy(&md, D + target_block * BLOCK_SIZE, 32);
    unsigned int total_entries = md.size;

    if (detail)
    {
        cout << "Total " << total_entries << " entries\n";
        cout << "----------------------------------------------------------------------\n";
        cout << "TYPE                         NAME             SIZE          FIRST BLOCK\n";
        cout << "----------------------------------------------------------------------\n";
    }

    unsigned int curr_block = target_block;
    for (unsigned int i = 0; i < total_entries; i++)
    {
        if (i > 0 && i % 32 == 0)
            curr_block = read_fat(curr_block);
        struct metadata item;
        memcpy(&item, D + curr_block * BLOCK_SIZE + (i % 32) * 32, 32);

        char disp_name[25];
        strcpy(disp_name, item.name);
        if (item.type == 'd')
            strcat(disp_name, "/");

        unsigned int display_size = item.size;
        if (item.type == 'd')
        {
            struct metadata target_md;
            memcpy(&target_md, D + item.firstblock * BLOCK_SIZE, 32);
            display_size = target_md.size;
        }

        if (detail)
        {
            cout << " " << item.type << "                            "
                 << left << setw(13) << disp_name << right
                 << " " << setw(10) << display_size << "          " << item.firstblock << "\n";
        }
        else
        {
            cout << setw(25) << disp_name;
            if ((i + 1) % 4 == 0)
                cout << "\n";
        }
    }

    if (detail)
    {
        cout << "----------------------------------------------------------------------\n";
    }
    else if (total_entries % 4 != 0)
    {
        cout << "\n";
    }
}

void disk_mkdir(const char *path, unsigned int cbn)
{
    unsigned int p_block;
    char dirname[23];
    int result = resolve_path(path, cbn, &p_block, dirname);

    if (result != -1)
    {
        cout << "*** Error: Directory already exists\n";
        return;
    }
    if (p_block == (unsigned int)-1)
    {
        cout << "*** Error: Invalid path\n";
        return;
    }

    int new_block = getfreeblock();
    if (new_block == -1)
    {
        cout << "*** Error: Disk full\n";
        return;
    }

    write_fat((unsigned int)new_block, 0xFFFFFFFF);

    struct metadata self_md;
    self_md.type = 'd';
    strcpy(self_md.name, ".");
    self_md.size = 2;
    self_md.firstblock = new_block;

    struct metadata par_md;
    par_md.type = 'd';
    strcpy(par_md.name, "..");
    par_md.size = 0;
    par_md.firstblock = p_block;

    memcpy(D + new_block * BLOCK_SIZE, &self_md, 32);
    memcpy(D + new_block * BLOCK_SIZE + 32, &par_md, 32);

    struct metadata new_entry;
    new_entry.type = 'd';
    strcpy(new_entry.name, dirname);
    new_entry.size = 2;
    new_entry.firstblock = new_block;

    add_to_dir(p_block, &new_entry);
}

void disk_cp(const char *src, const char *dest, unsigned int cbn)
{
    bool src_hd = (src[0] == '`');
    bool dest_hd = (dest[0] == '`');

    if (src_hd && dest_hd)
    {
        cout << "*** Error: Cannot copy HD to HD here\n";
        return;
    }

    if (src_hd)
    {
        const char *real_src = src + 1;
        FILE *f = fopen(real_src, "rb");
        if (!f)
        {
            cout << "*** Error: Unable to read input file " << real_src << "\n";
            return;
        }

        fseek(f, 0, SEEK_END);
        unsigned int size = ftell(f);
        fseek(f, 0, SEEK_SET);

        unsigned int p_block;
        char filename[23];
        int dest_b = resolve_path(dest, cbn, &p_block, filename);
        unsigned int target_p_block;
        char target_fname[23];

        if (dest_b != -1)
        {
            struct metadata check_md;
            if (dest_b == RBN)
            {
                check_md.type = 'd';
                check_md.firstblock = RBN;
            }
            else
            {
                find_in_dir(p_block, filename, &check_md);
            }
            if (check_md.type == 'd')
            {
                target_p_block = dest_b;
                const char *base = strrchr(real_src, '/');
                strcpy(target_fname, base ? base + 1 : real_src);
            }
            else
            {
                target_p_block = p_block;
                strcpy(target_fname, filename);
                unsigned int curr = check_md.firstblock;
                while (curr != 0xFFFFFFFF)
                {
                    unsigned int next = read_fat(curr);
                    freeblock(curr);
                    curr = next;
                }
            }
        }
        else
        {
            if (p_block == (unsigned int)-1)
            {
                cout << "*** Error: Invalid destination path\n";
                fclose(f);
                return;
            }
            target_p_block = p_block;
            strcpy(target_fname, filename);
        }

        struct metadata existing_md;
        if (find_in_dir(target_p_block, target_fname, &existing_md) != -1)
        {
            if (existing_md.type == 'd')
            {
                cout << "*** Error: Cannot copy onto a directory\n";
                fclose(f);
                return;
            }
            unsigned int curr = existing_md.firstblock;
            while (curr != 0xFFFFFFFF)
            {
                unsigned int next = read_fat(curr);
                freeblock(curr);
                curr = next;
            }
        }

        int first_file_block = getfreeblock();
        if (first_file_block == -1)
        {
            cout << "*** Error: Disk full\n";
            fclose(f);
            return;
        }
        write_fat((unsigned int)first_file_block, 0xFFFFFFFF);

        unsigned int curr = first_file_block;
        unsigned int bytes_left = size;

        while (bytes_left > 0)
        {
            unsigned int chunk = (bytes_left > BLOCK_SIZE) ? BLOCK_SIZE : bytes_left;
            char *buf = (char *)malloc(chunk);
            if (!buf)
            {
                fclose(f);
                return;
            }
            size_t bytesRead = fread(buf, 1, chunk, f);
            if (bytesRead > 0)
            {
                memcpy(D + curr * BLOCK_SIZE, buf, bytesRead);
                bytes_left -= bytesRead;
            }
            free(buf);

            if (bytes_left > 0)
            {
                int nxt = getfreeblock();
                if (nxt == -1)
                {
                    cout << "*** Error: Disk full\n";
                    fclose(f);
                    return;
                }
                write_fat(curr, nxt);
                write_fat(nxt, 0xFFFFFFFF);
                curr = nxt;
            }
        }
        fclose(f);

        struct metadata new_md;
        new_md.type = 'f';
        strncpy(new_md.name, target_fname, 22);
        new_md.name[22] = '\0';
        new_md.size = size;
        new_md.firstblock = first_file_block;

        if (find_in_dir(target_p_block, target_fname, NULL) == -1)
        {
            add_to_dir(target_p_block, &new_md);
        }
        else
        {
            struct metadata self_md;
            memcpy(&self_md, D + target_p_block * BLOCK_SIZE, 32);
            unsigned int c_block = target_p_block;
            for (unsigned int i = 0; i < self_md.size; i++)
            {
                if (i > 0 && i % 32 == 0)
                    c_block = read_fat(c_block);
                struct metadata tmp;
                memcpy(&tmp, D + c_block * BLOCK_SIZE + (i % 32) * 32, 32);
                if (strcmp(tmp.name, target_fname) == 0)
                {
                    memcpy(D + c_block * BLOCK_SIZE + (i % 32) * 32, &new_md, 32);
                    break;
                }
            }
        }
    }
    else if (dest_hd)
    {
        const char *real_dest = dest + 1;
        unsigned int p_block;
        char filename[23];
        int src_b = resolve_path(src, cbn, &p_block, filename);
        if (src_b == -1)
        {
            cout << "*** Error: File not found\n";
            return;
        }

        struct metadata md;
        find_in_dir(p_block, filename, &md);
        if (md.type == 'd')
        {
            cout << "*** Error: Cannot copy a directory out\n";
            return;
        }

        FILE *f = fopen(real_dest, "wb");
        if (!f)
        {
            cout << "*** Error: Unable to create output file " << real_dest << "\n";
            return;
        }

        unsigned int curr = md.firstblock;
        unsigned int bytes_left = md.size;
        while (curr != 0xFFFFFFFF && bytes_left > 0)
        {
            unsigned int chunk = (bytes_left > BLOCK_SIZE) ? BLOCK_SIZE : bytes_left;
            fwrite(D + curr * BLOCK_SIZE, 1, chunk, f);
            bytes_left -= chunk;
            curr = read_fat(curr);
        }
        fclose(f);
    }
    else
    {
        unsigned int src_p_block;
        char src_filename[23];
        int src_b = resolve_path(src, cbn, &src_p_block, src_filename);

        if (src_b == -1)
        {
            cout << "*** Error: Source file not found\n";
            return;
        }

        struct metadata src_md;
        find_in_dir(src_p_block, src_filename, &src_md);
        if (src_md.type == 'd')
        {
            cout << "*** Error: Cannot copy a directory\n";
            return;
        }

        unsigned int dest_p_block;
        char dest_filename[23];
        int dest_b = resolve_path(dest, cbn, &dest_p_block, dest_filename);
        unsigned int target_p_block;
        char target_fname[23];

        if (dest_b != -1)
        {
            struct metadata check_md;
            if (dest_b == RBN)
            {
                check_md.type = 'd';
                check_md.firstblock = RBN;
            }
            else
            {
                find_in_dir(dest_p_block, dest_filename, &check_md);
            }
            if (check_md.type == 'd')
            {
                target_p_block = dest_b;
                strncpy(target_fname, src_filename, 22);
            }
            else
            {
                target_p_block = dest_p_block;
                strncpy(target_fname, dest_filename, 22);
                unsigned int curr = check_md.firstblock;
                while (curr != 0xFFFFFFFF)
                {
                    unsigned int next = read_fat(curr);
                    freeblock(curr);
                    curr = next;
                }
            }
        }
        else
        {
            if (dest_p_block == (unsigned int)-1)
            {
                cout << "*** Error: Invalid destination path\n";
                return;
            }
            target_p_block = dest_p_block;
            strncpy(target_fname, dest_filename, 22);
        }
        target_fname[22] = '\0';

        struct metadata existing_md;
        if (find_in_dir(target_p_block, target_fname, &existing_md) != -1)
        {
            if (existing_md.type == 'd')
            {
                cout << "*** Error: Cannot copy onto a directory\n";
                return;
            }
            unsigned int curr = existing_md.firstblock;
            while (curr != 0xFFFFFFFF)
            {
                unsigned int next = read_fat(curr);
                freeblock(curr);
                curr = next;
            }
        }

        int first_file_block = getfreeblock();
        if (first_file_block == -1)
        {
            cout << "*** Error: Disk full\n";
            return;
        }
        write_fat((unsigned int)first_file_block, 0xFFFFFFFF);

        unsigned int curr_dest = first_file_block;
        unsigned int curr_src = src_md.firstblock;
        unsigned int bytes_left = src_md.size;

        while (curr_src != 0xFFFFFFFF && bytes_left > 0)
        {
            unsigned int chunk = (bytes_left > BLOCK_SIZE) ? BLOCK_SIZE : bytes_left;
            memcpy(D + curr_dest * BLOCK_SIZE, D + curr_src * BLOCK_SIZE, chunk);
            bytes_left -= chunk;

            if (bytes_left > 0)
            {
                int nxt = getfreeblock();
                if (nxt == -1)
                {
                    cout << "*** Error: Disk full\n";
                    return;
                }
                write_fat(curr_dest, nxt);
                write_fat(nxt, 0xFFFFFFFF);
                curr_dest = nxt;
            }
            curr_src = read_fat(curr_src);
        }

        struct metadata new_md;
        new_md.type = 'f';
        strncpy(new_md.name, target_fname, 22);
        new_md.name[22] = '\0';
        new_md.size = src_md.size;
        new_md.firstblock = first_file_block;

        if (find_in_dir(target_p_block, target_fname, NULL) == -1)
        {
            add_to_dir(target_p_block, &new_md);
        }
        else
        {
            struct metadata self_md;
            memcpy(&self_md, D + target_p_block * BLOCK_SIZE, 32);
            unsigned int c_block = target_p_block;
            for (unsigned int i = 0; i < self_md.size; i++)
            {
                if (i > 0 && i % 32 == 0)
                    c_block = read_fat(c_block);
                struct metadata tmp;
                memcpy(&tmp, D + c_block * BLOCK_SIZE + (i % 32) * 32, 32);
                if (strcmp(tmp.name, target_fname) == 0)
                {
                    memcpy(D + c_block * BLOCK_SIZE + (i % 32) * 32, &new_md, 32);
                    break;
                }
            }
        }
    }
}

void disk_prn(const char *path, unsigned int cbn)
{
    unsigned int p_block;
    char filename[23];
    int fb = resolve_path(path, cbn, &p_block, filename);
    if (fb == -1)
    {
        cout << "*** Error: File not found\n";
        return;
    }
    struct metadata md;
    find_in_dir(p_block, filename, &md);
    if (md.type == 'd')
    {
        cout << "*** Error: Cannot print a directory\n";
        return;
    }

    unsigned int curr = md.firstblock;
    unsigned int bytes_left = md.size;
    while (curr != 0xFFFFFFFF && bytes_left > 0)
    {
        unsigned int chunk = (bytes_left > BLOCK_SIZE) ? BLOCK_SIZE : bytes_left;
        for (unsigned int i = 0; i < chunk; i++)
        {
            putchar(*(D + curr * BLOCK_SIZE + i));
        }
        bytes_left -= chunk;
        curr = read_fat(curr);
    }
    cout << "\n";
}