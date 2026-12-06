add_executable(arnavquick arnavquick.cpp)
set_module_type(arnavquick win32gui UNICODE)
add_importlibs(arnavquick user32 gdi32 shell32 advapi32 msvcrt kernel32)
add_cd_file(TARGET arnavquick DESTINATION reactos/system32 FOR all)
