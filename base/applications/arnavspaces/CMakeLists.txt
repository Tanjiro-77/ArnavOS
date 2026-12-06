
add_executable(arnavspaces arnavspaces.cpp)
set_module_type(arnavspaces win32gui UNICODE)
add_importlibs(arnavspaces user32 gdi32 msvcrt kernel32)
add_cd_file(TARGET arnavspaces DESTINATION reactos/system32 FOR all)
