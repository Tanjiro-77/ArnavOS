spec2def(aiapi.dll aiapi.spec ADD_IMPORTLIB)
add_library(aiapi MODULE
    aiapi.cpp
    ${CMAKE_CURRENT_BINARY_DIR}/aiapi.def)
set_module_type(aiapi win32dll UNICODE)
add_importlibs(aiapi msvcrt kernel32)
add_cd_file(TARGET aiapi DESTINATION reactos/system32 FOR all)
