
add_executable(arnavcalc arnavcalc.cpp)
set_module_type(arnavcalc win32gui UNICODE)
add_importlibs(arnavcalc user32 gdi32 msvcrt kernel32)
add_cd_file(TARGET arnavcalc DESTINATION reactos/system32 FOR all)
