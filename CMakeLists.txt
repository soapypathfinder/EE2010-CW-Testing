cmake_minimum_required(VERSION 3.16)
project(src)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(.)

add_executable(src
        CommunicationLink.cpp
        CommunicationLink.h
        EventLogger.cpp
        EventLogger.h
        FewestLinks.cpp
        FewestLinks.h
        main.cpp
        Message.cpp
        Message.h
        Network.cpp
        Network.h
        NetworkNode.cpp
        NetworkNode.h
        PreferredRoute.cpp
        PreferredRoute.h
        RoutingPolicy.cpp
        RoutingPolicy.h
        SimulationEngine.cpp
        SimulationEngine.h)
