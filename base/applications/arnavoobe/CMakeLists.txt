add_executable(arnavoobe arnavoobe.cpp)
set_module_type(arnavoobe win32gui UNICODE)
add_importlibs(arnavoobe user32 gdi32 shell32 advapi32 msvcrt kernel32 comctl32)
add_cd_file(TARGET arnavoobe DESTINATION reactos/system32 FOR all)