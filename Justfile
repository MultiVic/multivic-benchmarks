default:
    @just --list

compile BENCHMARK:
    # compile benchmark
    cd ./benchmarks/{{BENCHMARK}} && python ./compile.py
    cp ./benchmarks/{{BENCHMARK}}/build/command_provider.c ./management_core/src/command/
    cp ./benchmarks/{{BENCHMARK}}/build/lld_link.ld ./
    cp ./benchmarks/{{BENCHMARK}}/build/*.o ./build
    # compile rest
    cd ./management_core/ && make
    ld.lld-19 -r $(find ./management_core/build/ -type f -name "*.o") -o ./build/management_core.o
    cd ./vector_loader/ && make all vmem
    ./change_vma.sh
    clang-19 -target riscv32 -march=rv32imv -mabi=ilp32 -static -mcmodel=medany -fuse-ld=lld -Wno-unused-command-line-argument -g3 -fvisibility=hidden -nostdlib -nostartfiles -Wall -T lld_link.ld ./build/*.o -o build/out.elf
    riscv32-unknown-elf-objcopy -O binary build/out.elf build/out.bin

    srec_cat build/out.bin -binary -crop 0x000000 0x010000                   -byte-swap 4 -o build/rom.vmem -vmem
    srec_cat build/out.bin -binary -crop 0x100000 0x110000 -offset -0x100000 -byte-swap 4 -o build/ram.vmem -vmem


dis:
    riscv32-unknown-elf-objdump -d ./build/out.elf > ./build/dis.asm
    nvim ./build/dis.asm

elf:
    riscv32-unknown-elf-readelf -a ./build/out.elf > build/elf.asm
    nvim build/elf.asm

elf_vector:
    riscv32-unknown-elf-readelf -a ./vector_loader/build/test.elf > build/elf_vector.asm
    nvim build/elf_vector.asm

dis_vector:
    riscv32-unknown-elf-objdump -d ./vector_loader/build/test.elf > build/dis_vector.asm
    nvim build/dis_vector.asm

clean:
    cd ./management_core/ && make clean
    cd ./vector_loader/ && make clean
    rm -r ./build/* 
