
add_executable(arnavclock arnavclock.cpp)
set_module_type(arnavclock win32gui UNICODE)
add_importlibs(arnavclock user32 gdi32 msvcrt kernel32)
add_cd_file(TARGET arnavclock DESTINATION reactos/system32 FOR all)
