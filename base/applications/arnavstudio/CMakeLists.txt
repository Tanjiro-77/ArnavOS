add_executable(arnavstudio arnavstudio.cpp)
set_module_type(arnavstudio win32gui UNICODE)
add_importlibs(arnavstudio user32 gdi32 msvcrt kernel32)
add_cd_file(TARGET arnavstudio DESTINATION reactos/system32 FOR all)
