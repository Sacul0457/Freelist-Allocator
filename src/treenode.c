// implementation for avl tree, functions and friends of free nodes
#include <stddef.h>
#include <stdlib.h>
#include <assert.h>
#include <stdio.h>

#include "allocator.h"
#include "treenode.h"


#define NODE_HEIGHT(node) ((node) == NULL? 0 : (node)->tree.height)
#define BALANCE_FACTOR(node) ((node) == NULL? 0 : NODE_HEIGHT((node)->tree.left) - NODE_HEIGHT((node)->tree.right))
#define max(a, b) ((a) > (b)? (a) : (b))



#define REBALANCE_AVL_TREE(root)                                        \
    do {                                                                \
        (root)->tree.height = 1 + max(NODE_HEIGHT((root)->tree.left),   \
                                    NODE_HEIGHT((root)->tree.right)     \
                                    );                                  \
        const int b_factor = BALANCE_FACTOR((root));                    \
        if (b_factor > 1) {                                             \
            if (BALANCE_FACTOR((root)->tree.left) >= 0) {               \
                return right_rotate((root));                            \
            }                                                           \
            else {                                                      \
                (root)->tree.left = left_rotate((root)->tree.left);     \
                return right_rotate((root));                            \
            }                                                           \
        }                                                               \
        else if (b_factor < -1) {                                       \
            if (BALANCE_FACTOR((root)->tree.right) <= 0) {              \
                return left_rotate((root));                             \
            }                                                           \
            else {                                                      \
                (root)->tree.right = right_rotate((root)->tree.right);  \
                return left_rotate((root));                             \
            }                                                           \
        }                                                               \
    } while (0)


static inline FreeNode *
left_rotate(FreeNode *node) {
    assert(node->tree.right != NULL);

    FreeNode *b = node->tree.right;
    FreeNode *y = b->tree.left;

    b->tree.left = node;
    node->tree.right = y;


    node->tree.height = 1 + max(NODE_HEIGHT(node->tree.left), NODE_HEIGHT(node->tree.right));
    b->tree.height = 1 + max(NODE_HEIGHT(b->tree.left), NODE_HEIGHT(b->tree.right));
    return b;
}

            
static inline FreeNode *
right_rotate(FreeNode *node) {
    assert(node->tree.left != NULL);

    FreeNode *b = node->tree.left;
    FreeNode *y = b->tree.right;

    b->tree.right = node;
    node->tree.left = y;


    node->tree.height = 1 + max(NODE_HEIGHT(node->tree.right), NODE_HEIGHT(node->tree.left));
    b->tree.height = 1 + max(NODE_HEIGHT(b->tree.right), NODE_HEIGHT(b->tree.left));
    return b;
}



static inline FreeNode *
_insert_node(FreeNode *root, FreeNode *node, const size_t size)
{
    if (root == NULL) {
        node->tree.left = NULL;
        node->tree.right = NULL;
        node->tree.height = 1;
        node->tree.next = NULL;
        return node;
    }


    const size_t root_size = GET_HEADER_SIZE(root);
    if (size < root_size) {
        root->tree.left = _insert_node(root->tree.left, node, size);
    }
    else if (size > root_size) {
        root->tree.right = _insert_node(root->tree.right, node, size);
    }
    else {
        node->tree.next = root->tree.next;
        root->tree.next = node;
        return root;
    }

    REBALANCE_AVL_TREE(root);
    return root;
}

void
avl_insert_node(FreeNode **root, FreeNode *node, const size_t size)
{
    *root = _insert_node(*root, node, size);
}




static inline FreeNode *
_detach_smallest(FreeNode *root, FreeNode **out_smallest)
{
    if (root->tree.left == NULL) {
        *out_smallest = root;
        return root->tree.right;
    }

    root->tree.left = _detach_smallest(root->tree.left, out_smallest);

    REBALANCE_AVL_TREE(root);
    return root;
}


#define _REMOVE_NODE_FROM_SUBTREE(root)                                         \
    do {                                                                        \
        if ((root)->tree.left == NULL) {                                        \
            return (root)->tree.right;                                          \
        }                                                                       \
        else if ((root)->tree.right == NULL) {                                  \
            return (root)->tree.left;                                           \
        }                                                                       \
        else {                                                                  \
            FreeNode *temp = NULL;                                              \
            FreeNode *new_right = _detach_smallest((root)->tree.right, &temp);  \
            temp->tree.left = (root)->tree.left;                                \
            temp->tree.right = new_right;                                       \
            (root) = temp;                                                      \
        }                                                                       \
    } while (0)


static inline FreeNode *
_get_pop_node(FreeNode *root, const size_t size, FreeNode **out_node)
{
    if (root == NULL) {
        return NULL;
    }

    const size_t root_size = GET_HEADER_SIZE(root);

    if (size > root_size) {
        root->tree.right = _get_pop_node(root->tree.right, size, out_node);
    }
    else {
        if (size < root_size) {
            root->tree.left = _get_pop_node(root->tree.left, size, out_node);
            if (*out_node != NULL) {
                goto rebalance;
            }
        }

        // Either size == root_size or no node on the left was >= size
        if (root->tree.next != NULL) {
            FreeNode *res = root->tree.next;
            root->tree.next = res->tree.next;
            res->tree.next = NULL;
            *out_node = res;
            return root;
        }

        // remove node
        *out_node = root;
        _REMOVE_NODE_FROM_SUBTREE(root);
    }

rebalance:
    REBALANCE_AVL_TREE(root);
    return root;
}

FreeNode *
avl_pop_most_suitable_node(FreeNode **root_ptr, const size_t size)
{
    FreeNode *out = NULL;
    *root_ptr = _get_pop_node(*root_ptr, size, &out);
    return out;
}




static inline FreeNode *
_delete_node(FreeNode *root, FreeNode *node, const size_t size)
{
    if (root == NULL) {
        return NULL;
    }

    const size_t root_size = GET_HEADER_SIZE(root);

    if (size < root_size) {
        root->tree.left = _delete_node(root->tree.left, node, size);
    }
    else if (size > root_size) {
        root->tree.right = _delete_node(root->tree.right, node, size);
    }
    else {
        if (root != node) {
            FreeNode *prev = root;
            FreeNode *curr = root->tree.next;
            while (curr != NULL) {

                if (curr == node) {
                    prev->tree.next = curr->tree.next;
                    curr->tree.next = NULL;
                    return root;
                }

                prev = curr;
                curr = curr->tree.next;
            }
            fprintf(stderr, "Error (_delete_node): Node cannot be found in avl tree\n");
            abort();
        }

        // fast path: remove linked list rather than modify the tree
        if (root->tree.next != NULL) {
            FreeNode *promoted = root->tree.next;

            promoted->tree.left = root->tree.left;
            promoted->tree.right = root->tree.right;
            promoted->tree.height = root->tree.height;

            root->tree.next = NULL;

            return promoted;
        }

        // remove node
        _REMOVE_NODE_FROM_SUBTREE(root);
    }

    REBALANCE_AVL_TREE(root);
    return root;
}

void
avl_delete_node(FreeNode **root_ptr, FreeNode *node, const size_t size)
{
    assert(root_ptr != NULL && node != NULL);
    *root_ptr = _delete_node(*root_ptr, node, size);
}