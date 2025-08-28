# Copyright (c) 2025 Maximilian Kirschner, Ben Krusekamp
# Licensed under the MIT license. See LICENSE file in the project root for details.
# SPDX-License-Identifier: MIT

import subprocess
import glob
import os

OBJCOPY = "riscv32-unknown-elf-objcopy"

class ObjectFile:
    def __init__(self, source_dir, name):
        self.source_dir = source_dir
        self.name = name

        # Find object files
        object_files = glob.glob(f"./program/build/{self.source_dir}/**/*.o", recursive=True)
        if not object_files:
            print("No object files found")
            exit(1)

        # Ensure build directory exists
        os.makedirs("./build", exist_ok=True)

        # Uniting object files
        output_file = f"./build/vector_program_{self.name}.o"
        unite_cmd = ["ld.lld-19", "-r"] + object_files + ["-o", output_file]
        result_unite = subprocess.run(unite_cmd)
        if result_unite.returncode != 0:
            print("Uniting the object files into one large one failed")
            exit(1)

        # Hiding symbols
        result_hide_symbols = subprocess.run([OBJCOPY, "--localize-hidden", output_file])
        if result_hide_symbols.returncode != 0:
            print(f"Hiding symbols failed for {output_file}")
            exit(1)

    def globalize_symbol(self, symbol_name):
        result = subprocess.run([OBJCOPY, f"--globalize-symbol={symbol_name}", f"build/vector_program_{self.name}.o"])
        if result.returncode != 0:
            print(f"Globalizing {symbol_name} for vector_program_{self.name}.o failed")

    def rename_symbol(self, old_name, new_name):
        result = subprocess.run([OBJCOPY, "--redefine-sym", f"{old_name}={new_name}", f"build/vector_program_{self.name}.o"])
        if result.returncode != 0:
            print(f"Renaming {old_name} for vector_program_{self.name}.o failed")
            exit(1)

    def globalize_and_rename(self, symbol_name):
        self.globalize_symbol(symbol_name)
        new_name = f"{symbol_name}_{self.name}"
        self.rename_symbol(symbol_name, new_name)
        return new_name
