cmake_minimum_required(VERSION 3.16)
project(swarmbus_p1_p2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(swarmbus_net src/udp_socket.cpp)
target_include_directories(swarmbus_net PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_options(swarmbus_net PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)

add_executable(unicast_sender src/unicast_sender.cpp)
target_link_libraries(unicast_sender PRIVATE swarmbus_net)
add_executable(unicast_receiver src/unicast_receiver.cpp)
target_link_libraries(unicast_receiver PRIVATE swarmbus_net)
add_executable(multicast_sender src/multicast_sender.cpp)
target_link_libraries(multicast_sender PRIVATE swarmbus_net)
add_executable(multicast_receiver src/multicast_receiver.cpp)
target_link_libraries(multicast_receiver PRIVATE swarmbus_net)

foreach(target unicast_sender unicast_receiver multicast_sender multicast_receiver)
  target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endforeach()
