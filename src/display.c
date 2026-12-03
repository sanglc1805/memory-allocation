#include "display.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const MemoryBlock *block;
    size_t width;
    size_t number;
} DisplayBlock;

static const char *status_name(BlockStatus status)
{
    switch (status) {
    case BLOCK_FREE: return "FREE";
    case BLOCK_USED: return "USED";
    case BLOCK_RESERVED: return "RESERVED";
    default: return "UNKNOWN";
    }
}

static size_t terminal_width(void)
{
    const char *columns = getenv("COLUMNS");
    char *end = NULL;
    unsigned long parsed;

    if (columns == NULL || columns[0] == '\0') return 100U;
    errno = 0;
    parsed = strtoul(columns, &end, 10);
    if (errno != 0 || end == columns || *end != '\0' || parsed < 40UL) {
        return 100U;
    }
    return (size_t)parsed;
}

static void print_spaces(size_t count)
{
    while (count > 0U) {
        putchar(' ');
        count--;
    }
}

static void print_centered(const char *text, size_t cell_width)
{
    size_t text_length = strlen(text);
    size_t content_width = cell_width - 2U;
    size_t left_padding;

    if (text_length > content_width) text_length = content_width;
    left_padding = (content_width - text_length) / 2U;
    putchar('|');
    print_spaces(1U + left_padding);
    if (text_length > 0U) (void)fwrite(text, 1U, text_length, stdout);
    print_spaces(content_width - left_padding - text_length + 1U);
}

static size_t required_width(const MemoryBlock *block, size_t number)
{
    char header[64];
    char size[64];
    const char *owner;
    size_t longest;

    (void)snprintf(header, sizeof(header), "BLOCK %zu", number);
    (void)snprintf(size, sizeof(size), "Size: %zu KB", block->size);
    owner = block->status == BLOCK_USED ? block->process_id :
            block->status == BLOCK_RESERVED ? "SYSTEM" : "";
    longest = strlen(header);
    if (strlen(status_name(block->status)) > longest)
        longest = strlen(status_name(block->status));
    if (strlen(owner) > longest) longest = strlen(owner);
    if (strlen(size) > longest) longest = strlen(size);
    return longest + 2U;
}

static void print_border(const DisplayBlock *blocks, size_t first, size_t last)
{
    size_t index;
    putchar('+');
    for (index = first; index < last; index++) {
        size_t width_index;
        for (width_index = 0U; width_index < blocks[index].width; width_index++)
            putchar('-');
        putchar('+');
    }
    putchar('\n');
}

static void print_content_line(const DisplayBlock *blocks, size_t first,
                               size_t last, unsigned int line)
{
    size_t index;
    for (index = first; index < last; index++) {
        char text[128];
        const MemoryBlock *block = blocks[index].block;

        switch (line) {
        case 0U:
            (void)snprintf(text, sizeof(text), "BLOCK %zu", blocks[index].number);
            break;
        case 1U:
            (void)snprintf(text, sizeof(text), "%s", status_name(block->status));
            break;
        case 2U:
            if (block->status == BLOCK_USED)
                (void)snprintf(text, sizeof(text), "Process: %s", block->process_id);
            else if (block->status == BLOCK_RESERVED)
                (void)snprintf(text, sizeof(text), "Process: SYSTEM");
            else
                (void)snprintf(text, sizeof(text), "Process: -");
            break;
        default:
            (void)snprintf(text, sizeof(text), "Size: %zu KB", block->size);
            break;
        }
        print_centered(text, blocks[index].width);
    }
    putchar('|');
    putchar('\n');
}

static void print_block_row(const DisplayBlock *blocks, size_t first, size_t last)
{
    unsigned int line;
    print_border(blocks, first, last);
    for (line = 0U; line < 4U; line++) {
        print_content_line(blocks, first, last, line);
        if (line == 0U) print_border(blocks, first, last);
    }
    print_border(blocks, first, last);
}

void display_memory_map(const MemoryManager *manager)
{
    const MemoryBlock *current;
    DisplayBlock *blocks;
    size_t count = 0U;
    size_t index = 0U;
    size_t first;
    size_t terminal;

    if (manager == NULL || manager->head == NULL) {
        printf("\nMemory Manager is not initialized.\n");
        return;
    }
    for (current = manager->head; current != NULL; current = current->next) {
        if (count == SIZE_MAX) {
            printf("\nUnable to display memory map: too many blocks.\n");
            return;
        }
        count++;
    }
    if (count > SIZE_MAX / sizeof(*blocks)) {
        printf("\nUnable to display memory map: size overflow.\n");
        return;
    }
    blocks = malloc(count * sizeof(*blocks));
    if (blocks == NULL) {
        printf("\nUnable to allocate memory map display buffer.\n");
        return;
    }
    for (current = manager->head; current != NULL; current = current->next) {
        blocks[index].block = current;
        blocks[index].number = index + 1U;
        blocks[index].width = required_width(current, index + 1U);
        index++;
    }

    printf("\n=== MEMORY MAP ===\n");
    printf("Total Memory: %zu KB\n", manager->total_memory);
    printf("Allocated Memory: %zu KB\n", memory_manager_used_bytes(manager));
    printf("Free Memory: %zu KB\n", memory_manager_free_bytes(manager));
    printf("Reserved Memory: %zu KB\n", memory_manager_reserved_bytes(manager));
    printf("Number of Blocks: %zu\n\n", count);

    terminal = terminal_width();
    first = 0U;
    while (first < count) {
        size_t last = first;
        size_t row_width = 1U;
        while (last < count) {
            size_t candidate_width = row_width + blocks[last].width + 1U;
            if (last > first && candidate_width > terminal) break;
            row_width = candidate_width;
            last++;
        }
        print_block_row(blocks, first, last);
        first = last;
    }

    printf("\nLegend:\n");
    printf("[FREE]     Available memory\n");
    printf("[USED]     Allocated memory\n");
    printf("[RESERVED] Reserved memory\n");
    free(blocks);
}

void display_memory(const MemoryManager *manager)
{
    display_memory_map(manager);
}

void display_statistics(const MemoryManager *manager)
{
    size_t free_bytes;
    size_t largest_free;
    double fragmentation = 0.0;
    if (manager == NULL) return;

    free_bytes = memory_manager_free_bytes(manager);
    largest_free = memory_manager_largest_free_block(manager);
    if (free_bytes > 0U)
        fragmentation = (1.0 - (double)largest_free / (double)free_bytes) * 100.0;
    printf("\nStatistics\n");
    printf("  Used memory          : %zu\n", memory_manager_used_bytes(manager));
    printf("  Free memory          : %zu\n", free_bytes);
    printf("  Reserved memory      : %zu\n", memory_manager_reserved_bytes(manager));
    printf("  Used blocks          : %zu\n", memory_manager_used_block_count(manager));
    printf("  Free blocks          : %zu\n", memory_manager_free_block_count(manager));
    printf("  Reserved blocks      : %zu\n", memory_manager_reserved_block_count(manager));
    printf("  Largest free block   : %zu\n", largest_free);
    printf("  Allocation requests  : %zu\n", manager->statistics.allocation_requests);
    printf("  Successful allocs    : %zu\n", manager->statistics.successful_allocations);
    printf("  Failed allocs        : %zu\n", manager->statistics.failed_allocations);
    printf("  Deallocations        : %zu\n", manager->statistics.successful_deallocations);
    printf("  Inspected blocks     : %zu\n", manager->statistics.inspected_blocks);
    printf("  Average search cost  : %.2f\n",
           manager->statistics.allocation_requests == 0U ? 0.0 :
           (double)manager->statistics.inspected_blocks /
           (double)manager->statistics.allocation_requests);
    printf("  Success rate         : %.2f%%\n",
           statistics_success_rate(&manager->statistics));
    printf("  Utilization          : %.2f%%\n",
           statistics_utilization(&manager->statistics, manager->total_memory));
    printf("  External fragmentation: %.2f%%\n", fragmentation);
}

void display_result(MemoryResult result)
{
    switch (result) {
    case MEMORY_OK: printf("Operation completed successfully.\n"); break;
    case MEMORY_INVALID_ARGUMENT: printf("Error: invalid argument.\n"); break;
    case MEMORY_INVALID_SIZE: printf("Error: size must be greater than zero.\n"); break;
    case MEMORY_DUPLICATE_PROCESS: printf("Error: process ID already exists.\n"); break;
    case MEMORY_PROCESS_NOT_FOUND: printf("Error: process was not found.\n"); break;
    case MEMORY_NO_SUITABLE_BLOCK: printf("Error: no contiguous free block is large enough.\n"); break;
    case MEMORY_ALLOCATION_FAILED: printf("Error: dynamic memory allocation failed.\n"); break;
    case MEMORY_INCONSISTENT_STATE: printf("Error: memory manager state is inconsistent.\n"); break;
    default: printf("Error: unknown result.\n"); break;
    }
}
