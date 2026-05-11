#include <unistd.h>
#include <pthread.h>
#include <string.h>

#include <stdio.h>

typedef char ALIGN[16];

union header {
    struct {
        size_t size;
        unsigned is_free;
        union header *next;
    } s;
    ALIGN stub; // for 16 byte alignment in 32-bit systems
};

typedef union header header_t;

header_t *head, *tail;

pthread_mutex_t global_malloc_lock;

header_t *get_free_block(size_t size) {
    // Grabs a free block from linked list that satisfies requested size
    header_t *curr = head;
    while (curr) {
        if (curr->s.is_free && curr->s.size >= size)
            return curr;
        curr = curr->s.next;
    }
    return NULL;
}

void *mymalloc(size_t size) {
    size_t total_size;
    void *block;
    header_t *header;

    if (!size)
        return NULL;

    pthread_mutex_lock(&global_malloc_lock);
    header = get_free_block(size);

    /*
    We check if there is already a free block in our linked list of 
    blocks. If there is one that satisfies the size requested then we 
    set that as 'not free' and return its address.
    */

    if (header) {
        header->s.is_free = 0;
        pthread_mutex_unlock(&global_malloc_lock);
        return (void *)(header + 1); // Points to byte right after end of header
    }

    /*
    Didn't find a free block? Create new using sbrk(). The increment will be
    size of the header + requested size.
    */
    total_size = sizeof(header_t) + size;
    block = sbrk(total_size);

    if (block == (void *) -1) {
        pthread_mutex_unlock(&global_malloc_lock);
        return NULL;
    }

    // Set details and linked list
    header = block;
    header->s.size = size;
    header->s.is_free = 0;
    
    header->s.next = NULL;

    if (!head)
        head = header;
    if (tail)
        tail->s.next = header;
    tail = header;
    
    pthread_mutex_unlock(&global_malloc_lock);
    
    return (void *)(header + 1);
}

void myfree(void *block) {
    header_t *header, *tmp;
    void *programbreak;

    if (!block)
        return;

    pthread_mutex_lock(&global_malloc_lock);
    header = (header_t *)block - 1;

    programbreak = sbrk(0);

    /*
    We check if the block that is requested to be freed ends at the
    programbreak (brk) pointer. If it does we release it to the OS.
    Else, we just set the `is_free` flag to true.

    Also, typecasting block to (char *) because we can't do pointer
    arithmetic with (void *)
    */
    if ((char *)block + header->s.size == programbreak) {
        if (head == tail) {
            head = tail = NULL;
        } else {
            tmp = head;
            while (tmp) {
                if (tmp->s.next == tail) {
                    tmp->s.next = NULL;
                    tail = tmp;
                }
                tmp = tmp->s.next;
            }
        }

        // release
        sbrk(0 - sizeof(header_t) - header->s.size);
        pthread_mutex_unlock(&global_malloc_lock);

        return;
    }

    header->s.is_free = 1;
    pthread_mutex_unlock(&global_malloc_lock);
}

void *mycalloc(size_t num, size_t nsize) {
    size_t size;
    void *block;

    if (!num || !nsize)
        return NULL;

    size = num * nsize;
    if (nsize != size / num) // overflow check
        return NULL;

    block = mymalloc(size);
    if (!block)
        return NULL;

    memset(block, 0, size); // set block values to zero
    return block;
}

void *myrealloc(void *block, size_t size) {
    header_t *header;
    void *reblock;

    if (!block || !size)
        return NULL;

    header = (header_t *)block - 1;

    /*
    If the new requested size is less than the original block's size
    we don't do anything and return it as is.
    Else, we malloc a new block of the requested size, copy the contents
    of the old block to the new one and free the old block.
    */
    if (header->s.size >= size)
        return block;

    reblock = mymalloc(size);
    if (reblock) {
        memcpy(reblock, block, header->s.size);
        myfree(block);
    }

    return reblock;
}

void print_mem_list()
{
	header_t *curr = head;
	printf("head = %p, tail = %p \n", (void *)head, (void *)tail);
	while(curr) {
		printf("addr = %p, size = %zu, is_free=%u, next=%p\n",
			(void*)curr, curr->s.size, curr->s.is_free, (void *)curr->s.next);
		curr = curr->s.next;
	}
}