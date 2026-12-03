#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
target=$(mktemp -d)
trap 'rm -rf "$target"' EXIT HUP INT TERM
sources="firmware/dap.c firmware/dap_transfer.c firmware/dap_access.c firmware/dap_shift.c firmware/dap_sequence.c firmware/swd.c"
for path in tests/test_*.c; do
    test_name=${path##*/}
    test_name=${test_name%.c}
    case "$test_name" in
        test_atomic) impl="firmware/dap_atomic.c firmware/dap_shape.c firmware/dap_shape_transfer.c firmware/dap_shape_sequence.c" ;;
        test_dap_shape) impl="firmware/dap_shape.c" ;;
        test_dap_shape_transfer) impl="firmware/dap_shape_transfer.c" ;;
        test_dap_shape_sequence) impl="firmware/dap_shape_sequence.c firmware/dap_shape_transfer.c" ;;
        test_dap_transfer|test_dap_block|test_dap_write_complete) impl="firmware/dap_transfer.c" ;;
        test_dap_dispatch) impl="firmware/dap.c firmware/dap_sequence.c firmware/dap_shift.c firmware/dap_access.c firmware/swd.c" ;;
        test_dap_access|test_posted_burst) impl="firmware/dap_access.c" ;;
        test_probe_sample) impl="firmware/probe_sample.c firmware/mailbox.c" ;;
        test_dap|test_dap_*) impl=$sources ;;
        test_swd_*) impl="firmware/swd.c" ;;
        test_mailbox*) impl="firmware/mailbox.c" ;;
        test_memap_type) impl="firmware/memap_type.c" ;;
        test_memap_read) impl="firmware/memap.c firmware/memap_type.c" ;;
        test_triage) impl="firmware/triage.c" ;;
        test_crash) impl="firmware/crash.c" ;;
        test_pio_command) impl="" ;;
        test_usb_credit) impl="" ;;
        *) echo "Missing source mapping for $test_name" >&2; exit 1 ;;
    esac
    # The implementation list is intentionally split into compiler arguments.
    ${CC:-cc} -std=c11 -Wall -Wextra -Werror ${CFLAGS:-} -Ifirmware "$path" $impl -o "$target/test"
    "$target/test"
    printf 'PASS %s\n' "$test_name"
done
