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
    ld.lld -r $(find ./management_core/build/ -type f -name "*.o") -o ./build/management_core.o
    cd ./vector_loader/ && make all vmem
    ./change_vma.sh
    clang-19 -target riscv32 -march=rv32imv -mabi=ilp32 -static -mcmodel=medany -fuse-ld=lld -Wno-unused-command-line-argument -g3 -fvisibility=hidden -nostdlib -nostartfiles -Wall -T lld_link.ld ./build/*.o -o build/out.elf
    riscv32-unknown-elf-objcopy -O binary build/out.elf build/out.bin

    srec_cat build/out.bin -binary -crop 0x000000 0x010000                   -byte-swap 4 -o build/rom.vmem -vmem
    srec_cat build/out.bin -binary -crop 0x100000 0x110000 -offset -0x100000 -byte-swap 4 -o build/ram.vmem -vmem

link BENCHMARK:
    # hide symbols -> needs to happen in compile.py
    riscv32-unknown-elf-objcopy --localize-hidden build/vector_program.o
    riscv32-unknown-elf-objcopy --globalize-symbol=entry build/vector_program.o
    #riscv32-unknown-elf-objcopy --localize-symbol=_start build/management_core.o

    # link
    # change VMA
    # TODO: how can we automate this - give program authority to benchmark?
    # or have a magic word in each section that needs to be changed -> easiest magic word "vicuna"
    riscv32-unknown-elf-objcopy --change-section-vma .text_vector=4096 build/out.elf
    # We now recompile the programs and copy their content over the original field. Do we still need to do this?
    mkdir -p ./build/program_fix
    # TODO: how can we automate this and is it possible to avoid this. For now, we ignore it to see what happens
    # we could precompile the program_fix directory and then iterate over each element in there easiest way: precompile
    #clang-19 -target riscv32 -march=rv32imv -mabi=ilp32 -static -mcmodel=medany -fuse-ld=lld -Wno-unused-command-line-argument -g3 -fvisibility=hidden -nostdlib -nostartfiles -Wall -T ./benchmarks/{{BENCHMARK}}/lld_link.ld ./build/vector_program.o -o ./build/program_fix/out.elf
    #riscv32-unknown-elf-objcopy -j .text -O binary ./build/program_fix/out.elf ./build/program_fix/text.bin
    #riscv32-unknown-elf-objcopy --update-section  .text_vector=./build/program_fix/text.bin ./build/out.elf
    #riscv32-unknown-elf-objcopy --set-section-flags .text_vector=alloc,readonly ./build/out.elf

    # Generate vmem -> always the same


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
    cd ./benchmarks/*/ && make clean
    rm -r ./build/* 
