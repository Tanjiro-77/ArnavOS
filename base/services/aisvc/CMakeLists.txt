add_executable(aisvc aisvc.cpp)
set_module_type(aisvc win32cui UNICODE)
add_importlibs(aisvc advapi32 winhttp msvcrt kernel32)
add_cd_file(TARGET aisvc DESTINATION reactos/system32 FOR all)
