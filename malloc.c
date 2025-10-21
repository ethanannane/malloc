#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

typedef struct block {
  size_t size;
  struct block *next;
  int free;
} block_t;

block_t *headptr = NULL;
block_t *tailptr = NULL;

size_t align(size_t size) {
  size_t alignment = sizeof(void *);
  return (size + alignment - 1) & ~(alignment - 1);
}

void *malloc(size_t u_size) {
  if (u_size == 0) {
    return NULL;
  }

  u_size = align(u_size);

  if (headptr == NULL) {
    headptr = sbrk(u_size + sizeof(block_t));
    block_t *newblock = headptr;
    newblock->size = u_size;
    newblock->free = 0;
    newblock->next = NULL;
    tailptr = headptr;
    return (char *)headptr + sizeof(block_t);
  } else {
    block_t *currentblock = headptr;
    while (currentblock != NULL) {
      if (currentblock->size >= u_size && currentblock->free == 1) {
        currentblock->free = 0;
        if (currentblock->size - u_size > sizeof(block_t)) {
          block_t *newblock = (block_t *)((char *)(currentblock + 1) + u_size);
          newblock->free = 1;
          newblock->size = currentblock->size - u_size - sizeof(block_t);
          newblock->next = currentblock->next;
          currentblock->size = u_size;
          currentblock->next = newblock;
        }
        return currentblock + 1;
      }
      currentblock = currentblock->next;
    }
    block_t *newblock = sbrk(u_size + sizeof(block_t));
    newblock->free = 0;
    newblock->size = u_size;
    newblock->next = NULL;
    tailptr->next = newblock;
    tailptr = newblock;
    return newblock + 1;
  }
}

void free(void *mem) {
  if (!mem)
    return;

  block_t *memblock = (block_t *)((char *)mem - sizeof(block_t));
  memblock->free = 1;

  while (memblock->next && memblock->next->free) {
    memblock->size += sizeof(block_t) + memblock->next->size;
    memblock->next = memblock->next->next;
  }

  block_t *current = headptr;
  while (current && current->next != memblock)
    current = current->next;
  if (current && current->free) {
    current->size += sizeof(block_t) + memblock->size;
    current->next = memblock->next;
  }
}
void print_heap() {
  printf("\n--- Heap State ---\n");
  block_t *current = headptr;
  int index = 0;
  while (current) {
    printf("Block %d: addr=%p, size=%zu, free=%d, next=%p\n", index++,
           (void *)current, current->size, current->free,
           (void *)current->next);
    current = current->next;
  }
  printf("------------------\n");
}

int main() {
  printf("=== Basic Allocation ===\n");
  int *a = (int *)malloc(sizeof(int));
  *a = 42;
  printf("a = %d\n", *a);
  print_heap();

  printf("\n=== Array Allocation ===\n");
  int *arr = (int *)malloc(5 * sizeof(int));
  for (int i = 0; i < 5; i++) {
    arr[i] = i * 10;
    printf("arr[%d] = %d\n", i, arr[i]);
  }
  print_heap();

  printf("\n=== Free and Reuse ===\n");
  free(a);
  print_heap();
  int *b = (int *)malloc(sizeof(int));
  *b = 99;
  printf("b = %d\n", *b);
  print_heap();

  printf("\n=== Block Splitting ===\n");
  free(arr);
  print_heap();
  int *c = (int *)malloc(2 * sizeof(int));
  c[0] = 7;
  c[1] = 14;
  printf("c[0] = %d, c[1] = %d\n", c[0], c[1]);
  print_heap();

  printf("\n=== Multiple Allocations ===\n");
  void *d = malloc(64);
  void *e = malloc(128);
  void *f = malloc(256);
  printf("Allocated blocks d, e, f\n");
  print_heap();

  printf("\n=== Freeing All ===\n");
  free(b);
  free(c);
  free(d);
  free(e);
  free(f);
  print_heap();

  printf("\n=== Edge Cases ===\n");
  void *g = malloc(0);
  printf("malloc(0) returned: %p\n", g);
  free(NULL);
  print_heap();

  printf("\n=== Reuse After Fragmentation ===\n");
  void *h = malloc(32);
  void *i = malloc(32);
  free(h);
  print_heap();
  void *j = malloc(16);
  printf("Allocated j after freeing h: %p\n", j);
  print_heap();

  return 0;
}
