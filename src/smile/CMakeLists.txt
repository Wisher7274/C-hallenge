# smile 没有 main()，是纯库，构建为静态库
add_library(smile STATIC
    smile.c
)

# PUBLIC: 链接 smile 的目标自动获得 include 路径，可直接 #include "smile.h"
target_include_directories(smile PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
