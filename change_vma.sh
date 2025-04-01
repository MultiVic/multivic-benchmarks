for sec in $(objdump -h ./build/out.elf | awk '/vicuna_text/ {print $2}'); do
    objcopy --change-section-vma $sec=0x1000 ./build/out.elf
done
# TODO: do we also need this for data sections?
