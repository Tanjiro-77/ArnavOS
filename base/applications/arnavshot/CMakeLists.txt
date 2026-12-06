
add_executable(arnavshot arnavshot.cpp)
set_module_type(arnavshot win32gui UNICODE)
add_importlibs(arnavshot user32 gdi32 shell32 msvcrt kernel32)
add_cd_file(TARGET arnavshot DESTINATION reactos/system32 FOR all)
