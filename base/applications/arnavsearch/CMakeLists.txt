add_executable(arnavsearch arnavsearch.cpp)
set_module_type(arnavsearch win32gui UNICODE)
add_importlibs(arnavsearch user32 gdi32 shell32 msvcrt kernel32)
add_cd_file(TARGET arnavsearch DESTINATION reactos/system32 FOR all)
