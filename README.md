
# ZenithOS
A WIP x86_64 hobby operating system made in C and Assembly.

![ZenithOS](./screenshots/mainScreenshot.png)

## 1. Current state of the operating system
The main focus for now is memory management for now. Not much else to say for now.

## 2. Why this project?
I like challenges and the idea of creating an operating system intrigued me. It is also an opportunity to have a deeper insight on how computers work and to create a project to sharpen my skills and abilities.

## 3. Compiling
Prerequisites:
 - a GCC cross compiler for x86_64
 - NASM
 - internet connection

An internet connection is needed to download needed dependencies.

If you don't know how to create your toolchain check out [this article on osdev.wiki](https://osdev.wiki/wiki/GCC_Cross-Compiler). It is assumed your toolchain is in `/usr/local/cross`. In case your toolchain is in a different path change `PREFIX` and `TOOLCHAINPREFIX` variables in `kernel/GNUmakefile` like so:
 ```make
# Change PREFIX if the cross compiler is in another directory
PREFIX := your_path_here
TOOLCHAIN_PREFIX := your_prefix_here
 ```

By running the following commands everything will be compiled and included in the os image.

To generate a .iso image:
```sh
make all
```

To generate a .hdd image:
```sh
make all-hdd
```