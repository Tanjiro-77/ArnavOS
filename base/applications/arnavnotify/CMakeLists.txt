add_executable(arnavnotify arnavnotify.cpp)
set_module_type(arnavnotify win32gui UNICODE)
add_importlibs(arnavnotify user32 gdi32 msvcrt kernel32)
add_cd_file(TARGET arnavnotify DESTINATION reactos/system32 FOR all)
