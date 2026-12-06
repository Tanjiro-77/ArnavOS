add_executable(arnav_ai arnav_ai.cpp)
set_module_type(arnav_ai win32gui UNICODE)
add_importlibs(arnav_ai user32 gdi32 shell32 advapi32 msvcrt kernel32)
add_cd_file(TARGET arnav_ai DESTINATION reactos/system32 FOR all)
