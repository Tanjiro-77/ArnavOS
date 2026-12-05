add_executable(arnavdropzone arnavdropzone.cpp)
set_module_type(arnavdropzone win32gui UNICODE)
add_importlibs(arnavdropzone user32 gdi32 shell32 msvcrt kernel32)
add_cd_file(TARGET arnavdropzone DESTINATION reactos/system32 FOR all)
