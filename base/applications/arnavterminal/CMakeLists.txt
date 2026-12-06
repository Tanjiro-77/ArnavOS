add_executable(arnavterminal arnavterminal.cpp)
set_module_type(arnavterminal win32gui UNICODE)
add_importlibs(arnavterminal user32 gdi32 msvcrt kernel32)
add_cd_file(TARGET arnavterminal DESTINATION reactos/system32 FOR all)
