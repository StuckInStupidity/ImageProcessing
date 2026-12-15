#include <stdlib.h>
#include "solver.h"

typedef struct Node {
    struct Node *child[26];
    int word;
} Node;

static Node *node_new(void){
    Node *n = calloc(1, sizeof *n);
    n->word = -1;
    return n;
}

static void trie_free(Node *n){
    if(!n) return;
    for (int i = 0; i < 26; i++) trie_free(n->child[i]);
    free(n);
}

static int trie_insert(Node *root, const char *w, int idx){
    Node *cur = root;
    for (; *w; w++) {
        int c = *w - 'A';
        if (!cur->child[c]) cur->child[c] = node_new();
        cur = cur->child[c];
    }
    if (cur->word >= 0) return -1; // doublon : le premier garde sa place
    cur->word = idx;
    return 0;
}

static const int DX[8] = { 1, -1, 0,  0, 1, -1,  1, -1 };
static const int DY[8] = { 0,  0, 1, -1, 1, -1, -1,  1 };

int find_words(int m, int n, char **grid, char **words, int nwords, Pos *out){
    Node *root = node_new();

    int valid = 0;
    for (int i = 0; i < nwords; i++) {
        out[i] = (Pos){ -1, -1, -1, -1 };
        if (trie_insert(root, words[i], i) == 0) valid++;
    }

    int found = 0;
    for (int y = 0; y < m && found < valid; y++)
    for (int x = 0; x < n && found < valid; x++) {
        Node *start = root->child[grid[y][x] - 'A'];
        if (!start) continue;

        for (int d = 0; d < 8; d++) {
            Node *cur = start;
            int cx = x, cy = y;
            for (;;) {
                if (cur->word >= 0 && out[cur->word].x0 < 0) {
                    out[cur->word] = (Pos){ x, y, cx, cy };
                    found++;
                }
                cx += DX[d];
                cy += DY[d];
                if (cx < 0 || cx >= n || cy < 0 || cy >= m) break;
                if (!(cur = cur->child[grid[cy][cx] - 'A'])) break;
            }
        }
    }

    trie_free(root);
    return found;
}