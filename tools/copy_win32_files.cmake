# Run by CMakeLists.txt after s3k-win32 is built: puts the files that the game reads beside it.
if(NOT EXISTS "${TO}/gamepad.ini")
  file(COPY "${FROM}/platform/win32/gamepad.ini" DESTINATION "${TO}")
endif()
foreach(pack normal easy)
  if(EXISTS "${FROM}/build/jam/${pack}.lay" AND NOT EXISTS "${TO}/jam/${pack}.lay")
    file(COPY "${FROM}/build/jam/${pack}.lay" DESTINATION "${TO}/jam")
  endif()
endforeach()
