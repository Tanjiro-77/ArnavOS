add_executable(arnavtheme arnavtheme.cpp)
set_module_type(arnavtheme win32gui UNICODE)
add_importlibs(arnavtheme user32 gdi32 shell32 advapi32 msvcrt kernel32)
add_cd_file(TARGET arnavtheme DESTINATION reactos/system32 FOR all)
