#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>

typedef struct node
{
    struct node* next;
    struct node* prev;
    uint32_t key;
    uint32_t value;
    struct node* hash_next; 
} node_t;

typedef struct cache
{
    struct node* head;
    struct node* tail;
    uint32_t capacity;
    uint32_t size;
    struct node** hash_table;
} cache_t;


bool init_cache( cache_t* cache, uint32_t capacity );
node_t* allocate_node( uint32_t key, uint32_t value );
bool move_to_tail( cache_t* cache, node_t* node );
bool insert_to_tail( cache_t* cache, node_t* node );
bool insert_node_to_linked_list( cache_t* cache, node_t* new_node );
node_t* remove_from_head( cache_t* cache );
bool get( cache_t* cache, uint32_t key, uint32_t* return_val );
bool put( cache_t* cache, uint32_t key, uint32_t value );


bool get( cache_t* cache, uint32_t key, uint32_t* return_val )
{
    // function entry check - check pointers
    if (cache == NULL || return_val == NULL || cache->capacity == 0 || cache->hash_table == NULL)
    {
        return false;
    }
    
    // get the hash belong to the key
    uint32_t hash_index = key % cache->capacity;
    
    // the first node in the chain
    node_t* starting_node = cache->hash_table[hash_index];

    // scan for the matching node
    while (starting_node != NULL && starting_node->key != key )
    {
        starting_node = starting_node->hash_next;
    }
    // if arrive to NULL (node not found)
    if ( starting_node == NULL )
    {
        return false;
    }
    // move node to tail to be MRU
    if ( !move_to_tail( cache, starting_node ) )
    {
        return false;
    }
    // store the value and return
    *return_val = starting_node->value;
    return true;
}

bool put( cache_t* cache, uint32_t key, uint32_t value )
{
    if ( cache == NULL || cache->capacity == 0 || cache->hash_table == NULL )
    {
        return false;
    }

    uint32_t hash_index = key % cache->capacity;

    // if bucket is not empty
    if ( cache->hash_table[hash_index] != NULL )
    {
        // get the node address
        node_t* current_node = cache->hash_table[hash_index];
        
        // look for the node key
        while ( current_node != NULL )
        {
            // if key is found
            if ( current_node->key == key )
            {
                // update the value of the key
                current_node->value = value;

                // move the node to the tail
                if ( !move_to_tail( cache, current_node) )
                {
                    return false;
                }
                return true;
            }

            // if arrive to the last node exit - for not not overide it with NULL
            if ( current_node->hash_next == NULL )
            {
                break;
            }

            current_node = current_node->hash_next;
        }

        // if node is not found - allocate new node and chain it at the end
        node_t* new_node = allocate_node( key, value );

        // allocation check
        if ( new_node == NULL )
        {
            return false;
        }

        // assign the address to the hash pointer
        current_node->hash_next = new_node;

        if ( !insert_node_to_linked_list( cache, new_node ) )
        {
            return false;
        }
        return true;
    }

    // if bucket is empty 
    if ( cache->hash_table[hash_index] == NULL )
    {
        // allocate new node
        node_t* new_node = allocate_node( key, value );

        // allocation check
        if ( new_node == NULL )
        {
            return false;
        }

        // save the node address in the hash table
        cache->hash_table[hash_index] = new_node;

        if ( !insert_node_to_linked_list( cache, new_node ) )
        {
            return false;
        }
        return true;
    }
}

bool insert_node_to_linked_list( cache_t* cache, node_t* new_node )
{
    // if cache is full
    if ( cache->size == cache->capacity )
    {
        // remove the head - node address will be return
        node_t* node_to_remove = remove_from_head( cache );

        // insert to tail
        bool res = insert_to_tail( cache, new_node );
        
        if( res == false )
        {
            return false;
        }

        // calc the index of the first node in the chain ! important - still not the address of the node to remove
        uint32_t index = node_to_remove->key % cache->capacity;

        // the address of the starting node of the chain
        node_t* starting_node = cache->hash_table[index];
        
        // if the starting node is the only node in the chain - place NULL in the bucket
        if ( starting_node->hash_next == NULL )
        {
            cache->hash_table[index] = NULL;
            free(starting_node);
        }
        else
        {
            // search the node to be remove
            node_t* previous_node = NULL;
            while ( starting_node != node_to_remove )
            {
                previous_node = starting_node;
                starting_node = starting_node->hash_next;
            }
            // if the node we are searching is the first on chain 
            if ( previous_node == NULL )
            {
                // overide the first addrss to be the one of the next
                cache->hash_table[index] = starting_node->hash_next;
            }
            else
            {
                previous_node->hash_next = starting_node->hash_next;
                starting_node->hash_next = NULL;
            }
            free(starting_node);
        }
    }
    // if cache is not full yet
    else
    {   
        // insert to tail
        bool res = insert_to_tail( cache, new_node );
        
        if( res == false )
        {
            return false;
        }
    }
    return true;
}

// insert new node to the end - to be the new tail
bool insert_to_tail( cache_t* cache, node_t* node )
{
    if ( cache == NULL || node == NULL )
    {
        return false;
    }

    if ( cache->tail == NULL )
    {
        cache->tail = node;
        cache->tail->next = NULL;
        cache->tail->prev = NULL;
        cache->head = cache->tail;
    }
    else
    {
        node->prev = cache->tail;
        cache->tail->next = node;
        cache->tail = node;
        cache->tail->next = NULL;
    }
    cache->size++;
    return true;
}

// moving existing node from current position to the end as the new tail
bool move_to_tail( cache_t* cache, node_t* node )
{
    if ( cache == NULL || node == NULL )
    {
        return false;
    }
    
    // if node is tail - no change to do
    if ( node == cache->tail )
    {
        return true;
    }

    // if node is head
    if ( node == cache->head )
    {
        cache->head = cache->head->next;
        cache->head->prev = NULL;
        cache->tail->next = node;
        node->next = NULL;
        node->prev = cache->tail;
        cache->tail = node;
    }
    else
    {
        // if some other node
        (node->prev)->next = node->next;
        (node->next)->prev = node->prev;
        cache->tail->next = node;
        node->prev = cache->tail;
        cache->tail = node;
        cache->tail->next = NULL;
    }
    return true;
}

// the function will also return the node which removed
// it will be usefull for removing the key from the hash table
node_t* remove_from_head( cache_t* cache )
{
    if ( cache == NULL || cache->head == NULL )
    {
        return NULL;
    }

    node_t* original_head = cache->head;

    if ( cache->head->next == NULL)
    {
        cache->head = NULL;
        cache->tail = NULL;
        cache->size--;
        original_head->next = NULL;
        original_head->prev = NULL;
        return original_head;
    }

    cache->head = cache->head->next;
    cache->head->prev = NULL;
    cache->size--;

    original_head->next = NULL;
    original_head->prev = NULL;
    return original_head;
}

bool insert_to_head( cache_t* cache, node_t* node )
{
    if ( cache == NULL || node == NULL )
    {
        return false;
    }

    if ( cache->head == NULL )
    {
        cache->head = node;
        cache->tail = node;
    }
    else
    {
        node->next = cache->head;
        cache->head->prev = node;
        node->prev = NULL;
        cache->head = node;
    }
    
    cache->size++;
    return true;
}

node_t* allocate_node( uint32_t key, uint32_t value )
{
    node_t* new_node = (node_t*)malloc(sizeof(node_t));

    if ( new_node == NULL )
    {
        return NULL; 
    }
    new_node->key = key;
    new_node->value = value;
    new_node->next = NULL;
    new_node->prev = NULL;
    new_node->hash_next = NULL;
    return new_node;
}

bool init_cache( cache_t* cache, uint32_t capacity )
{
    if (cache == NULL || capacity == 0)
    {
        return false;
    }

    cache->hash_table = calloc( capacity, sizeof(node_t*));

    if ( cache->hash_table == NULL )
    {
        return false;
    }

    cache->capacity = capacity;
    cache->head = NULL;
    cache->tail = NULL;
    cache->size = 0;
    return true;
}

int main( void )
{
    cache_t cache;
  
    init_cache( &cache, 10 );

    return 0;
}