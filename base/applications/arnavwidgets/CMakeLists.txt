add_executable(arnavwidgets arnavwidgets.cpp)
set_module_type(arnavwidgets win32gui UNICODE)
add_importlibs(arnavwidgets user32 gdi32 shell32 advapi32 msvcrt kernel32)
add_cd_file(TARGET arnavwidgets DESTINATION reactos/system32 FOR all)
