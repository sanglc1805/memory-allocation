#include "batch.h"
#include "display.h"
#include "input.h"
#include "simulator.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *algorithm_label(AlgorithmType algorithm)
{
    switch (algorithm) {
    case ALGORITHM_FIRST_FIT: return "First Fit (vùng đầu tiên)";
    case ALGORITHM_NEXT_FIT: return "Next Fit (vùng tiếp theo)";
    case ALGORITHM_BEST_FIT: return "Best Fit (vùng phù hợp nhất)";
    case ALGORITHM_WORST_FIT: return "Worst Fit (vùng lớn nhất)";
    default: return "Không xác định";
    }
}

static AlgorithmType choose_algorithm(AlgorithmType current)
{
    int choice;
    printf("\nChọn thuật toán cấp phát\n");
    printf("1. First Fit - Vùng đầu tiên\n");
    printf("2. Next Fit - Vùng tiếp theo\n");
    printf("3. Best Fit - Vùng phù hợp nhất\n");
    printf("4. Worst Fit - Vùng lớn nhất\n");
    if (!input_read_menu_choice(&choice) || choice < 1 || choice > 4) {
        printf("Lựa chọn thuật toán không hợp lệ. Giữ nguyên %s.\n",
               algorithm_label(current));
        return current;
    }
    return (AlgorithmType)choice;
}

static bool read_operation(Operation *operation)
{
    int choice;
    if (operation == NULL) return false;
    printf("1. Cấp phát\n2. Giải phóng\n");
    if (!input_read_menu_choice(&choice) || (choice != 1 && choice != 2)) {
        printf("Loại thao tác không hợp lệ.\n");
        return false;
    }
    operation->type = (OperationType)choice;
    if (!input_read_process_id("Mã tiến trình: ", operation->process_id,
                               sizeof(operation->process_id))) {
        printf("Mã tiến trình không hợp lệ.\n");
        return false;
    }
    operation->size = 0U;
    if (operation->type == OP_ALLOCATE &&
        !input_read_size("Kích thước yêu cầu: ", &operation->size)) {
        printf("Kích thước không hợp lệ.\n");
        return false;
    }
    return true;
}

static void compare_menu(const MemoryManager *manager)
{
    Operation *operations;
    size_t count;
    size_t index;

    if (!input_read_size("Số lượng thao tác: ", &count)) {
        printf("Số lượng thao tác không hợp lệ.\n");
        return;
    }
    operations = calloc(count, sizeof(*operations));
    if (operations == NULL) {
        printf("Không thể cấp phát bộ nhớ cho danh sách thao tác.\n");
        return;
    }
    for (index = 0U; index < count; index++) {
        printf("\nThao tác %zu\n", index + 1U);
        if (!read_operation(&operations[index])) {
            free(operations);
            return;
        }
    }
    simulator_compare(manager, operations, count);
    free(operations);
}

/* Doc danh sach tien trinh: ma khong rong, khong trung, kich thuoc > 0. */
static bool read_process_list(ProcessRequest **processes, size_t *process_count)
{
    ProcessRequest *list;
    size_t count;
    size_t index;
    char prompt[128];

    if (!input_read_size("Số lượng tiến trình: ", &count)) {
        printf("Số lượng tiến trình không hợp lệ.\n");
        return false;
    }
    if (count > SIZE_MAX / sizeof(*list)) {
        printf("Số lượng tiến trình quá lớn.\n");
        return false;
    }
    list = calloc(count, sizeof(*list));
    if (list == NULL) {
        printf("Không thể cấp phát bộ nhớ cho danh sách tiến trình.\n");
        return false;
    }
    for (index = 0U; index < count; index++) {
        size_t earlier;
        (void)snprintf(prompt, sizeof(prompt), "Tiến trình %zu - mã: ",
                       index + 1U);
        if (!input_read_process_id(prompt, list[index].process_id,
                                   sizeof(list[index].process_id))) {
            printf("Mã tiến trình không hợp lệ.\n");
            free(list);
            return false;
        }
        for (earlier = 0U; earlier < index; earlier++) {
            if (strcmp(list[earlier].process_id, list[index].process_id) == 0) {
                printf("Mã tiến trình bị trùng: %s.\n", list[index].process_id);
                free(list);
                return false;
            }
        }
        (void)snprintf(prompt, sizeof(prompt), "Tiến trình %s - kích thước: ",
                       list[index].process_id);
        if (!input_read_size(prompt, &list[index].size)) {
            printf("Kích thước tiến trình không hợp lệ.\n");
            free(list);
            return false;
        }
    }
    *processes = list;
    *process_count = count;
    return true;
}

/* Chay ca 4 thuat toan tren mot danh sach tien trinh va in bang ket qua. */
static void batch_menu(void)
{
    size_t block_count = 0U;
    size_t *block_sizes = NULL;
    size_t total_memory = 0U;
    ProcessRequest *processes = NULL;
    size_t process_count = 0U;
    BatchResult results[BATCH_ALGORITHM_COUNT];
    MemoryResult result;
    size_t index;
    char prompt[64];

    /* 0 = phan vung dong; > 0 = phan vung co dinh voi cac khoi cho truoc. */
    if (!input_read_offset("Số khối cố định (0 = phân vùng động): ",
                           &block_count)) {
        printf("Số khối không hợp lệ.\n");
        return;
    }
    if (block_count == 0U) {
        if (!input_read_size("Tổng bộ nhớ cho lần chạy (KB): ", &total_memory)) {
            printf("Tổng bộ nhớ không hợp lệ.\n");
            return;
        }
    } else {
        if (block_count > SIZE_MAX / sizeof(*block_sizes)) {
            printf("Số khối quá lớn.\n");
            return;
        }
        block_sizes = calloc(block_count, sizeof(*block_sizes));
        if (block_sizes == NULL) {
            printf("Không thể cấp phát bộ nhớ cho danh sách khối.\n");
            return;
        }
        for (index = 0U; index < block_count; index++) {
            (void)snprintf(prompt, sizeof(prompt), "Kích thước khối %zu (KB): ",
                           index + 1U);
            if (!input_read_size(prompt, &block_sizes[index])) {
                printf("Kích thước khối không hợp lệ.\n");
                free(block_sizes);
                return;
            }
        }
    }
    if (!read_process_list(&processes, &process_count)) {
        free(block_sizes);
        return;
    }
    result = block_sizes == NULL
                 ? batch_run_all(total_memory, processes, process_count, results)
                 : batch_run_all_from_blocks(block_sizes, block_count, processes,
                                             process_count, results);
    if (result == MEMORY_OK) {
        display_batch_results(results, processes, process_count);
    } else {
        printf("Không thể chạy 4 thuật toán (mã lỗi %d).\n", (int)result);
    }
    for (index = 0U; index < BATCH_ALGORITHM_COUNT; index++) {
        batch_result_free(&results[index]);
    }
    free(processes);
    free(block_sizes);
}

static void run_menu(MemoryManager *manager)
{
    AlgorithmType algorithm = ALGORITHM_FIRST_FIT;
    bool running = true;
    while (running) {
        int choice;
        printf("\n=== TRÌNH MÔ PHỎNG CẤP PHÁT BỘ NHỚ ===\n");
        printf("Thuật toán hiện tại: %s\n", algorithm_name(algorithm));
        printf("1. Chọn thuật toán\n");
        printf("2. Cấp phát tiến trình\n");
        printf("3. Giải phóng tiến trình\n");
        printf("4. Dành riêng vùng nhớ\n");
        printf("5. Hiển thị tiến trình đang hoạt động\n");
        printf("6. Hiển thị bản đồ bộ nhớ\n");
        printf("7. Hiển thị thống kê\n");
        printf("8. So sánh các thuật toán (chuỗi thao tác)\n");
        printf("9. Chạy 4 thuật toán trên danh sách tiến trình\n");
        printf("10. Đặt lại bộ nhớ\n");
        printf("11. Thoát\n");
        if (!input_read_menu_choice(&choice)) {
            if (feof(stdin)) {
                running = false;
                continue;
            }
            printf("Lựa chọn menu không hợp lệ.\n");
            continue;
        }
        switch (choice) {
        case 1:
            algorithm = choose_algorithm(algorithm);
            break;
        case 2: {
            char process_id[PROCESS_ID_MAX + 1U];
            size_t size;
            if (!input_read_process_id("Mã tiến trình: ", process_id,
                                       sizeof(process_id)) ||
                !input_read_size("Kích thước yêu cầu: ", &size)) {
                printf("Dữ liệu cấp phát không hợp lệ.\n");
                break;
            }
            display_result(memory_manager_allocate_algorithm(manager, algorithm,
                                                             process_id, size));
            break;
        }
        case 3: {
            char process_id[PROCESS_ID_MAX + 1U];
            if (!input_read_process_id("Mã tiến trình: ", process_id,
                                       sizeof(process_id))) {
                printf("Mã tiến trình không hợp lệ.\n");
                break;
            }
            display_result(memory_manager_deallocate(manager, process_id));
            break;
        }
        case 4: {
            size_t start_address;
            size_t size;
            if (!input_read_offset("Địa chỉ bắt đầu cần dành riêng: ", &start_address) ||
                !input_read_size("Kích thước cần dành riêng: ", &size)) {
                printf("Dữ liệu dành riêng vùng nhớ không hợp lệ.\n");
                break;
            }
            if (start_address >= manager->total_memory ||
                size > manager->total_memory - start_address) {
                printf("Lỗi: vùng dành riêng vượt quá tổng bộ nhớ.\n");
                break;
            }
            display_result(memory_manager_reserve_range(manager, start_address, size));
            break;
        }
        case 5:
            display_processes(manager);
            break;
        case 6:
            display_memory(manager);
            break;
        case 7:
            display_statistics(manager);
            break;
        case 8:
            compare_menu(manager);
            break;
        case 9:
            batch_menu();
            break;
        case 10: {
            char confirmation[16];
            if (!input_read_line("Nhập RESET để xác nhận: ", confirmation,
                                 sizeof(confirmation)) ||
                strcmp(confirmation, "RESET") != 0) {
                printf("Đã hủy đặt lại bộ nhớ.\n");
                break;
            }
            display_result(memory_manager_reset(manager));
            break;
        }
        case 11:
            running = false;
            break;
        default:
            printf("Lựa chọn menu không tồn tại.\n");
            break;
        }
        if (!memory_manager_validate(manager)) {
            printf("Cảnh báo: trạng thái bộ quản lý bộ nhớ không hợp lệ.\n");
        }
    }
}

int main(void)
{
    MemoryManager manager = {0};
    size_t total_memory;

    printf("Trình mô phỏng cấp phát bộ nhớ (C11)\n");
    if (!input_read_size("Tổng dung lượng bộ nhớ: ", &total_memory)) {
        fprintf(stderr, "Tổng dung lượng bộ nhớ không hợp lệ.\n");
        return EXIT_FAILURE;
    }
    if (memory_manager_init(&manager, total_memory) != MEMORY_OK) {
        fprintf(stderr, "Không thể khởi tạo bộ quản lý bộ nhớ.\n");
        return EXIT_FAILURE;
    }
    run_menu(&manager);
    memory_manager_destroy(&manager);
    return EXIT_SUCCESS;
}
