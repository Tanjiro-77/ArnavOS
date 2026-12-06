
add_executable(arnavbackup arnavbackup.cpp)
set_module_type(arnavbackup win32gui UNICODE)
add_importlibs(arnavbackup user32 gdi32 shell32 msvcrt kernel32)
add_cd_file(TARGET arnavbackup DESTINATION reactos/system32 FOR all)
