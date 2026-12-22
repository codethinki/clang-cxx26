# Loaded by CMake after its own compiler rules (CMAKE_USER_MAKE_RULES_OVERRIDE,
# see windows.cmake). For clang-cl, CMake writes the header dependencies with
# -clang:-MD, and ccache does not cache a compilation with any -clang: option.
# /showIncludes gives Ninja the same information, and ccache supports it.
foreach(lang C CXX)
  set(CMAKE_DEPFILE_FLAGS_${lang} "/showIncludes")
  set(CMAKE_${lang}_DEPFILE_FORMAT msvc)
endforeach()
