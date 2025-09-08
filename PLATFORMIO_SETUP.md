
# SETUP

After you open this project using platformio, put this in the workspace settings such that clangd recognizes the cross compiler libraries and the c_cpp_properties properly. So it will recognize your own header files.


```
{
  "clangd.arguments": [
    "--compile-commands-dir=${workspaceFolder}",
    "--query-driver=**/xtensa-esp32-elf-*",
    "--sysroot=/home/you/.platformio/packages/toolchain-xtensa-esp32/xtensa-esp32-elf"
  ]
}
```
