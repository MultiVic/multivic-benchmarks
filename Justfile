default:
    @just --list

build:
    cd ./management_core/ && make
    ld.lld -r $(find ./management_core/build/ -type f -name "*.o") -o ./build/management_core.o
    cd ./vector_program/ && make
    ld.lld -r $(find ./vector_program/build/ -type f -name "*.o") -o ./build/vector_program.o
    cd ./vector_loader/ && make all vmem
link:
    riscv32-unknown-elf-objcopy --localize-hidden build/vector_program.o
    riscv32-unknown-elf-objcopy --localize-symbol=_start build/management_core.o
    clang-19 -target riscv32 -march=rv32imv -mabi=ilp32 -static -mcmodel=medany -fuse-ld=lld -Wno-unused-command-line-argument -g3 -fvisibility=hidden -nostdlib -nostartfiles -Wall -T lld_link.ld ./build/*.o -o out.elf
    riscv32-unknown-elf-objcopy --change-section-vma .text_vector=0 out.elf
    #llvm-link-19 -target riscv32 -march=rv32imv -mabi=ilp32  -g3  -nostdlib -T lld_link.ld ./build/*.o -o out.elf
    #llvm-19 -target riscv32 -march=rv32imv -mabi=ilp32  -g3  -nostdlib -T lld_link.ld ./build/*.o -o out.elf
    #llvm-link-19 -S=rv32imv -T lld_link.ld ./build/*.o -o out.elf

dis:
    riscv32-unknown-elf-objdump -d ./out.elf > ./build/dis.asm
    nvim ./build/dis.asm

elf:
    riscv32-unknown-elf-readelf -a out.elf > elf.asm
    nvim elf.asm

clean:
    cd ./management_core/ && make clean
    cd ./vector_loader/ && make clean
    cd ./vector_program/ && make clean
    rm -r ./build/*
