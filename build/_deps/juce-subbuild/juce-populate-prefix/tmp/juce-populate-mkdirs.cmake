# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file LICENSE.rst or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION ${CMAKE_VERSION}) # this file comes with cmake

# If CMAKE_DISABLE_SOURCE_CHANGES is set to true and the source directory is an
# existing directory in our source tree, calling file(MAKE_DIRECTORY) on it
# would cause a fatal error, even though it would be a no-op.
if(NOT EXISTS "/Users/jonaslund/Documents/Antigravity/KretzDrumVST/build/_deps/juce-src")
  file(MAKE_DIRECTORY "/Users/jonaslund/Documents/Antigravity/KretzDrumVST/build/_deps/juce-src")
endif()
file(MAKE_DIRECTORY
  "/Users/jonaslund/Documents/Antigravity/KretzDrumVST/build/_deps/juce-build"
  "/Users/jonaslund/Documents/Antigravity/KretzDrumVST/build/_deps/juce-subbuild/juce-populate-prefix"
  "/Users/jonaslund/Documents/Antigravity/KretzDrumVST/build/_deps/juce-subbuild/juce-populate-prefix/tmp"
  "/Users/jonaslund/Documents/Antigravity/KretzDrumVST/build/_deps/juce-subbuild/juce-populate-prefix/src/juce-populate-stamp"
  "/Users/jonaslund/Documents/Antigravity/KretzDrumVST/build/_deps/juce-subbuild/juce-populate-prefix/src"
  "/Users/jonaslund/Documents/Antigravity/KretzDrumVST/build/_deps/juce-subbuild/juce-populate-prefix/src/juce-populate-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "/Users/jonaslund/Documents/Antigravity/KretzDrumVST/build/_deps/juce-subbuild/juce-populate-prefix/src/juce-populate-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "/Users/jonaslund/Documents/Antigravity/KretzDrumVST/build/_deps/juce-subbuild/juce-populate-prefix/src/juce-populate-stamp${cfgdir}") # cfgdir has leading slash
endif()
