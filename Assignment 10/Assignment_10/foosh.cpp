#include "diskutils.cpp"

using namespace std;

vector<string> tokenize(const string &line)
{
    vector<string> args;
    string cur;
    bool inParen = false;
    bool escaped = false;
    for (int i = 0; i < line.length(); i++)
    {
        char c = line[i];
        if (escaped)
        {
            cur += c;
            escaped = false;
        }
        else if (c == '\\')
        {
            escaped = true;
        }
        else if (c == '"' || c == '\'')
        {
            inParen = !inParen;
        }
        else if (isspace(c) && !inParen)
        {
            if (!cur.empty())
            {
                args.push_back(cur);
                cur.clear();
            }
        }
        else
        {
            cur += c;
        }
    }
    if (!cur.empty())
        args.push_back(cur);
    return args;
}

int main()
{
    joindisk();

    cout << "+++ Number of blocks = " << NBLOCKS << "\n";
    cout << "+++ Number of free blocks = " << NFREEBLOCKS << "\n";
    cout << "+++ First block of the root directory = " << RBN << "\n";

    unsigned int CBN = RBN;
    string CWD = "";

    string line;
    while (true)
    {
        cout << "[foosh] VD:" << CWD << "> ";
        if (!getline(cin, line))
            break;

        vector<string> args = tokenize(line);
        if (args.empty())
            continue;

        string cmd = args[0];

        if (cmd == "exit" || cmd == "quit")
        {
            break;
        }
        else if (cmd == "md" || cmd == "mkdir")
        {
            if (args.size() > 1)
            {
                disk_mkdir(args[1].c_str(), CBN);
            }
        }
        else if (cmd == "cd" || cmd == "chdir")
        {
            string path = (args.size() > 1) ? args[1] : "/";
            int new_cbn;
            bool success = false;

            if (path == "/")
            {
                new_cbn = RBN;
                success = true;
            }
            else if (path == ".")
            {
                new_cbn = CBN;
                success = true;
            }
            else if (path == "..")
            {
                struct metadata md;
                memcpy(&md, D + CBN * BLOCK_SIZE + 32, 32);
                new_cbn = md.firstblock;
                success = true;
            }
            else
            {
                unsigned int pb;
                char tmp[23];
                new_cbn = resolve_path(path.c_str(), CBN, &pb, tmp);

                if (new_cbn != -1)
                {
                    struct metadata check;
                    memcpy(&check, D + new_cbn * BLOCK_SIZE, 32);
                    if (check.type == 'd')
                    {
                        success = true;
                    }
                }
            }

            if (success)
            {
                CBN = new_cbn;

                if (CBN == RBN)
                {
                    CWD = "";
                }
                else
                {
                    string built_path = "";
                    unsigned int curr = CBN;
                    while (curr != RBN)
                    {
                        struct metadata parent_md;
                        memcpy(&parent_md, D + curr * BLOCK_SIZE + 32, 32);
                        unsigned int p = parent_md.firstblock;

                        struct metadata p_self;
                        memcpy(&p_self, D + p * BLOCK_SIZE, 32);
                        unsigned int search_curr = p;
                        string dir_name_part = "";
                        for (unsigned int i = 0; i < p_self.size; i++)
                        {
                            if (i > 0 && i % 32 == 0)
                                search_curr = read_fat(search_curr);
                            struct metadata item;
                            memcpy(&item, D + search_curr * BLOCK_SIZE + (i % 32) * 32, 32);
                            if (item.type == 'd' && item.firstblock == curr && strcmp(item.name, ".") != 0 && strcmp(item.name, "..") != 0)
                            {
                                dir_name_part = item.name;
                                break;
                            }
                        }
                        built_path = "/" + dir_name_part + built_path;
                        curr = p;
                    }
                    CWD = built_path;
                }
            }
            else
            {
                cout << "*** Error: unable to change to directory " << path << "\n";
            }
        }
        else if (cmd == "dir")
        {
            disk_ls(".", CBN, false);
        }
        else if (cmd == "ls")
        {
            string path = (args.size() > 1) ? args[1] : ".";
            disk_ls(path.c_str(), CBN, true);
        }
        else if (cmd == "cp" || cmd == "copy")
        {
            if (args.size() == 3)
            {
                disk_cp(args[1].c_str(), args[2].c_str(), CBN);
            }
            else
            {
                cout << "*** Error: cp requires source and destination\n";
            }
        }
        else if (cmd == "prn" || cmd == "type")
        {
            if (args.size() > 1)
            {
                disk_prn(args[1].c_str(), CBN);
            }
        }
        else
        {
            cout << "*** Error: Unknown command\n";
        }
    }

    memcpy(&NFREEBLOCKS, D + 4, 4);
    leavedisk();
    cout << "+++ Number of free blocks = " << NFREEBLOCKS << "\n";
    return 0;
}