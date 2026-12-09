# Project for Computer Graphics course at Polimi

## Our goal
### Haunted Castle Explorer
Design a simplified 3D real-time exploration of a haunted castle. The user must be able to
navigate through the rooms and interact with the environment such as, for example, open
secret passages, pick up objects, light candles, or trigger hidden mechanisms.

## Dependencies
In Ubuntu/Debian install these dependencies
```sh
sudo apt install -y cmake ninja-build build-essential \
                    clang-format git pkg-config libvulkan-dev \
                    glslang-dev libglfw3-dev libglm-dev glslang-tools glslc
```

In Windows [LunarG Vulkan SDK](https://vulkan.lunarg.com/sdk/home) is needed, other dependencies will be downloaded by CMake.

**MinGW 14.0 is the recomendded Windows compiler, MinGW 11.x does not work properly**

## Build
```sh
cmake -B build
cmake --build build
```

## Run 
```sh
cd build
./main
```