cmake_minimum_required(VERSION 3.16)
set(PICO_BOARD pico_w CACHE STRING "ARGUS probe board")
if(NOT DEFINED PICO_SDK_PATH)
    set(PICO_SDK_PATH "$ENV{PICO_SDK_PATH}")
endif()
include("${PICO_SDK_PATH}/external/pico_sdk_import.cmake")
project(argus LANGUAGES C CXX ASM)
pico_sdk_init()

add_executable(argus
    firmware/main.c
    firmware/probe_pipe.c
    firmware/probe_worker.c
    firmware/probe_sample.c
    firmware/probe_crash.c
    firmware/probe_monitor.c
    firmware/triage.c
    firmware/crash.c
    firmware/memap.c
    firmware/memap_type.c
    firmware/mailbox.c
    firmware/usb_descriptor.c
    firmware/usb_pipe.c
    firmware/dap.c
    firmware/dap_atomic.c
    firmware/dap_shape.c
    firmware/dap_shape_transfer.c
    firmware/dap_shape_sequence.c
    firmware/dap_access.c
    firmware/dap_transfer.c
    firmware/dap_shift.c
    firmware/dap_sequence.c
    firmware/swd.c
    firmware/wire.c
    firmware/wire_phase.c
    firmware/wire_pins.c
)
target_compile_features(argus PRIVATE c_std_11)
target_include_directories(argus PRIVATE firmware)
target_link_libraries(argus PRIVATE pico_stdlib hardware_pio pico_multicore tinyusb_device)
set_target_properties(argus PROPERTIES LINKER_LANGUAGE C)
pico_enable_stdio_usb(argus 0)
pico_enable_stdio_uart(argus 0)
pico_generate_pio_header(argus ${CMAKE_CURRENT_LIST_DIR}/firmware/wire.pio)
pico_add_extra_outputs(argus)
