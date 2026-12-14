#include "display.h"
#include "color.h"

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
    case BLOCK_FREE: return "TRỐNG";
    case BLOCK_USED: return "ĐANG DÙNG";
    case BLOCK_RESERVED: return "ĐÃ DÀNH RIÊNG";
    default: return "KHÔNG XÁC ĐỊNH";
    }
}

static const char *status_color(BlockStatus status)
{
    switch (status) {
    case BLOCK_FREE: return color_green();
    case BLOCK_USED: return color_red();
    case BLOCK_RESERVED: return color_yellow();
    default: return color_reset();
    }
}

/* Count UTF-8 code points so Vietnamese text is aligned by visible characters. */
static size_t display_width(const char *text)
{
    const unsigned char *current = (const unsigned char *)text;
    size_t width = 0U;
    while (*current != '\0') {
        if ((*current & 0xC0U) != 0x80U) width++;
        current++;
    }
    return width;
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

/* Print text padded on the right by visible width, not UTF-8 byte count. */
static void print_left(const char *text, size_t width)
{
    size_t length = display_width(text);
    fputs(text, stdout);
    if (length < width) print_spaces(width - length);
}

static void print_centered(const char *text, size_t cell_width)
{
    size_t text_length = strlen(text);
    size_t visible_length = display_width(text);
    size_t content_width = cell_width - 2U;
    size_t left_padding;

    /* Widths are computed from the same text, so truncation is not normally needed. */
    if (visible_length > content_width) visible_length = content_width;
    left_padding = (content_width - visible_length) / 2U;
    putchar('|');
    print_spaces(1U + left_padding);
    if (text_length > 0U) (void)fwrite(text, 1U, text_length, stdout);
    print_spaces(content_width - left_padding - visible_length + 1U);
}

/*
 * Địa chỉ byte dạng hex, giống địa chỉ bộ nhớ trong sách hệ điều hành.
 * Mỗi KB trong mô phỏng là 1024 byte, nên 100 KB ứng với 0x00019000.
 */
static unsigned long long hex_address(size_t kb)
{
    return (unsigned long long)((uint64_t)kb * 1024ULL);
}

static size_t required_width(const MemoryBlock *block, size_t number)
{
    char header[64];
    char process_line[128];
    char size[64];
    char address[64];
    size_t longest;

    (void)snprintf(header, sizeof(header), "KHỐI %zu", number);
    (void)snprintf(size, sizeof(size), "Kích thước: %zu KB", block->size);
    (void)snprintf(address, sizeof(address), "Bắt đầu: %zu KB (0x%08llX)",
                   block->start_address, hex_address(block->start_address));
    if (block->status == BLOCK_USED)
        (void)snprintf(process_line, sizeof(process_line), "Tiến trình: %s",
                       block->process_id);
    else if (block->status == BLOCK_RESERVED)
        (void)snprintf(process_line, sizeof(process_line), "Tiến trình: HỆ THỐNG");
    else
        (void)snprintf(process_line, sizeof(process_line), "Tiến trình: -");
    longest = display_width(header);
    if (display_width(status_name(block->status)) > longest)
        longest = display_width(status_name(block->status));
    if (display_width(process_line) > longest)
        longest = display_width(process_line);
    if (display_width(size) > longest) longest = display_width(size);
    if (display_width(address) > longest) longest = display_width(address);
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
            (void)snprintf(text, sizeof(text), "KHỐI %zu", blocks[index].number);
            break;
        case 1U:
            (void)snprintf(text, sizeof(text), "%s", status_name(block->status));
            break;
        case 2U:
            if (block->status == BLOCK_USED)
                (void)snprintf(text, sizeof(text), "Tiến trình: %s", block->process_id);
            else if (block->status == BLOCK_RESERVED)
                (void)snprintf(text, sizeof(text), "Tiến trình: HỆ THỐNG");
            else
                (void)snprintf(text, sizeof(text), "Tiến trình: -");
            break;
        case 3U:
            (void)snprintf(text, sizeof(text), "Kích thước: %zu KB", block->size);
            break;
        default:
            (void)snprintf(text, sizeof(text), "Bắt đầu: %zu KB (0x%08llX)",
                           block->start_address,
                           hex_address(block->start_address));
            break;
        }
        if (line == 1U) fputs(status_color(block->status), stdout);
        print_centered(text, blocks[index].width);
        if (line == 1U) fputs(color_reset(), stdout);
    }
    putchar('|');
    putchar('\n');
}

static void print_block_row(const DisplayBlock *blocks, size_t first, size_t last)
{
    unsigned int line;
    print_border(blocks, first, last);
    for (line = 0U; line < 5U; line++) {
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
        printf("\nBộ quản lý bộ nhớ chưa được khởi tạo.\n");
        return;
    }
    for (current = manager->head; current != NULL; current = current->next) {
        if (count == SIZE_MAX) {
            printf("\nKhông thể hiển thị: quá nhiều khối nhớ.\n");
            return;
        }
        count++;
    }
    if (count > SIZE_MAX / sizeof(*blocks)) {
        printf("\nKhông thể hiển thị: tràn số lượng dữ liệu.\n");
        return;
    }
    blocks = malloc(count * sizeof(*blocks));
    if (blocks == NULL) {
        printf("\nKhông thể cấp phát bộ nhớ cho bản đồ.\n");
        return;
    }
    for (current = manager->head; current != NULL; current = current->next) {
        blocks[index].block = current;
        blocks[index].number = index + 1U;
        blocks[index].width = required_width(current, index + 1U);
        index++;
    }

    printf("\n%s%s=== BẢN ĐỒ BỘ NHỚ ===%s\n", color_bold(), color_blue(), color_reset());
    printf("Tổng bộ nhớ: %zu KB\n", manager->total_memory);
    printf("Bộ nhớ đã cấp phát: %zu KB\n", memory_manager_used_bytes(manager));
    printf("Bộ nhớ còn trống: %zu KB\n", memory_manager_free_bytes(manager));
    printf("Bộ nhớ dành riêng: %zu KB\n", memory_manager_reserved_bytes(manager));
    printf("Số lượng khối: %zu\n\n", count);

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

    printf("\nChú thích:\n");
    printf("%s[TRỐNG]%s         Bộ nhớ có thể cấp phát\n", color_green(), color_reset());
    printf("%s[ĐANG DÙNG]%s     Bộ nhớ đang được sử dụng\n", color_red(), color_reset());
    printf("%s[ĐÃ DÀNH RIÊNG]%s Bộ nhớ không thể cấp phát\n", color_yellow(), color_reset());
    free(blocks);
}

void display_memory(const MemoryManager *manager)
{
    display_memory_map(manager);
}

void display_processes(const MemoryManager *manager)
{
    const Process *current;
    const size_t id_width = 20U;
    const size_t requested_width = 20U;
    const size_t allocated_width = 20U;
    const size_t address_width = 28U;
    const size_t state_width = 18U;
    const size_t total_width = id_width + requested_width + allocated_width +
                               address_width + state_width;
    size_t index;
    char value[32];

    if (manager == NULL || manager->head == NULL) {
        printf("\nBộ quản lý bộ nhớ chưa được khởi tạo.\n");
        return;
    }
    printf("\n%s%s=== TIẾN TRÌNH ĐANG HOẠT ĐỘNG ===%s\n",
           color_bold(), color_cyan(), color_reset());
    print_left("Mã tiến trình", id_width);
    print_left("Kích thước yêu cầu", requested_width);
    print_left("Kích thước cấp phát", allocated_width);
    print_left("Địa chỉ bắt đầu", address_width);
    print_left("Trạng thái", state_width);
    putchar('\n');
    for (index = 0U; index < total_width; index++) putchar('-');
    putchar('\n');
    if (manager->process_head == NULL) {
        printf("Không có tiến trình đang hoạt động.\n");
        return;
    }
    for (current = manager->process_head; current != NULL;
         current = current->next) {
        print_left(current->process_id, id_width);
        (void)snprintf(value, sizeof(value), "%zu", current->requested_size);
        print_left(value, requested_width);
        (void)snprintf(value, sizeof(value), "%zu", current->allocated_size);
        print_left(value, allocated_width);
        (void)snprintf(value, sizeof(value), "%zu KB (0x%08llX)",
                       current->start_address,
                       hex_address(current->start_address));
        print_left(value, address_width);
        print_left("ĐANG HOẠT ĐỘNG", state_width);
        putchar('\n');
    }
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
    printf("\n%s%s=== THỐNG KÊ ===%s\n",
           color_bold(), color_blue(), color_reset());
    printf("  Bộ nhớ đang dùng       : %zu\n", memory_manager_used_bytes(manager));
    printf("  Bộ nhớ còn trống       : %zu\n", free_bytes);
    printf("  Bộ nhớ dành riêng      : %zu\n", memory_manager_reserved_bytes(manager));
    printf("  Số khối đang dùng      : %zu\n", memory_manager_used_block_count(manager));
    printf("  Số khối còn trống      : %zu\n", memory_manager_free_block_count(manager));
    printf("  Số khối dành riêng     : %zu\n", memory_manager_reserved_block_count(manager));
    printf("  Khối trống lớn nhất    : %zu\n", largest_free);
    printf("  Số yêu cầu cấp phát    : %zu\n", manager->statistics.allocation_requests);
    printf("  Cấp phát thành công    : %zu\n", manager->statistics.successful_allocations);
    printf("  Cấp phát thất bại      : %zu\n", manager->statistics.failed_allocations);
    printf("  Số lần giải phóng      : %zu\n", manager->statistics.successful_deallocations);
    printf("  Số khối đã duyệt       : %zu\n", manager->statistics.inspected_blocks);
    printf("  Chi phí tìm kiếm TB    : %.2f\n",
           manager->statistics.allocation_requests == 0U ? 0.0 :
           (double)manager->statistics.inspected_blocks /
           (double)manager->statistics.allocation_requests);
    printf("  Tỷ lệ thành công       : %.2f%%\n",
           statistics_success_rate(&manager->statistics));
    printf("  Mức sử dụng bộ nhớ     : %.2f%%\n",
           statistics_utilization(&manager->statistics, manager->total_memory));
    printf("  Phân mảnh ngoài        : %.2f%%\n", fragmentation);
    printf("  Phân mảnh trong        : %zu\n",
           manager->statistics.internal_fragmentation_bytes);
    printf("  Chế độ phân vùng       : %s\n",
           manager->allow_split ? "Động" : "Cố định");
}

void display_batch_results(const BatchResult results[BATCH_ALGORITHM_COUNT],
                           const ProcessRequest *processes,
                           size_t process_count)
{
    const size_t id_width = 16U;
    const size_t size_width = 14U;
    const size_t value_width = 14U;
    size_t algorithm_index;
    size_t index;
    size_t separator_width;
    char value[32];

    if (results == NULL || (processes == NULL && process_count > 0U)) return;

    printf("\n%s%s=== KẾT QUẢ 4 THUẬT TOÁN TRÊN DANH SÁCH TIẾN TRÌNH ===%s\n",
           color_bold(), color_blue(), color_reset());
    print_left("Tiến trình", id_width);
    print_left("Yêu cầu (KB)", size_width);
    for (algorithm_index = 0U; algorithm_index < BATCH_ALGORITHM_COUNT;
         algorithm_index++) {
        print_left(algorithm_name(results[algorithm_index].algorithm),
                   value_width);
    }
    putchar('\n');
    separator_width = id_width + size_width +
                      value_width * BATCH_ALGORITHM_COUNT;
    for (index = 0U; index < separator_width; index++) putchar('-');
    putchar('\n');
    for (index = 0U; index < process_count; index++) {
        print_left(processes[index].process_id, id_width);
        (void)snprintf(value, sizeof(value), "%zu", processes[index].size);
        print_left(value, size_width);
        for (algorithm_index = 0U; algorithm_index < BATCH_ALGORITHM_COUNT;
             algorithm_index++) {
            const BatchResult *run = &results[algorithm_index];
            if (run->error != MEMORY_OK || run->outcomes == NULL) {
                print_left("LỖI", value_width);
            } else if (run->outcomes[index].status == MEMORY_OK) {
                (void)snprintf(value, sizeof(value), "%zu",
                               run->outcomes[index].start_address);
                print_left(value, value_width);
            } else {
                print_left("FAIL", value_width);
            }
        }
        putchar('\n');
    }
    printf("\nÔ số là địa chỉ bắt đầu (KB); FAIL = không cấp được.\n");

    printf("\nThống kê từng thuật toán:\n");
    for (algorithm_index = 0U; algorithm_index < BATCH_ALGORITHM_COUNT;
         algorithm_index++) {
        const BatchResult *run = &results[algorithm_index];
        double fragmentation = 0.0;
        if (run->error != MEMORY_OK) {
            printf("  [%s] không chạy được (mã lỗi %d).\n",
                   algorithm_name(run->algorithm), (int)run->error);
            continue;
        }
        if (run->free_bytes > 0U)
            fragmentation = (1.0 - (double)run->largest_free_block /
                                       (double)run->free_bytes) * 100.0;
        printf("  [%s] thành công: %zu, thất bại: %zu, block đã duyệt: %zu, "
               "phân mảnh ngoài: %.2f%%\n",
               algorithm_name(run->algorithm), run->succeeded, run->failed,
               run->inspected_blocks, fragmentation);
    }
}

void display_result(MemoryResult result)
{
    switch (result) {
    case MEMORY_OK: printf("%sThao tác đã thực hiện thành công.%s\n", color_green(), color_reset()); break;
    case MEMORY_INVALID_ARGUMENT: printf("%sLỗi: tham số không hợp lệ.%s\n", color_red(), color_reset()); break;
    case MEMORY_INVALID_SIZE: printf("%sLỗi: kích thước phải lớn hơn 0.%s\n", color_red(), color_reset()); break;
    case MEMORY_DUPLICATE_PROCESS: printf("%sLỗi: mã tiến trình đã tồn tại.%s\n", color_red(), color_reset()); break;
    case MEMORY_PROCESS_NOT_FOUND: printf("%sLỗi: không tìm thấy tiến trình.%s\n", color_red(), color_reset()); break;
    case MEMORY_NO_SUITABLE_BLOCK: printf("%sLỗi: không có khối trống liên tục đủ lớn.%s\n", color_red(), color_reset()); break;
    case MEMORY_ALLOCATION_FAILED: printf("%sLỗi: cấp phát bộ nhớ động thất bại.%s\n", color_red(), color_reset()); break;
    case MEMORY_INCONSISTENT_STATE: printf("%sLỗi: trạng thái bộ quản lý bộ nhớ không hợp lệ.%s\n", color_red(), color_reset()); break;
    default: printf("%sLỗi: kết quả không xác định.%s\n", color_red(), color_reset()); break;
    }
}
