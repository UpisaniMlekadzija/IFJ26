/**
 * Project : IFJ26 language compiler
 *
 * @brief Implementation of symtable
 * @author Martin Koval (xkovalm00)
 */

#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "symtable.h"

// tree stucture of the AVL tree node 
struct node
{
    symbol Psym;
    struct node *left;
    struct node *right;
    int height;    
};

// structure for symtable
struct symtbl
{
    struct node *root;
    int node_count;
};

// initialization for symtable struct
struct symtbl* init_symtable(void)
{
    struct symtbl *stbl = malloc(sizeof(struct symtbl));
    if (stbl == NULL) return NULL;

    stbl->node_count = 0;

    stbl->root = NULL;

    return stbl;
}

// new node creation
static struct node* create(const symbol *symbl)
{
    struct node *new_node = (struct node*) malloc (sizeof(struct node));

    if (new_node == NULL)  return NULL;

    size_t len = strlen(symbl->name) +1;
    char *name_copy = malloc(len);
    if (name_copy == NULL)
    {
        free(new_node);
        return NULL;
    }
    memcpy(name_copy, symbl->name, len);

    new_node->Psym = *symbl;
    new_node->Psym.name = name_copy;
    new_node->Psym.FCE_parameter_types = NULL;

    // copy of the fce parameter types 
    if (symbl->number_of_parameters > 0)
    {
        size_t size = (size_t)symbl->number_of_parameters * sizeof(data_type);
        new_node->Psym.FCE_parameter_types = malloc(size);
        if (new_node->Psym.FCE_parameter_types == NULL)
        {
            free(name_copy);
            free(new_node);
            return NULL;
        }
        memcpy(new_node->Psym.FCE_parameter_types, symbl->FCE_parameter_types, size);
    }

    new_node->left = NULL;
    new_node->right = NULL;
    new_node->height = 0;
    
    return new_node;
}

// find max value (used in tree_height) taken from IAL 2026/27 presentation 
static int max (int n1, int n2)
{
    return (n1 > n2) ? n1 : n2;
}

// return height of a node, taken from IAL 2026/27 presentation
static int height(struct node *n)
{
    if (n == NULL) return -1;

    return n->height;
}

// updates the stored height of a node
static void height_update(struct node *n)
{
    n->height = max(height(n->left), height(n->right)) + 1;
}

// balancing tree to be height balanced
static int balance_factor(struct node *n)
{
    int lh, rh;
    
    if (n == NULL)
    {
        return 0;
    }
    if (n->left == NULL)
    {
        lh = 0;
    }
    else
    {
        lh = n->left->height + 1;
    }

    if (n->right == NULL)
    {
        rh = 0;
    }
    else 
    {
        rh = n->right->height + 1;
    }

    return lh - rh;
}

// rotating tree to the left side
static struct node* rotate_left(struct node* root)
{
    struct node* right_child = root->right;
    root->right = right_child->left;
    right_child->left = root;

    height_update(root);
    height_update(right_child);

    return right_child;
}

// rotating tree to the right side
static struct node *rotate_right(struct node* root)
{
    struct node* left_child = root->left;
    root->left = left_child->right;
    left_child->right = root;

    height_update(root);
    height_update(left_child);

    return left_child;
}

// inserts node to the tree
static struct node* insert_node(struct node *root, const symbol *symbl, bool *end_state)
{
    if (root == NULL)
    {
        struct node *new_node = create(symbl);
        if (new_node == NULL)
        {
            return NULL;
        }
        root = new_node;
        *end_state = true;
        return new_node;
    }
    
    int cmp = strcmp(symbl->name, root->Psym.name);

    if (cmp > 0)
    {
        // inserts new node to the right side
        root->right = insert_node(root->right, symbl, end_state);

        // balances the tree by rotating it
        if (balance_factor(root) == -2)
        {
            if (strcmp(symbl->name, root->right->Psym.name) > 0)
            {
                root = rotate_left(root);
            }
            else
            {
                root->right = rotate_right(root->right);
                root = rotate_left(root);
            }
        }
    }
    else if (cmp == 0)
    {
        return root;
    }
    else
    {
        // inserts new node to the left side
        root->left = insert_node(root->left, symbl, end_state);

        // balances the tree by rotating it
        if (balance_factor(root) == 2)
        {
            if (strcmp(symbl->name, root->left->Psym.name) < 0)
            {
                root = rotate_right(root);
            }
            else
            {
                root->left = rotate_left(root->left);
                root = rotate_right(root);
            }
        }
    }

    // updates the heights of nodes
    height_update(root);
    return root;
}

// inserts symbol inside a node
bool insert_symbol(struct symtbl *stbl, symbol *sym)
{
    if (stbl == NULL || sym == NULL ||sym->name == NULL ||
    sym->number_of_parameters < 0 || 
    (sym->number_of_parameters > 0 && sym->FCE_parameter_types == NULL))
    {
        return false;
    }
    bool inserted = false;
    stbl->root = insert_node(stbl->root, sym, &inserted);
    
    if (inserted) stbl->node_count++;
    
    return inserted;
}

// searches for a node with specific key
static struct node* search_node(struct node *root, const char *key)
{
    if (root == NULL) return NULL;

    int res = strcmp(root->Psym.name, key);

    if (res == 0)
    {
        return root;
    }

    if (res < 0)
    {
        return search_node(root->right, key);
    }
    else
    {
        return search_node(root->left, key);
    }
}

// searches for specific symbol 
symbol* search_symbol(struct symtbl *stbl, const char *name)
{
    if (stbl == NULL || name == NULL) return NULL;

    struct node *temp = NULL;

    temp = search_node(stbl->root, name);
    if (temp == NULL) return NULL;

    return &temp->Psym;
}

// find the least valuable node inside the tree, taken from IAL 2025/26 presentation
static struct node *BVSmin(struct node *root)
{
    if (root->left == NULL)
    {
        return root;
    }
    else
    {
        return BVSmin(root->left);
    }
}

// deletes one node with a specific key and send end_state back (used for specific node deletion)
static struct node *delete_node(struct node *root, const char *name, bool *end_state)
    {
    if (root == NULL) return NULL;

    int cmp = strcmp(name, root->Psym.name);

    if (cmp < 0)
    {
        root->left = delete_node(root->left, name, end_state);
    }    
    else if (cmp > 0)
    {
        root->right = delete_node(root->right, name, end_state);
    }
    else
    {
        *end_state = true;

        if ((root->left == NULL) || (root->right == NULL))
        {
            struct node *temp = root->left ? root->left : root->right;
        
            free(root->Psym.name);
            free(root->Psym.FCE_parameter_types);

            if (temp == NULL)
            {
                temp = root;
                root = NULL;
            }
            else
            {
                *root = *temp;
            }
            free(temp);
        }
        else
        {
            struct node *temp = BVSmin(root->right);

            symbol tmp = root->Psym;
            root->Psym = temp->Psym;
            temp->Psym = tmp;

            root->right = delete_node(root->right, temp->Psym.name, end_state);
        }
    }

    if (root == NULL) return NULL;

    height_update(root);

    int balance = balance_factor(root);
    if (balance > 1 && balance_factor(root->left) >= 0)
    {
        return rotate_right(root);
    }
    else if (balance > 1 && balance_factor(root->left) < 0)
    {
        root->left = rotate_left(root->left);
        return rotate_right(root);
    }
    else if (balance < -1 && balance_factor(root->right) <= 0)
    {
        return rotate_left(root);
    }
    else if (balance < -1 && balance_factor(root->right) > 0)
    {
        root->right = rotate_right(root->right);
        return rotate_left(root);
    }

    return root;
}

// deletes a specific symbol
bool delete_symbol(struct symtbl *stbl, const char *name)
{
    bool deleted = false;
    if (stbl == NULL || name == NULL) return deleted;

    stbl->root = delete_node(stbl->root, name, &deleted);

    if (deleted) stbl->node_count--;
    
    return deleted;

}

// destroys node (used for deleting whole tree) taken from IAL 2026/27 presentation 
static void DestroyR(struct node *node)
{
    if (node != NULL)
    {
        DestroyR(node->left);
        DestroyR(node->right);
        free(node->Psym.name);
        free(node->Psym.FCE_parameter_types);
        free(node);
    }
}

// destroys symtable 
void kill_symtable(struct symtbl **stbl)
{
    if (stbl == NULL || *stbl == NULL) return;

    DestroyR((*stbl)->root);
    free(*stbl);
    *stbl = NULL;
}

