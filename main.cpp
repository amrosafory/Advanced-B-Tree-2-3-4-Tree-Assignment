#include <iostream>
#include <fstream>
#include <cstring>
#include <cstdlib>
using namespace std;

int totalSplits = 0;

class BTreeNode {
public:
    int *keys;
    int t;
    BTreeNode **children;
    int n;
    bool leaf;

    BTreeNode(int _t, bool _leaf);

    void insertNonFull(int k);
    void splitChild(int i, BTreeNode *y);
    void traverse(ostream &out);
    void levelOrder(ostream &out);
    int height();
    void printLevel(int depth, int target, ostream &out);
    void clear();
    void save(ofstream &out);
    static BTreeNode* restore(ifstream &in, int t);
    bool search(int k);
};

BTreeNode::BTreeNode(int _t, bool _leaf) : t(_t), n(0), leaf(_leaf) {
    keys = new int[2 * t - 1];
    children = new BTreeNode *[2 * t];
    
    for (int i = 0; i < 2 * t; i++)
        children[i] = nullptr;
}

void BTreeNode::splitChild(int i, BTreeNode *y) {
    totalSplits++;

    // create node
    BTreeNode *newNode = new BTreeNode(y->t, y->leaf);
    newNode->n = t - 1;

    // copy right half of keys of y into node
    for (int j = 0; j < t - 1; j++)
        newNode->keys[j] = y->keys[j + t];
        
    // copy right non-leaf children of y into z
    if (!y->leaf)
        for (int j = 0; j < t; j++)
            newNode->children[j] = y->children[j + t];

    y->n = t - 1;

    // shift children of *this to the right
    for (int j = n; j >= i + 1; j--)
        children[j + 1] = children[j];
    
    children[i + 1] = newNode;

    // shift keys to the right
    for (int j = n - 1; j >= i; j--)
        keys[j + 1] = keys[j];

    // place the middle key in the parent node
    keys[i] = y->keys[t - 1];
    n++;
}

void BTreeNode::insertNonFull(int k) {
    int i = n - 1;

    if (leaf) {
        // shift keys right
        while (i >= 0 && keys[i] > k) {
            keys[i + 1] = keys[i];
            i--;
        }
        keys[i + 1] = k;
        n++;
    }
    else {
        // find correct child
        while (i >= 0 && keys[i] > k)
            i--;

        i++;
        
        // if full, split child
        if (children[i]->n == 2 * t - 1) {
            splitChild(i, children[i]);

            if (keys[i] < k)
                i++;
        }
        
        children[i]->insertNonFull(k);
    }
}

void BTreeNode::traverse(ostream &out) {
    int i;
    for (i = 0; i < n; i++) {
        // traverse left subtree
        if (!leaf)
            children[i]->traverse(out);
        
        // print key
        out << keys[i] << " ";
    }

    // traverse the right child
    if (!leaf)
        children[i]->traverse(out);
}

int BTreeNode::height() {
    if (leaf)
        return 0;
    
    return 1 + children[0]->height();
}

void BTreeNode::printLevel(int depth, int target, ostream &out) {
    if (depth == target) {
        out << "[";
        for (int i = 0; i < n; i++) {
            if (i)
                out << " ";
            out << keys[i];
        }
        out << "] ";
        return;
    }

    // call the function recursively for all children 
    if (!leaf)
        for (int i = 0; i <= n; i++)
            children[i]->printLevel(depth + 1, target, out);
}

void BTreeNode::levelOrder(ostream &out) {
    int h = height();

    for (int i = 0; i <= h; i++) {
        out << "Level " << i << ": ";
        printLevel(0, i, out);
        out << endl;
    }
}

void BTreeNode::clear() {
    // delete all children
    if (!leaf)
        for (int i = 0; i <= n; i++) {
            children[i]->clear();
            delete children[i];
            children[i] = nullptr;
        }

    n = 0;
}

void BTreeNode::save(ofstream &out) {
    // write node data
    out << n << " " << leaf;

    // write keys of current node to file
    for (int i = 0; i < n; i++)
        out << " " << keys[i];
    out << endl;

    // save all children
    if (!leaf)
        for (int i = 0; i <= n; i++)
            children[i]->save(out);
}

BTreeNode* BTreeNode::restore(ifstream &in, int t) {
    int n, isLeaf;
    in >> n >> isLeaf;

    // create node
    BTreeNode*node = new BTreeNode(t, isLeaf);
    node->n= n;

    // read keys
    for (int i = 0; i < n; i++)
        in >> node->keys[i];

    // store all children
    if (!isLeaf)
        for (int i = 0; i <= n; i++)
            node->children[i] = restore(in, t);

    return node;
}

bool BTreeNode::search(int k) {
    int i = 0;

    // find the first key greater than or equal to k
    while (i < n && k > keys[i])
        i++;

    // key is found
    if (i < n && keys[i] == k)
        return true;

    // key is not found
    if (leaf)
        return false;

    // search children
    return children[i]->search(k);
}

int main () {
    BTreeNode* root = nullptr;
    int t = 2;

    ifstream in("input.txt");
    if (!in) {
        cout << "Failed to open input.txt" << endl;
        return 1;
    }

    ofstream out("output.txt");
    if (!out) {
        cout << "Failed to open output.txt" << endl;
        return 1;
    }

    ofstream log("log.txt");
    if (!log) {
        cout << "Failed to open log.txt" << endl;
        return 1;
    }

    out << "=== After Each Operation ===" << endl << endl;
    log << "=== Operation File Log ===" << endl << endl;

    char line[100];
    while (in.getline(line, 100)) {
        if (line[0] == '\0')
            continue;

        int len = strlen(line);
        if (len > 0 && line[len - 1] == '\r')
            line[len - 1] = '\0';

        if (strcmp(line, "SAVE") == 0) {
            ofstream snapFile("snapshot.dat");
            root->save(snapFile);
            snapFile.close();
            
            out << "SAVE: tree serialized into snapshot.dat" << endl << endl;
        } else if (strcmp(line, "RESTORE") == 0) {
            root->clear();
            delete root;
            root = nullptr;

            ifstream snapFile("snapshot.dat");
            if (!snapFile) {
                cout << "Failed to open snapshot.dat" << endl;
            } else {
                root = BTreeNode::restore(snapFile, t);
                snapFile.close();

                if (root == nullptr)
                    cout << "ERROR: restore failed" << endl;
                else {
                    out << "RESTORE: tree rebuilt from snapshot.dat" << endl;
                    root->levelOrder(out);
                    out << endl;
                }
            }
        }
        else if (line[0] == 'I') {
            int val = atoi(line + 2);
            
            if (root == nullptr) {
                // initialize tree
                root = new BTreeNode(t, true);
                root->keys[0] = val;
                root->n = 1;
            }
            // check if root is full
            else if (root->n == 2 * t - 1) {
                // split root
                BTreeNode* newNode = new BTreeNode(t, false);
                newNode->children[0] = root;
                newNode->splitChild(0, root);

                // choose which subtree to insert value
                int i = (newNode->keys[0] < val) ? 1 : 0;
                newNode->children[i]->insertNonFull(val);
                root = newNode;
            }
            else {
                root->insertNonFull(val);
            }

            // print tree after inserting
            out << "Insert " << val << ":" << endl;
            root->levelOrder(out);
            out << endl;

            // log to file
            log << "Insert " << val << ":" << endl;
            root->levelOrder(log);
            log << "Number of splits: " << totalSplits << endl << endl;

        } else if (line[0] == 'S') {
            int val = atoi(line + 2);
            if (root == nullptr) {
                out << "Search " << val << ": Not found" << endl << endl;
            } else if (root->search(val)) {
                out << "Search " << val << ": Found" << endl << endl;
            } else {
                out << "Search " << val << ": Not found" << endl << endl;
            }
        } else if (line[0] == 'D') {
            // delete
        } else {
            continue;
        }
    }

    out << "=== Reverse Construction ===" << endl;

    int values[] = {10, 20, 5, 6, 12};
    int size = 5;

    out << "Original tree:" << endl;
    if (root == nullptr) {
        out << "(empty tree)" << endl << endl;
    } else {
        root->levelOrder(out);
        out << "Height: " << root->height() << endl;
        out << "Splits: " << totalSplits << endl << endl;
    }

    root->clear();
    delete root;
    root = nullptr;
    totalSplits = 0;

    for (int i = size - 1; i >= 0; i--) {
        // root is empty
        if (root == nullptr) {
            root = new BTreeNode(t, true);
            root->keys[0] = values[i];
            root->n = 1;
        }
        // root is full
        else if (root->n == 2 * t - 1) {
            BTreeNode* newNode = new BTreeNode(t, false);
            newNode->children[0] = root;
            newNode->splitChild(0, root);
            int index = (newNode->keys[0] < values[i]) ? 1 : 0;
            newNode->children[index]->insertNonFull(values[i]);
            root = newNode;
        }
        else {
            root->insertNonFull(values[i]);
        }
    }

    out << "Reverse order: " << endl;
    root->levelOrder(out);
    out << "Height: " << root->height() << endl;
    out << "Splits: " << totalSplits << endl;

    log << "Total splits = " << totalSplits << endl;

    in.close();
    out.close();
    log.close();
    return 0;
}