#find_package(Boost REQUIRED)
find_package(UHD "4.2.0" REQUIRED UHD) # UHD version 4.2 and above is required for the SPI functionality

# Add USRP SPI for SIVERS library
add_library(usrp_spi_sivers SHARED ${CMAKE_CURRENT_SOURCE_DIR}/lib_usrp_spi_sivers/src/usrp_spi_sivers.cpp)
target_include_directories(usrp_spi_sivers PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/lib_usrp_spi_sivers/include)
target_link_libraries(usrp_spi_sivers PRIVATE ${UHD_LIBRARIES} ${Boost_LIBRARIES})
set_target_properties(usrp_spi_sivers PROPERTIES LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
# suppress compiler warnings
target_compile_options(usrp_spi_sivers PUBLIC -Wno-return-type)

add_library(oai_usrpdevif MODULE usrp_lib.cpp)
#target_include_directories(oai_usrpdevif PRIVATE Boost::boost)
target_link_libraries(oai_usrpdevif PRIVATE ${UHD_LIBRARIES})
target_include_directories(oai_usrpdevif PRIVATE ${UHD_INCLUDE_DIRS})
target_link_libraries(oai_usrpdevif PRIVATE usrp_spi_sivers)
target_link_libraries(oai_usrpdevif PRIVATE UTIL)
set_target_properties(oai_usrpdevif PROPERTIES LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
add_custom_command(TARGET oai_usrpdevif POST_BUILD
                   COMMAND ${CMAKE_COMMAND} -E create_symlink liboai_usrpdevif.so liboai_device.so
                   WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
