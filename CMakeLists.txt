cmake_minimum_required(VERSION 3.14)
project(TowerDefense C)

set(CMAKE_C_STANDARD 11)

include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
        raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG 5.5
        GIT_SHALLOW 1
)
FetchContent_MakeAvailable(raylib)

add_executable(TowerDefense main.c
        jogo.c
        jogo.h
        interface.c
        interface.h
        ranking.c
        ranking.h
        torres.c
        torres.h
        economia.c
        economia.h
        inimigos.c
        inimigos.h
        mapa.c
        mapa.h
        fonte.c
        fonte.h
        tipos.h)
target_link_libraries(TowerDefense PRIVATE raylib)

if(UNIX AND NOT APPLE)
    target_link_libraries(TowerDefense PRIVATE m)
endif()

# Copia todos os mapas (mapa.txt, mapa1.txt, mapa2.txt...) para a pasta do executável
file(GLOB MAPAS_TXT CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/mapa*.txt")
foreach(MAPA IN LISTS MAPAS_TXT)
    get_filename_component(NOME_MAPA "${MAPA}" NAME)
    add_custom_command(TARGET TowerDefense POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${MAPA}"
            "$<TARGET_FILE_DIR:TowerDefense>/${NOME_MAPA}"
    )
endforeach()

# Copia a fonte personalizada, se existir na pasta do projeto
if(EXISTS "${CMAKE_SOURCE_DIR}/fonte.ttf")
    add_custom_command(TARGET TowerDefense POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_SOURCE_DIR}/fonte.ttf"
            "$<TARGET_FILE_DIR:TowerDefense>/fonte.ttf"
    )
endif()

# Copia ranking.txt apenas se ainda não existir na pasta de build (para não apagar recordes ao recompilar)
file(WRITE "${CMAKE_BINARY_DIR}/copiar_ranking.cmake"
        "if(EXISTS \"\${ORIGEM}\" AND NOT EXISTS \"\${DESTINO}\")\n"
        "    execute_process(COMMAND \"\${CMAKE_COMMAND}\" -E copy_if_different \"\${ORIGEM}\" \"\${DESTINO}\")\n"
        "endif()\n"
)

add_custom_command(TARGET TowerDefense POST_BUILD
        COMMAND ${CMAKE_COMMAND}
        -DORIGEM="${CMAKE_SOURCE_DIR}/ranking.txt"
        -DDESTINO="$<TARGET_FILE_DIR:TowerDefense>/ranking.txt"
        -P "${CMAKE_BINARY_DIR}/copiar_ranking.cmake"
)