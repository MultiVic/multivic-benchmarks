import subprocess

class ObjectFile:
    def __init__(self, source_dir, name):
        self.source_dir = source_dir
        self.name = name
        unite_cmd = f"ld.lld -r $(find ./program/build/{self.source_dir} -type f -name \"*.o\") -o ./build/vector_program_{self.name}.o"
        result_unite = subprocess.run(["sh", "-c", unite_cmd])
        if result_unite.returncode != 0:
            print("Uniting the object files into one large one failed")
            exit(1)
        result_hide_symbols = subprocess.run(
            ["sh", "-c", f"riscv32-unknown-elf-objcopy --localize-hidden ./build/vector_program_{self.name}.o"])
        if result_hide_symbols.returncode != 0:
            print(f"hiding symbols failed for vector_program_{self.name}.o")
            exit(1)

    def globalize_symbol(self, symbol_name):
        result = subprocess.run(
            ["sh", "-c", f"riscv32-unknown-elf-objcopy --globalize-symbol={symbol_name} build/vector_program_{self.name}.o"])
        if result.returncode != 0:
            print(
                f"globalizing {symbol_name} for vector_program_{self.name}.o failed")

    def rename_symbol(self, old_name, new_name):
        result = subprocess.run(
            ["sh", "-c", f"riscv32-unknown-elf-objcopy --redefine-sym {old_name}={new_name} build/vector_program_{self.name}.o"])
        if result.returncode != 0:
            print(
                f"renaming {old_name} for vector_program_{self.name}.o failed")
            exit(1)

    def globalize_and_rename(self, symbol_name):
        self.globalize_symbol(symbol_name)
        new_name = f"{symbol_name}_{self.name}"
        self.rename_symbol(symbol_name, new_name)
        return new_name
