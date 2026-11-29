#include "avlset.h"
#include <stdlib.h>

#define AVL_STACK_MAX 128

typedef struct Node
{
    int32_t key;
    int32_t height;
    uint32_t size;
    int64_t sum;
    struct Node *left;
    struct Node *right;
} Node;

struct AvlSet
{
    Node *root;
};

static int node_height(const Node *n) { return n ? n->height : 0; }
static uint32_t node_size(const Node *n) { return n ? n->size : 0; }
static int64_t node_sum(const Node *n) { return n ? n->sum : 0; }

static void update(Node *n)
{
    int hl = node_height(n->left), hr = node_height(n->right);
    n->height = 1 + (hl > hr ? hl : hr);
    n->size = 1u + node_size(n->left) + node_size(n->right);
    n->sum = (int64_t)n->key + node_sum(n->left) + node_sum(n->right);
}

static Node *rotate_right(Node *y)
{
    Node *x = y->left, *t2 = x->right;
    x->right = y;
    y->left = t2;
    update(y); update(x);
    return x;
}
static Node *rotate_left(Node *x)
{
    Node *y = x->right, *t2 = y->left;
    y->left = x;
    x->right = t2;
    update(x); update(y);
    return y;
}
static Node *rebalance(Node *n)
{
    update(n);
    int bf = node_height(n->right) - node_height(n->left);
    if (bf > 1){
        if (node_height(n->right->left) > node_height(n->right->right)) n->right = rotate_right(n->right);
        return rotate_left(n);
    }
    if (bf < -1){
        if (node_height(n->left->right) > node_height(n->left->left)) n->left = rotate_left(n->left);
        return rotate_right(n);
    }
    return n;
}

static Node *new_node(int32_t key)
{
    Node *n = malloc(sizeof(Node));
    if (!n) return NULL;
    n->key = key;
    n->height = 1;
    n->size = 1;
    n->sum = key;
    n->left = n->right = NULL;
    return n;
}

static Node *join3(Node *L, Node *mid, Node *R)
{
    Node *path[AVL_STACK_MAX];
    int side[AVL_STACK_MAX];
    int depth = 0;

    while (1){
        int hl = node_height(L), hr = node_height(R);
        if (hl > hr + 1){
            path[depth] = L;
            side[depth] = 0;
            depth++;
            L = L->right;
        } else if (hr > hl + 1){
            path[depth] = R;
            side[depth] = 1;
            depth++;
            R = R->left;
        } else {
            break;
        }
    }

    mid->left = L;
    mid->right = R;
    Node *root = rebalance(mid);

    while (depth > 0)
    {
        depth--;
        Node *n = path[depth];
        if (side[depth] == 0) n->right = root;
        else n->left = root;
        root = rebalance(n);
    }
    return root;
}

static void split_lt(Node *t, int32_t key, Node **L, Node **R)
{
    Node *path[AVL_STACK_MAX];
    int side[AVL_STACK_MAX];
    int depth = 0;
    Node *cur = t;
    while (cur){
        path[depth] = cur;
        if (cur->key < key){
            side[depth] = 1;
            cur = cur->right;
        } else {
            side[depth] = 0;
            cur = cur->left;
        } 
        depth++;
    }
    Node *L_acc = NULL, *R_acc = NULL;
    while (depth > 0){
        depth--;
        Node *n = path[depth];
        if (side[depth] == 1) L_acc = join3(n->left, n, L_acc);
        else R_acc = join3(R_acc, n, n->right);
    }
    *L = L_acc;
    *R = R_acc;
}

static void split_le(Node *t, int32_t key, Node **L, Node **R)
{
    Node *path[AVL_STACK_MAX];
    int side[AVL_STACK_MAX];
    int depth = 0;
    Node *cur = t;
    while (cur){
        path[depth] = cur;
        if (cur->key <= key){
            side[depth] = 1;
            cur = cur->right;
        } else {
            side[depth] = 0;
            cur = cur->left;
        }
        depth++;
    }
    Node *L_acc = NULL, *R_acc = NULL;
    while (depth > 0){
        depth--;
        Node *n = path[depth];
        if (side[depth] == 1) L_acc = join3(n->left, n, L_acc);
        else R_acc = join3(R_acc, n, n->right);
    }
    *L = L_acc;
    *R = R_acc;
}

static Node *pop_max(Node *t, Node **maxOut)
{
    if (!t){
        *maxOut = NULL;
        return NULL;
    }
    Node *path[AVL_STACK_MAX];
    int depth = 0;
    Node *cur = t;
    while (cur->right){
        path[depth++] = cur;
        cur = cur->right;
    }
    *maxOut = cur;
    Node *new_root = cur->left;
    while (depth > 0){
        depth--;
        path[depth]->right = new_root;
        new_root = rebalance(path[depth]);
    }
    return new_root;
}

static Node *join(Node *L, Node *R)
{
    if (!L) return R;
    if (!R) return L;

    Node *path[AVL_STACK_MAX];
    int side[AVL_STACK_MAX]; 
    int depth = 0;
    Node *result = NULL;

    while (1){
        int hl = node_height(L), hr = node_height(R);
        if (hl > hr + 1){
            path[depth] = L;
            side[depth] = 0;
            depth++;
            L = L->right;
            if (!L){
                result = R;
                break;
            }
        } else if (hr > hl + 1){
            path[depth] = R;
            side[depth] = 1;
            depth++;
            R = R->left;
            if (!R)
            {
                result = L;
                break;
            }
        } else {
            Node *maxL;
            Node *newL = pop_max(L, &maxL);
            maxL->left = newL;
            maxL->right = R;
            result = rebalance(maxL);
            break;
        }
    }

    while (depth > 0){
        depth--;
        Node *n = path[depth];
        if (side[depth] == 0) n->right = result;
        else n->left = result;
        result = rebalance(n);
    }
    return result;
}

static void free_tree(Node *root)
{
    if (!root) return;
    Node *stack[AVL_STACK_MAX];
    int top = 0;
    stack[top++] = root;
    while (top > 0){
        Node *n = stack[--top];
        Node *l = n->left, *r = n->right;
        free(n);
        if (l) stack[top++] = l;
        if (r) stack[top++] = r;
    }
}

static Node *insert_iter(Node *root, int32_t key)
{
    if (!root) return new_node(key);

    Node *path[AVL_STACK_MAX];
    int side[AVL_STACK_MAX];
    int depth = 0;
    Node *cur = root;

    while (cur){
        if (key < cur->key){
            path[depth] = cur;
            side[depth] = 0;
            depth++;
            if (!cur->left)
            {
                cur->left = new_node(key);
                break;
            }
            cur = cur->left;
        } else if (key > cur->key){
            path[depth] = cur;
            side[depth] = 1;
            depth++;
            if (!cur->right){
                cur->right = new_node(key);
                break;
            }
            cur = cur->right;
        } else {
            return root;
        }
    }

    for (int i = depth - 1; i >= 0; i--){
        Node *n = path[i];
        Node *newsub = rebalance(n);
        if (i == 0) root = newsub;
        else if (side[i - 1] == 0) path[i - 1]->left = newsub;
        else path[i - 1]->right = newsub;
    }
    return root;
}

static Node *delete_iter(Node *root, int32_t key)
{
    if (!root) return NULL;

    Node *path[AVL_STACK_MAX];
    int side[AVL_STACK_MAX];
    int depth = 0;
    Node *cur = root;

    while (cur && cur->key != key){
        path[depth] = cur;
        if (key < cur->key){
            side[depth] = 0;
            cur = cur->left;
        } else {
            side[depth] = 1;
            cur = cur->right;
        }
        depth++;
    }
    if (!cur) return root;

    if (!cur->left && !cur->right){
        if (depth == 0){
            free(cur);
            return NULL;
        }
        Node *parent = path[depth - 1];
        if (side[depth - 1] == 0) parent->left = NULL;
        else parent->right = NULL;
        free(cur);
    } else if (!cur->left || !cur->right){
        Node *child = cur->left ? cur->left : cur->right;
        if (depth == 0){
            free(cur);
            return child;
        }
        Node *parent = path[depth - 1];
        if (side[depth - 1] == 0) parent->left = child;
        else parent->right = child;
        free(cur);
    } else {
        path[depth] = cur;
        side[depth] = 1;
        depth++;
        Node *succ = cur->right;
        while (succ->left){
            path[depth] = succ;
            side[depth] = 0;
            depth++;
            succ = succ->left;
        }
        cur->key = succ->key;
        Node *succ_child = succ->right;
        if (side[depth - 1] == 0) path[depth - 1]->left = succ_child;
        else path[depth - 1]->right = succ_child;
        free(succ);
    }

    for (int i = depth - 1; i >= 0; i--){
        Node *n = path[i];
        Node *newsub = rebalance(n);
        if (i == 0) root = newsub;
        else if (side[i - 1] == 0) path[i - 1]->left = newsub;
        else path[i - 1]->right = newsub;
    }
    return root;
}

AvlSet *avlset_create(void) { return calloc(1, sizeof(AvlSet)); }

void avlset_clear(AvlSet *set)
{
    if (!set) return;
    free_tree(set->root);
    set->root = NULL;
}

void avlset_destroy(AvlSet *set)
{
    if (!set) return;
    avlset_clear(set);
    free(set);
}

void avlset_insert(AvlSet *set, int32_t key)
{
    if (!set) return;
    set->root = insert_iter(set->root, key);
}

void avlset_delete(AvlSet *set, int32_t key)
{
    if (!set) return;
    set->root = delete_iter(set->root, key);
}

bool avlset_exists(const AvlSet *set, int32_t key)
{
    if (!set) return false;
    Node *t = set->root;
    while (t){
        if (key < t->key) t = t->left;
        else if (key > t->key) t = t->right;
        else return true;
    }
    return false;
}

bool avlset_next(const AvlSet *set, int32_t key, int32_t *result)
{
    if (!set) return false;
    Node *t = set->root;
    bool found = false;
    int32_t best = 0;
    while (t){
        if (t->key > key){
            best = t->key;
            found = true;
            t = t->left;
        } else t = t->right;
    } if (found) *result = best;
    return found;
}

bool avlset_prev(const AvlSet *set, int32_t key, int32_t *result)
{
    if (!set) return false;
    Node *t = set->root;
    bool found = false;
    int32_t best = 0;
    while (t){
        if (t->key < key){
            best = t->key;
            found = true;
            t = t->right;
        } else t = t->left;
    }
    if (found) *result = best;
    return found;
}

bool avlset_kth(const AvlSet *set, uint32_t k, int32_t *result)
{
    if (!set) return false;
    Node *t = set->root;
    while (t){
        uint32_t ls = node_size(t->left);
        if (k < ls) t = t->left;
        else if (k == ls){
            *result = t->key;
            return true;
        } else {
            k -= ls + 1u;
            t = t->right;
        }
    }
    return false;
}

uint32_t avlset_rank(const AvlSet *set, int32_t key)
{
    if (!set) return 0;
    Node *t = set->root;
    uint32_t r = 0;
    while (t){
        if (key <= t->key) t = t->left;
        else{
            r += node_size(t->left) + 1u;
            t = t->right;
        }
    }
    return r;
}

uint32_t avlset_range_count(const AvlSet *set, int32_t left, int32_t right)
{
    if (!set || left > right) return 0;
    Node *t = set->root;
    uint32_t cnt_le = 0;
    while (t)
    {
        if (t->key <= right){
            cnt_le += node_size(t->left) + 1u;
            t = t->right;
        } else t = t->left;
    }
    return cnt_le - avlset_rank(set, left);
}

int64_t avlset_range_sum(const AvlSet *set, int32_t left, int32_t right)
{
    if (!set || left > right) return 0;
    Node *t = set->root;
    int64_t s_le = 0;
    while (t){
        if (t->key <= right){
            s_le += node_sum(t->left) + t->key;
            t = t->right;
        } else t = t->left;
    }
    int64_t s_lt = 0;
    t = set->root;
    while (t){
        if (t->key < left){
            s_lt += node_sum(t->left) + t->key;
            t = t->right;
        } else t = t->left;
    }
    return s_le - s_lt;
}

void avlset_delete_range(AvlSet *set, int32_t left, int32_t right)
{
    if (!set || left > right) return;
    Node *L, *mid, *M, *R;
    split_lt(set->root, left, &L, &mid);
    split_le(mid, right, &M, &R);
    free_tree(M);
    set->root = join(L, R);
}