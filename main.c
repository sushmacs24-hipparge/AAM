
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#define MAXN 100005
#define HASH_SIZE (1 << 19)

typedef struct {
    uint64_t key;
    int start;
} HashEntry;

typedef struct {
    int u, v, next;
} Edge;

typedef struct {
    int child, root, oldSize;
} Change;

int parent[MAXN], sz[MAXN];
int components;
Change history[MAXN];
int top = 0;

int *head;
Edge *edges;
int edgeCount = 0, edgeCapacity = 0;

HashEntry table[HASH_SIZE];

uint64_t makeKey(int u, int v) {
    if (u > v) {
        int t = u;
        u = v;
        v = t;
    }
    return ((uint64_t)u << 32) | (uint32_t)v;
}

uint64_t hashValue(uint64_t x) {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) *
        0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) *
        0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

int getSlot(uint64_t key) {
    int pos = hashValue(key) & (HASH_SIZE - 1);

    while (table[pos].key != 0 &&
           table[pos].key != key) {
        pos = (pos + 1) & (HASH_SIZE - 1);
    }

    return pos;
}

void addEdge(int u, int v) {
    if (edgeCount == edgeCapacity) {
        edgeCapacity = edgeCapacity ?
                       edgeCapacity * 2 : 1024;

        edges = realloc(edges,
                        edgeCapacity * sizeof(Edge));

        if (!edges) exit(1);
    }

    edges[edgeCount].u = u;
    edges[edgeCount].v = v;
    edgeCount++;
}

void addInterval(int l, int r, int u, int v,
                 int base) {
    l += base;
    r += base + 1;

    while (l < r) {
        if (l & 1) {
            int id = l++;

            addEdge(u, v);
            edges[edgeCount - 1].next = head[id];
            head[id] = edgeCount - 1;
        }

        if (r & 1) {
            int id = --r;

            addEdge(u, v);
            edges[edgeCount - 1].next = head[id];
            head[id] = edgeCount - 1;
        }

        l >>= 1;
        r >>= 1;
    }
}

int find(int x) {
    while (parent[x] != x)
        x = parent[x];

    return x;
}

void unite(int a, int b) {
    a = find(a);
    b = find(b);

    if (a == b)
        return;

    if (sz[a] < sz[b]) {
        int t = a;
        a = b;
        b = t;
    }

    history[top].child = b;
    history[top].root = a;
    history[top].oldSize = sz[a];
    top++;

    parent[b] = a;
    sz[a] += sz[b];
    components--;
}

void rollback(int snap) {
    while (top > snap) {
        top--;

        int b = history[top].child;
        int a = history[top].root;

        parent[b] = b;
        sz[a] = history[top].oldSize;

        components++;
    }
}

void solve(int node, int base, int k) {
    int snap = top;

    for (int e = head[node]; e != -1;
         e = edges[e].next) {
        unite(edges[e].u, edges[e].v);
    }

    if (node >= base) {
        int time = node - base;

        if (time <= k)
            printf("%d ", components);
    } else {
        solve(node * 2, base, k);
        solve(node * 2 + 1, base, k);
    }

    rollback(snap);
}

int main() {
    int n, m, k;

    scanf("%d %d %d", &n, &m, &k);

    int base = 1;
    while (base < k + 1)
        base *= 2;

    head = malloc(2 * base * sizeof(int));

    for (int i = 0; i < 2 * base; i++)
        head[i] = -1;

    for (int i = 1; i <= n; i++) {
        parent[i] = i;
        sz[i] = 1;
    }

    components = n;

    // Read initial edges
    for (int i = 0; i < m; i++) {
        int u, v;
        scanf("%d %d", &u, &v);

        uint64_t key = makeKey(u, v);
        int p = getSlot(key);

        table[p].key = key;
        table[p].start = 0;
    }

    // Process events
    for (int i = 1; i <= k; i++) {
        int t, u, v;
        scanf("%d %d %d", &t, &u, &v);

        uint64_t key = makeKey(u, v);
        int p = getSlot(key);

        if (t == 1) {
            // Create edge
            table[p].key = key;
            table[p].start = i;
        } else {
            // Remove edge
            int start = table[p].start;

            addInterval(start, i - 1,
                        u, v, base);

            table[p].start = -1;
        }
    }

    // Add edges that are still active
    for (int i = 0; i < HASH_SIZE; i++) {
        if (table[i].key != 0 &&
            table[i].start >= 0) {

            uint64_t key = table[i].key;

            int u = (int)(key >> 32);
            int v = (int)(uint32_t)key;

            addInterval(table[i].start, k,
                        u, v, base);
        }
    }

    // Print component counts for times 0 to k
    solve(1, base, k);

    printf("\n");

    free(head);
    free(edges);

    return 0;
}
