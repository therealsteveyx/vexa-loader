# vexa loader

imgui loader ui i made in c++ and dx11

![vexa loader](docs/loader.png)

its only the ui

login and launch are fake so any username and password gets you in and launch just plays the animation

call `reject_login` and `set_offline` in `src/loader/loader.h` to show the error screens

### build

open `vexa_loader.sln` in visual studio 2022 and build release x64

drag it from anywhere and esc closes it

### libs

- imgui (slightly modified)
- freetype
- nanosvg
- stb
- lucide icons
- flag-icons
- montserrat and noto fonts

licenses are in `thirdparty`
