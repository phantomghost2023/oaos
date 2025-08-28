# Kernel build configuration
# Note: This handles kernel configuration and patches
# The actual kernel build uses the Linux kernel build system

set(KERNEL_VERSION "6.6" CACHE STRING "Linux kernel version to use")
set(KERNEL_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/linux-${KERNEL_VERSION}")
set(KERNEL_CONFIG_DIR "${CMAKE_CURRENT_SOURCE_DIR}/configs")
set(KERNEL_PATCHES_DIR "${CMAKE_CURRENT_SOURCE_DIR}/patches")

# Custom target for kernel configuration
add_custom_target(kernel-config
    COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/scripts/prepare-kernel.sh ${KERNEL_VERSION}
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "Preparing kernel source and applying patches"
)

# Custom target for kernel build
add_custom_target(kernel
    COMMAND make -C ${KERNEL_SOURCE_DIR} ARCH=arm64 CROSS_COMPILE=${CMAKE_C_COMPILER_TARGET}- O=${CMAKE_BINARY_DIR}/kernel
    DEPENDS kernel-config
    COMMENT "Building Linux kernel"
)

# Install kernel image
install(FILES ${CMAKE_BINARY_DIR}/kernel/arch/arm64/boot/Image
        DESTINATION boot
        RENAME kernel.img)