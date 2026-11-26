/*
 * Freeing every other small block leaves holes that sit between live blocks. On current glibc
 * (2.44+, where fastbins are gone and each tcache bin holds 16 entries), freeing 131,072 blocks of
 * 256 bytes overflows tcache into uncoalesced arena chunks. A later 4096-byte request cannot fit
 * any 256-byte hole, so glibc grows the heap although half of it is free. Later 256-byte requests
 * reuse the free space without growing the heap. mallinfo2() reports both figures exactly, so
 * every run prints the same numbers.
 */

#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>

#define SMALL_SIZE 256
#define LARGE_SIZE 4096
#define TOTAL_MIB 64
#define BYTES_PER_MIB (1024 * 1024)

struct node {
    struct node *next;
};

static void report(const char *step)
{
    const struct mallinfo2 info = mallinfo2();
    const size_t heap = info.arena + info.hblkhd;

    printf("%-26s heap %4zu MiB, free %4zu MiB\n", step, heap / BYTES_PER_MIB,
           info.fordblks / BYTES_PER_MIB);
}

static void push_nodes(struct node **mut_head, size_t size, size_t count)
{
    for (size_t i = 0; i < count; ++i) {
        struct node *node = malloc(size);

        if (node == NULL) {
            fprintf(stderr, "allocation failed after %zu blocks of %zu bytes\n", i, size);
            exit(EXIT_FAILURE);
        }
        node->next = *mut_head;
        *mut_head = node;
    }
}

static void free_every_other(struct node *mut_head)
{
    for (struct node *kept = mut_head; kept != NULL && kept->next != NULL; kept = kept->next) {
        struct node *dropped = kept->next;

        kept->next = dropped->next;
        free(dropped);
        dropped = NULL;
    }
}

static void free_nodes(struct node *mut_head_nullable)
{
    struct node *next = mut_head_nullable;

    while (next != NULL) {
        struct node *node = next;

        next = node->next;
        free(node);
        node = NULL;
    }
}

int main(void)
{
#if defined(__SANITIZE_ADDRESS__)
    puts("AddressSanitizer replaces the glibc allocator, so this build cannot show its heap");
    return 0;
#else
    const size_t total = (size_t)TOTAL_MIB * BYTES_PER_MIB;
    const size_t freed = total / 2;
    struct node *small = NULL;
    struct node *large = NULL;
    struct node *refill = NULL;

    printf("allocate %d MiB in %d-byte blocks, free every other block,\n", TOTAL_MIB, SMALL_SIZE);
    printf("then allocate the freed amount in %d-byte blocks and in %d-byte blocks\n", LARGE_SIZE,
           SMALL_SIZE);
    push_nodes(&small, SMALL_SIZE, total / SMALL_SIZE);
    report("after small blocks");
    free_every_other(small);
    report("after freeing half");
    push_nodes(&large, LARGE_SIZE, freed / LARGE_SIZE);
    report("after large blocks");
    push_nodes(&refill, SMALL_SIZE, freed / SMALL_SIZE);
    report("after small blocks again");

    free_nodes(refill);
    refill = NULL;
    free_nodes(large);
    large = NULL;
    free_nodes(small);
    small = NULL;
    return 0;
#endif
}
