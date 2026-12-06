
add_executable(arnavdoctor arnavdoctor.cpp)
set_module_type(arnavdoctor win32gui UNICODE)
add_importlibs(arnavdoctor user32 gdi32 comctl32 advapi32 msvcrt kernel32)
add_cd_file(TARGET arnavdoctor DESTINATION reactos/system32 FOR all)
