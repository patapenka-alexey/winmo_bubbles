# TODO

- [ ] Use `SDL_GetPrefPath` on Android for saving files ([SDL Wiki](https://wiki.libsdl.org/SDL_GetPrefPath))
- [ ] Integrate project for Android Studio (use CMake to prepare files)
- [ ] Review render system for correct objects scaling and rotation (currently scales and rotates relative to screen center — should use texture/animation-local origins)
- [ ] Windows installer improvements:
  - [ ] Update internal pictures
  - [ ] Ask user about overwriting config file
- [ ] Create settings handler class (parse ini file, store all settings, provide on request)
- [ ] Update selecting mechanism using a recursive solution
