build:
    cd ./management_core/ && make
    ld.lld -r $(find ./management_core/build/ -type f -name "*.o") -o ./build/management_core.o
    cd ./vector_program/ && make
    ld.lld -r $(find ./vector_program/build/ -type f -name "*.o") -o ./build/vector_program.o
    cd ./vector_loader/ && make all vmem
link:
    riscv32-unknown-elf-objcopy --localize-hidden build/vector_program.o
    riscv32-unknown-elf-objcopy --localize-symbol=_start build/management_core.o
    clang-17 -march=rv32imv -mabi=ilp32 -static -mcmodel=medany -fuse-ld=lld -Wno-unused-command-line-argument -g3 -fvisibility=hidden -nostdlib -nostartfiles -Wall -T lld_link.ld ./build/*.o -o out.elf

look:
    riscv32-unknown-elf-objdump -d ./build/management_core.o > ./build/dis.asm
    nvim ./build/dis.asm

