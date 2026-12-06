add_executable(arnavlauncher arnavlauncher.cpp)
set_module_type(arnavlauncher win32gui UNICODE)
add_importlibs(arnavlauncher user32 gdi32 shell32 msvcrt kernel32)
add_cd_file(TARGET arnavlauncher DESTINATION reactos/system32 FOR all)
