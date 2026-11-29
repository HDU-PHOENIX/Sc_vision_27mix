cmake_minimum_required(VERSION 3.16)

# omniperception does not call OpenVINO directly; it only used to link it.
add_library(omniperception OBJECT
    decider.cpp
    perceptron.cpp
)
