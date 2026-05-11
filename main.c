#include <stdio.h>
#include <string.h>

void print_mem_list();
void *mymalloc(size_t size);
void myfree(void *block);
void *mycalloc(size_t num, size_t nsize);
void *myrealloc(void *block, size_t size);

int main(void) {
    char *a = mymalloc(64);
    strcpy(a, "hello");
    printf("malloc:   %s\n", a);

    print_mem_list();
    printf("\n");

    a = myrealloc(a, 128);
    printf("realloc:  %s\n", a);

    print_mem_list();
    printf("\n");

    int *b = mycalloc(4, sizeof(int));
    printf("calloc:   %d %d %d %d\n", b[0], b[1], b[2], b[3]);

    print_mem_list();
    printf("\n");

    myfree(a);
    myfree(b);
    printf("free:\n");

    print_mem_list();

    return 0;
}