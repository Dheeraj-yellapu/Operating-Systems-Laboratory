#include <bits/stdc++.h>
using namespace std;
#define int long long
#define endl '\n'

#define ROWS 1080
#define COLS 1920
#define PAGE_SIZE 4096
#define PTR_SIZE 8
#define MAX_PT 5000
#define FAULT_TIME 10000000
#define ACCESS_TIME 100

int k, f;

struct Node {
    int page;
    Node *prev, *next;
};

Node *PT[MAX_PT];
Node *front, *last;
int loaded, faults, accesses;
Node *LP;
int LP_size;

void resetLRU() {
    memset(PT, 0, sizeof(PT));
    front = last = NULL;
    loaded = faults = accesses = LP_size = 0;
}

int pagecal(int byteoffset) {
    return byteoffset / PAGE_SIZE;
}

void moveToFront(Node *nd) {
    if (nd == front) return;
    if (nd->prev) nd->prev->next = nd->next;
    if (nd->next) nd->next->prev = nd->prev;

    if (nd == last) last = nd->prev;

    nd->prev = NULL;
    nd->next = front;
    if (front) front->prev = nd;
    front = nd;

    // cout << last->page << " moved to front\n";
    if (!last) last = nd;
}

void PageAcess(int page) {
    accesses++;
    Node *nd = PT[page];
    if (nd) {
        moveToFront(nd);
        // cout << front->page << "\n";
        return;
    }
    faults++;
    if (loaded < f) {
        // Add to front
        nd = &LP[LP_size++];
        nd->page = page;
        nd->prev = NULL;
        nd->next = front;
        if (front) front->prev = nd;
        front = nd;
        // cout << front->page << '\n' << '*';
        if (!last) last = nd;
        loaded++;
    } else {
        // Remove last and add to front
        Node *rmv = last;
        PT[rmv->page] = NULL;
        nd = rmv;
        if (nd->prev) nd->prev->next = NULL;
        last = nd->prev;
        nd->page = page;
        nd->prev = NULL;
        nd->next = front;
        if (front) front->prev = nd;
        front = nd;
        if (!last) last = nd;
    }
    // page table update
    PT[page] = nd;
}

void printReport(int scheme) {
    double faultRate = 100.0 * faults / accesses;
    double totalTime = ((double)accesses * ACCESS_TIME + (double)faults * FAULT_TIME) * 1e-9;
    string labels[] = {
        "Scheme 1: Three static arrays\n",
        "Scheme 2: One static array of char\n",
        "Scheme 3: One static array of struct\n",
        "Scheme 4: Three dynamic arrays\n",
        "Scheme 5: One dynamic array of char\n",
        "Scheme 6: One dynamic array of struct\n"
    };
    cout << "+++ " << labels[scheme - 1];
    cout << "    Total number of memory accesses = " << accesses << '\n';
    cout << "    Total number of page faults = " << faults << '\n';
    cout << "    Page fault rate (percentage) = " << faultRate << '\n';
    cout << "    Total memory access time = " << totalTime << " sec" << "\n\n";
}

void scheme1() {
    int row_col = ROWS * COLS;
    int baseR = 0, baseG = row_col, baseB = row_col * 2, baser = row_col * 3, baseg = row_col * 4, baseb = row_col * 5;
    for (int i = 0; i < ROWS; i++) {
        for (int j = 0; j < COLS; j++) {
            int rowstart = max(0LL, i - k);
            int rowend = min((int)ROWS - 1, i + k);
            int colstart = max(0LL, j - k);
            int colend = min((int)COLS - 1, j + k);
            for (int row = rowstart; row <= rowend; row++) {
                for (int col = colstart; col <= colend; col++) {
                    int dx = row - i;
                    int dy = col - j;
                    if (dx * dx + dy * dy <= k * k) {
                        int off = row * COLS + col;
                        PageAcess(pagecal(baseR + off));
                        PageAcess(pagecal(baseG + off));
                        PageAcess(pagecal(baseB + off));
                    }
                }
            }
            int off = i * COLS + j;
            PageAcess(pagecal(baser + off));
            PageAcess(pagecal(baseg + off));
            PageAcess(pagecal(baseb + off));
        }
    }
}

void scheme2() {
    int baseRGB = 0, basergb = ROWS * COLS * 3;
    for (int i = 0; i < ROWS; i++) {
        for (int j = 0; j < COLS; j++) {
            int rowstart = max(0LL, i - k);
            int rowend = min((int)ROWS - 1, i + k);
            int colstart = max(0LL, j - k);
            int colend = min((int)COLS - 1, j + k);
            for (int row = rowstart; row <= rowend; row++) {
                for (int col = colstart; col <= colend; col++) {
                    int dx = row - i, dy = col - j;
                    if (dx * dx + dy * dy <= k * k) {
                        int off = row * COLS * 3 + col * 3;
                        PageAcess(pagecal(baseRGB + off));
                        PageAcess(pagecal(baseRGB + off + 1));
                        PageAcess(pagecal(baseRGB + off + 2));
                    }
                }
            }
            int off = i * COLS * 3 + j * 3;
            PageAcess(pagecal(basergb + off));
            PageAcess(pagecal(basergb + off + 1));
            PageAcess(pagecal(basergb + off + 2));
        }
    }
}

void scheme3() {
    int baseRGB = 0, basergb = 4 * ROWS * COLS;
    for (int i = 0; i < ROWS; i++) {
        for (int j = 0; j < COLS; j++) {
            int rowstart = max(0LL, i - k);
            int rowend = min((int)ROWS - 1, i + k);
            int colstart = max(0LL, j - k);
            int colend = min((int)COLS - 1, j + k);
            for (int row = rowstart; row <= rowend; row++) {
                for (int col = colstart; col <= colend; col++) {
                    int dx = row - i, dy = col - j;
                    if (dx * dx + dy * dy <= k * k) {
                        PageAcess(pagecal(baseRGB + (row * COLS + col) * 4));
                    }
                }
            }
            PageAcess(pagecal(basergb + (i * COLS + j) * 4));
        }
    }
}

void scheme4() {
    int baseRP = 0, baseR = ROWS * PTR_SIZE;
    int baseGP = baseR + ROWS*COLS, baseG = baseGP + ROWS * PTR_SIZE;
    int baseBP = baseG + ROWS*COLS, baseB = baseBP + ROWS * PTR_SIZE;
    int baserp = baseB + ROWS*COLS, baser = baserp + ROWS * PTR_SIZE;
    int basegp = baser + ROWS*COLS, baseg = basegp + ROWS * PTR_SIZE;
    int basebp = baseg + ROWS*COLS, baseb = basebp + ROWS * PTR_SIZE;
    // cout << baseb << '\n';
    for (int i = 0; i < ROWS; i++) {
        for (int j = 0; j < COLS; j++) {
            int rowstart = max(0LL, i - k);
            int rowend = min((int)ROWS - 1, i + k);
            int colstart = max(0LL, j - k);
            int colend = min((int)COLS - 1, j + k);
            for (int row = rowstart; row <= rowend; row++) {
                for (int col = colstart; col <= colend; col++) {
                    int dx = row - i, dy = col - j;
                    if (dx * dx + dy * dy <= k * k) {
                        PageAcess(pagecal(baseRP + row * PTR_SIZE));
                        PageAcess(pagecal(baseR + row * COLS + col));
                        PageAcess(pagecal(baseGP + row * PTR_SIZE));
                        PageAcess(pagecal(baseG + row * COLS + col));
                        PageAcess(pagecal(baseBP + row * PTR_SIZE));
                        PageAcess(pagecal(baseB + row * COLS + col));
                    }
                }
            }
            PageAcess(pagecal(baserp + i * PTR_SIZE));
            PageAcess(pagecal(baser + i * COLS + j));
            PageAcess(pagecal(basegp + i * PTR_SIZE));
            PageAcess(pagecal(baseg + i * COLS + j));
            PageAcess(pagecal(basebp + i * PTR_SIZE));
            PageAcess(pagecal(baseb + i * COLS + j));
        }
    }
}

void scheme5() {
    int baseRGBP = 0, baseRGB = ROWS * PTR_SIZE;
    int basergbp = baseRGB + 3 * ROWS * COLS, basergb = basergbp + ROWS * PTR_SIZE;
    for (int i = 0; i < ROWS; i++) {
        for (int j = 0; j < COLS; j++) {
            int rowstart = max(0LL, i - k);
            int rowend = min((int)ROWS - 1, i + k);
            int colstart = max(0LL, j - k);
            int colend = min((int)COLS - 1, j + k);
            for (int row = rowstart; row <= rowend; row++) {
                for (int col = colstart; col <= colend; col++) {
                    int dx = row - i, dy = col - j;
                    if (dx * dx + dy * dy <= k * k) {
                        int off = row * COLS * 3 + col * 3;
                        PageAcess(pagecal(baseRGBP + row * PTR_SIZE));
                        PageAcess(pagecal(baseRGB + off));
                        PageAcess(pagecal(baseRGBP + row * PTR_SIZE));
                        PageAcess(pagecal(baseRGB + off + 1));
                        PageAcess(pagecal(baseRGBP + row * PTR_SIZE));
                        PageAcess(pagecal(baseRGB + off + 2));
                    }
                }
            }
            int off = i * COLS * 3 + j * 3;
            PageAcess(pagecal(basergbp + i * PTR_SIZE));
            PageAcess(pagecal(basergb + off));
            PageAcess(pagecal(basergbp + i * PTR_SIZE));
            PageAcess(pagecal(basergb + off + 1));
            PageAcess(pagecal(basergbp + i * PTR_SIZE));
            PageAcess(pagecal(basergb + off + 2));
        }
    }
}

void scheme6() {
    int baseRGBP = 0, baseRGB = ROWS * PTR_SIZE;
    int basergbp = baseRGB + 4 * ROWS * COLS, basergb = basergbp + ROWS * PTR_SIZE;
    for (int i = 0; i < ROWS; i++) {
        for (int j = 0; j < COLS; j++) {
            int rowstart = max(0LL, i - k);
            int rowend = min((int)ROWS - 1, i + k);
            int colstart = max(0LL, j - k);
            int colend = min((int)COLS - 1, j + k);
            for (int row = rowstart; row <= rowend; row++) {
                for (int col = colstart; col <= colend; col++) {
                    int dx = row - i, dy = col - j;
                    if (dx * dx + dy * dy <= k * k) {
                        PageAcess(pagecal(baseRGBP + row * PTR_SIZE));
                        PageAcess(pagecal(baseRGB + (row * COLS + col) * 4));
                    }
                }
            }
            PageAcess(pagecal(basergbp + i * PTR_SIZE));
            PageAcess(pagecal(basergb + (i * COLS + j) * 4));
        }
    }
}

signed main(int arc, char* argv[]) {
    ios::sync_with_stdio(0); cin.tie(0); cout.tie(0);

    k = atoi(argv[1]);
    f = atoi(argv[2]);
    cout << "+++ k = " << k << ", f = " << f << "\n\n";

    LP = new Node[f + 1];

    resetLRU(); scheme1(); printReport(1);
    resetLRU(); scheme2(); printReport(2);
    resetLRU(); scheme3(); printReport(3);
    resetLRU(); scheme4(); printReport(4);
    resetLRU(); scheme5(); printReport(5);
    resetLRU(); scheme6(); printReport(6);

    delete[] LP;
    return 0;
}