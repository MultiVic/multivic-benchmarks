# Copyright (c) 2025 Ben Krusekamp
# Licensed under the MIT license. See LICENSE file in the project root for details.
# SPDX-License-Identifier: MIT

import os
end_prefix = "load_end_"
start_prefix = "load_start_"


class Section:
    def __init__(self, section_name, source_section):
        self.section_name = section_name
        self.source_section = source_section

    def toLinkerCode(self) -> str:
        return f"""
.{self.section_name} : {{ KEEP({self.source_section}) }} >ram
    {self.getStartSymbol()} = LOADADDR(.{self.section_name});
    {self.getEndSymbol()}  = LOADADDR(.{self.section_name}) + SIZEOF(.{self.section_name});
        """.strip()

    def getStartSymbol(self) -> str:
        return f"{start_prefix}{self.section_name}"

    def getEndSymbol(self) -> str:
        return f"{end_prefix}{self.section_name}"

    def toExternDeclaration(self) -> str:
        return f"""
            extern const uint32_t* {self.getStartSymbol()};
            extern const uint32_t* {self.getEndSymbol()};
        """.strip()


def modifyLdFile(output_path: str, sections: list):
    script_dir = os.path.dirname(os.path.abspath(__file__))
    template_path = os.path.join(script_dir, "template.ld")
    replacement = combineSections(sections)

    try:
        with open(template_path, 'r', encoding='utf-8') as file:
            content = file.read()

        modified_content = content.replace("SECTIONS_VICUNA", replacement)

        with open(output_path, 'w', encoding='utf-8') as file:
            file.write(modified_content)

        print(f"Modified file written to {output_path}")
    except Exception as e:
        print(f"Error: {e}")


def combineSections(sections: list) -> str:
    return "\n".join([sec.toLinkerCode() for i, sec in enumerate(sections)])
