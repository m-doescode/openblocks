# Windows deployment script

configure_file(${CMAKE_CURRENT_LIST_DIR}/deploywin-install.cmake.in ${CMAKE_CURRENT_BINARY_DIR}/deploywin-install.cmake @ONLY)
install(SCRIPT ${CMAKE_CURRENT_BINARY_DIR}/deploywin-install.cmake)