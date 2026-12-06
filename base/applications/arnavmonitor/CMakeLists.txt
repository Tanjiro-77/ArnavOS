add_executable(arnavmonitor arnavmonitor.cpp)
set_module_type(arnavmonitor win32gui UNICODE)
add_importlibs(arnavmonitor user32 gdi32 shell32 msvcrt kernel32)
add_cd_file(TARGET arnavmonitor DESTINATION reactos/system32 FOR all)
