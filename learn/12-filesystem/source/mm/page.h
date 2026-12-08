#ifndef CORTEX_MM_PAGE_H
#define CORTEX_MM_PAGE_H

#define PAGE_SIZE 4096ul
#define RAM_BASE  0x80000000ul
#define RAM_LIMIT 0x84000000ul

void page_init(void);
void *page_alloc(void);
void page_free(void *page);
void page_self_test(void);

#endif