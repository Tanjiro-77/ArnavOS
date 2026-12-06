add_executable(arnavnotes arnavnotes.cpp)
set_module_type(arnavnotes win32gui UNICODE)
add_importlibs(arnavnotes user32 gdi32 msvcrt kernel32)
add_cd_file(TARGET arnavnotes DESTINATION reactos/system32 FOR all)
