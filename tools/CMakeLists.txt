add_executable(bdg bdg.cpp)
target_link_libraries(bdg PRIVATE bdg::libbdg PkgConfig::libedit)

include(GNUInstallDirs)
install(TARGETS bdg
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)