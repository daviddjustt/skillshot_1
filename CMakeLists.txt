# Versão mínima do CMake
cmake_minimum_required(VERSION 3.10)

# Nome do projeto
project(ProcessadorDeAlvos)

# Requer C++17 (para std::filesystem)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# Encontrar o pacote OpenCV (obrigatório)
find_package(OpenCV CONFIG REQUIRED)

# Mostrar a versão e os caminhos (útil para debug)
message(STATUS "OpenCV version: ${OpenCV_VERSION}")
message(STATUS "OpenCV libraries: ${OpenCV_LIBS}")
message(STATUS "OpenCV include dirs: ${OpenCV_INCLUDE_DIRS}")

# Incluir os cabeçalhos do OpenCV
include_directories(${OpenCV_INCLUDE_DIRS})

# Adicionar o nosso executável (que é feito do nosso arquivo .cpp)
add_executable(process_targets process_targets.cpp)

# Linkar o executável com as bibliotecas do OpenCV
target_link_libraries(process_targets ${OpenCV_LIBS})