set(FLASHDB_DIR "${PROJECT_SOURCE_DIR}/FlashDB-2.2.0")

if(NOT EXISTS "${FLASHDB_DIR}/src/fdb.c")
    message(FATAL_ERROR "FlashDB source not found: ${FLASHDB_DIR}")
endif()

# 假设 CubeMX 的可执行 target 名为 ${CMAKE_PROJECT_NAME}。
# 如果你的 target 名不同，请替换成实际名称。
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    "${FLASHDB_DIR}/src/fdb.c"
    "${FLASHDB_DIR}/src/fdb_kvdb.c"
    "${FLASHDB_DIR}/src/fdb_utils.c"

    "${FLASHDB_DIR}/port/fal/src/fal.c"
    "${FLASHDB_DIR}/port/fal/src/fal_flash.c"
    "${FLASHDB_DIR}/port/fal/src/fal_partition.c"

    "${PROJECT_SOURCE_DIR}/Core/Src/fal_flash_stm32g4.c"
    "${PROJECT_SOURCE_DIR}/Core/Src/flashdb_app.c"
)

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    "${FLASHDB_DIR}/inc"
    "${FLASHDB_DIR}/port/fal/inc"
    "${PROJECT_SOURCE_DIR}/Core/Inc"
)