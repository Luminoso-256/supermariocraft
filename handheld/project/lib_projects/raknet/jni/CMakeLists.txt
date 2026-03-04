project(raknet)
FILE(GLOB raknetCPPSources CONFIGURE_DEPENDS ./RaknetSources/*.cpp)
add_library(raknet ${raknetCPPSources})
