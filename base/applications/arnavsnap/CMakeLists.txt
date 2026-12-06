add_executable(arnavsnap arnavsnap.cpp)
set_module_type(arnavsnap win32gui UNICODE)
add_importlibs(arnavsnap user32 gdi32 msvcrt kernel32)
add_cd_file(TARGET arnavsnap DESTINATION reactos/system32 FOR all)
