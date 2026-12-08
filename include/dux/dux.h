//
// Created by willbz on 12/6/26.
//

#ifndef DUX_DUX_H
#define DUX_DUX_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct dux_vm dux_vm;

typedef enum dux_status {
    DUX_STATUS_READY,
    DUX_STATUS_WAITING,
    DUX_STATUS_FINISHED,
    DUX_STATUS_CANCELLED,
    DUX_STATUS_ERROR
} dux_status;

typedef enum dux_host_result {
    DUX_HOST_OK,
    DUX_HOST_BUSY,
    DUX_HOST_ERROR
} dux_host_result;

typedef struct dux_host {
    void *user_data;

    /*
     * OK: the entire operation was accepted
     * BUSY: nothing was accepted; will try again later
     * ERROR: execution must stop
     */
    dux_host_result (*write_text)(
        void *user_data,
        const char *text,
        size_t length
    );

    // Represents a complete operation
    dux_host_result (*tap_enter)(void *user_data);
} dux_host;

typedef struct dux_config {
    size_t max_source_bytes;
    size_t max_instructions;
    size_t max_text_bytes;
} dux_config;


typedef struct dux_error {
    // Owned by VM; valid until next modifying API call
    const char *message;
    uint32_t line;
    uint32_t column;
} dux_error;

dux_config dux_default_config(void);

/**
 * Creates a new Dux VM by copying the provided host and config
 *
 * if config is NULL, the default configuration will be used
 *
 * @param host   Host interface to use
 * @param config VM configuration, or NULL to use defaults
 *
 * @returns NULL for invalid arguments or allocation failure
 */
dux_vm *dux_create(const dux_host *host, const dux_config *config);
void dux_destroy(const dux_vm *vm);

/**
 * Loads a program into the VM
 *
 * Copies the source into the VM. Loading replaces the previously
 * loaded program even if loading fails
 *
 * no host callbacks are involved during loading
 *
 * @param vm     VM to load the program
 * @param source Program source. May be NULL if length is 0
 * @param length Length of program in bytes
 *
 * @return Status of program loading
 */
dux_status dux_load(dux_vm *vm, const char *source, size_t length);

/**
 * Advances VM execution by processing up to the provided instruction budget.
 *
 * @param vm     VM instance to execute
 * @param now_ms Current time in milliseconds. Must be monotonically
 *               nondecreasing across successive calls
 * @param budget Maximum number of instructions to process during this
 *               call, including retries
 *
 * @return The current execution status. @ref DUX_STATUS_WAITING indicates
 *         that execution cannot currently proceed and should
 *         be retried later
 */
dux_status dux_step(dux_vm *vm, uint64_t now_ms, uint32_t budget);

void dux_cancel(dux_vm *vm);
dux_status dux_get_status(const dux_vm *vm);
dux_error dux_get_error(const dux_vm *vm);

#ifdef __cplusplus
}
#endif

#endif //DUX_DUX_H
