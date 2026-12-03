#include "display.h"
#include "input.h"
#include "simulator.h"

#include <stdio.h>
#include <stdlib.h>

static const char *algorithm_name(AlgorithmType algorithm)
{
    switch (algorithm) {
    case ALGORITHM_FIRST_FIT: return "First Fit";
    case ALGORITHM_NEXT_FIT: return "Next Fit";
    case ALGORITHM_BEST_FIT: return "Best Fit";
    case ALGORITHM_WORST_FIT: return "Worst Fit";
    default: return "Unknown";
    }
}

static AlgorithmType choose_algorithm(void)
{
    int choice;
    printf("\nAllocation algorithm\n");
    printf("1. First Fit\n2. Next Fit\n3. Best Fit\n4. Worst Fit\n");
    if (!input_read_menu_choice(&choice) || choice < 1 || choice > 4) {
        printf("Invalid algorithm choice.\n");
        return ALGORITHM_FIRST_FIT;
    }
    return (AlgorithmType)choice;
}

static MemoryResult allocate_with_algorithm(MemoryManager *manager,
                                            AlgorithmType algorithm,
                                            const char *process_id,
                                            size_t size)
{
    switch (algorithm) {
    case ALGORITHM_FIRST_FIT:
        return memory_manager_allocate_first_fit(manager, process_id, size);
    case ALGORITHM_NEXT_FIT:
        return memory_manager_allocate_next_fit(manager, process_id, size);
    case ALGORITHM_BEST_FIT:
        return memory_manager_allocate_best_fit(manager, process_id, size);
    case ALGORITHM_WORST_FIT:
        return memory_manager_allocate_worst_fit(manager, process_id, size);
    default:
        return MEMORY_INVALID_ARGUMENT;
    }
}

static bool read_operation(Operation *operation)
{
    int choice;
    if (operation == NULL) return false;
    printf("1. Allocate\n2. Free\n");
    if (!input_read_menu_choice(&choice) || (choice != 1 && choice != 2)) {
        printf("Invalid operation type.\n");
        return false;
    }
    operation->type = (OperationType)choice;
    if (!input_read_process_id("Process ID: ", operation->process_id,
                               sizeof(operation->process_id))) {
        printf("Invalid process ID.\n");
        return false;
    }
    operation->size = 0U;
    if (operation->type == OP_ALLOCATE &&
        !input_read_size("Requested size: ", &operation->size)) {
        printf("Invalid size.\n");
        return false;
    }
    return true;
}

static void compare_menu(const MemoryManager *manager)
{
    Operation *operations;
    size_t count;
    size_t index;

    if (!input_read_size("Number of operations: ", &count)) {
        printf("Invalid operation count.\n");
        return;
    }
    operations = calloc(count, sizeof(*operations));
    if (operations == NULL) {
        printf("Unable to allocate operation list.\n");
        return;
    }
    for (index = 0U; index < count; index++) {
        printf("\nOperation %zu\n", index + 1U);
        if (!read_operation(&operations[index])) {
            free(operations);
            return;
        }
    }
    simulator_compare(manager, operations, count);
    free(operations);
}

static void run_menu(MemoryManager *manager)
{
    AlgorithmType algorithm = ALGORITHM_FIRST_FIT;
    bool running = true;
    while (running) {
        int choice;
        printf("\n=== Memory Allocation Simulator ===\n");
        printf("Current algorithm: %s\n", algorithm_name(algorithm));
        printf("1. Select algorithm\n");
        printf("2. Allocate process\n");
        printf("3. Free process\n");
        printf("4. Reserve memory range\n");
        printf("5. Display memory\n");
        printf("6. Display statistics\n");
        printf("7. Compare all algorithms\n");
        printf("8. Exit\n");
        if (!input_read_menu_choice(&choice)) {
            if (feof(stdin)) {
                running = false;
                continue;
            }
            printf("Invalid menu choice.\n");
            continue;
        }
        switch (choice) {
        case 1:
            algorithm = choose_algorithm();
            break;
        case 2: {
            char process_id[PROCESS_ID_MAX + 1U];
            size_t size;
            if (!input_read_process_id("Process ID: ", process_id,
                                       sizeof(process_id)) ||
                !input_read_size("Requested size: ", &size)) {
                printf("Invalid allocation input.\n");
                break;
            }
            display_result(allocate_with_algorithm(manager, algorithm,
                                                   process_id, size));
            break;
        }
        case 3: {
            char process_id[PROCESS_ID_MAX + 1U];
            if (!input_read_process_id("Process ID: ", process_id,
                                       sizeof(process_id))) {
                printf("Invalid process ID.\n");
                break;
            }
            display_result(memory_manager_deallocate(manager, process_id));
            break;
        }
        case 4: {
            size_t start_address;
            size_t size;
            if (!input_read_size("Reserve start address: ", &start_address) ||
                !input_read_size("Reserve size: ", &size)) {
                printf("Invalid reservation input.\n");
                break;
            }
            display_result(memory_manager_reserve_range(manager, start_address, size));
            break;
        }
        case 5:
            display_memory(manager);
            break;
        case 6:
            display_statistics(manager);
            break;
        case 7:
            compare_menu(manager);
            break;
        case 8:
            running = false;
            break;
        default:
            printf("Unknown menu choice.\n");
            break;
        }
        if (!memory_manager_validate(manager)) {
            printf("Warning: internal memory manager validation failed.\n");
        }
    }
}

int main(void)
{
    MemoryManager manager = {0};
    size_t total_memory;

    printf("Memory Allocation Simulator (C11)\n");
    if (!input_read_size("Total memory size: ", &total_memory)) {
        fprintf(stderr, "Invalid total memory size.\n");
        return EXIT_FAILURE;
    }
    if (memory_manager_init(&manager, total_memory) != MEMORY_OK) {
        fprintf(stderr, "Unable to initialize memory manager.\n");
        return EXIT_FAILURE;
    }
    run_menu(&manager);
    memory_manager_destroy(&manager);
    return EXIT_SUCCESS;
}
