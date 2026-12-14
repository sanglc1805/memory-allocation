#ifndef INPUT_H
#define INPUT_H

#include <stdbool.h>
#include <stddef.h>

bool input_read_line(const char *prompt, char *buffer, size_t buffer_size);
bool input_read_size(const char *prompt, size_t *value);
bool input_read_offset(const char *prompt, size_t *value); /* cho phep 0 */
bool input_read_process_id(const char *prompt, char *process_id,
                           size_t buffer_size);
bool input_read_menu_choice(int *choice);

#endif
