add_executable(arnavclip arnavclip.cpp)
set_module_type(arnavclip win32gui UNICODE)
add_importlibs(arnavclip user32 gdi32 msvcrt kernel32)
add_cd_file(TARGET arnavclip DESTINATION reactos/system32 FOR all)
