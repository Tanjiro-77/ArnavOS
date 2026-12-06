add_executable(arnavsettings
    arnavsettings.cpp
    arnavsettings.rc)
set_module_type(arnavsettings win32gui UNICODE)
add_importlibs(arnavsettings user32 gdi32 shell32 advapi32 msvcrt kernel32)
add_cd_file(TARGET arnavsettings DESTINATION reactos/system32 FOR all)
