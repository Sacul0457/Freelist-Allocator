#ifndef TREENODE_HEADER
#define TREENODE_HEADER

typedef struct FreeNode FreeNode;

void
avl_insert_node(FreeNode **root_ptr, FreeNode *node, const size_t size);

FreeNode *
avl_pop_most_suitable_node(FreeNode **root_ptr, const size_t size);

void
avl_delete_node(FreeNode **root_ptr, FreeNode *node, const size_t size);

#endif