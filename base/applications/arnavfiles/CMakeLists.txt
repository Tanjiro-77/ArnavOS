add_executable(arnavfiles arnavfiles.cpp)
set_module_type(arnavfiles win32gui UNICODE)
add_importlibs(arnavfiles user32 gdi32 shell32 msvcrt kernel32)
add_cd_file(TARGET arnavfiles DESTINATION reactos/system32 FOR all)
