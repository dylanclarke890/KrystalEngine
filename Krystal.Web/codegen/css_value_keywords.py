#
# Copyright (C) 2022 Apple Inc. All rights reserved.
#
# Redistribution and use in source and binary forms, with or without
# modification, are permitted provided that the following conditions
# are met:
# 1. Redistributions of source code must retain the above copyright
#    notice, this list of conditions and the following disclaimer.
# 2. Redistributions in binary form must reproduce the above copyright
#    notice, this list of conditions and the following disclaimer in the
#    documentation and/or other materials provided with the distribution.
#
# THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
# AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
# THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
# PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
# BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
# CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
# SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
# INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
# CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
# ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
# THE POSSIBILITY OF SUCH DAMAGE.

import argparse
import re
import textwrap

import os
from utils import run_gperf, Writer

GENERATOR_NAME = "codegen/css_value_keywords.py"


def generate(args: argparse.Namespace):
    parsing_context = ParsingContext(verbose=args.verbose)

    parsed_values: list[Value] = []
    for value_file_path in args.values:
        with open(value_file_path, "r") as values_file:
            extract_values_from_file(parsing_context, parsed_values, values_file)

    if args.verbose:
        print(f"{len(parsed_values)} values active for code generation")

    output_hpp_dir = args.output_headers_dir

    generation_context = GenerationContext(parsed_values, verbose=args.verbose, gperf_executable=args.gperf_executable, output_hpp_dir=output_hpp_dir)
    generation_context.generate_keyword_id_hpp()
    generation_context.generate_keyword_id_gperf()

    output_cpp_dir = args.output_sources_dir
    run_gperf(
        gperf_executable=args.gperf_executable,
        filename="KeywordId",
        output_cpp_dir=os.path.join(output_cpp_dir, "CSS/Values/Keywords"),
        remove_gperf_file=True,
    )


def extract_values_from_file(parsing_context, parsed_values, values_file):
    for line in values_file:
        # Remove any text after a "//" comment string is started.
        index = line.find("//")
        if index != -1:
            line = line[:index]

            # Remove any trailing whitespace.
        line = line.rstrip()

        # If the line is empty at this point, we can just skip it.
        if not line:
            continue

            # Parse the line into its constituent parts: a "value", then optionally an "id" attribute.
        parts = line.split(" ")

        # The first part will always be the name.
        name = parts[0]

        # There may additionally be attributes of the form "foo=bar" after
        # the name.
        id = None

        for attribute_string in parts[1:]:
            if attribute_string.partition("=")[0] != "id":
                raise Exception(f"Unknown attribute '{attribute_string}' for value '{name}'.")
            id = attribute_from_attribute_string(id, "id", attribute_string, name)

        parsed_values.append(Value(name, id))


class ParsingContext:
    def __init__(self, *, verbose: bool):
        self.verbose = verbose


class Value:
    name: str
    id_without_prefix: str

    def __init__(self, name: str, id_without_prefix: str | None):
        self.name = name
        self.id_without_prefix = id_without_prefix or Value.convert_name_to_id(name)

    def __str__(self):
        return f"Value [{self.name}, id={self.id_without_prefix}]"

    def __repr__(self):
        return self.__str__()

    @staticmethod
    def convert_name_to_id(name):
        return re.sub(r"(^[^-])|-(.)", lambda m: (m[1] or m[2]).upper(), name)

    @property
    def name_lowercase(self):
        return self.name.lower()

    @property
    def id(self):
        return f"KeywordId::{self.id_without_prefix}"


def attribute_from_attribute_string(
    attribute: str | None, attribute_name: str, attribute_string: str, value: str
) -> str | None:
    attribute_parts = attribute_string.partition("=")

    if attribute_parts[0] != attribute_name:
        return attribute

    if attribute:
        raise Exception(f"More than one '{attribute_name}' attribute specified for value '{value}'.")

    if not attribute_parts[2]:
        raise Exception(f"Empty '{attribute_name}' attribute specified for value '{value}'.")

    return attribute_parts[2]


# GENERATION


class GenerationContext:
    def __init__(self, values: list[Value], *, verbose: bool, gperf_executable: str, output_hpp_dir: str):
        self.values = values
        self.verbose = verbose
        self.gperf_executable = gperf_executable
        self.output_hpp_dir = output_hpp_dir

    # Shared generation constants.

    number_of_predefined_values = 1

    def generate_keyword_id_hpp(self):
        output_path = os.path.join(self.output_hpp_dir, "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp")
        os.makedirs(os.path.dirname(output_path), exist_ok=True)
        with open(output_path, "w") as output_file:
            writer = Writer(output_file)
            writer.hpp_prelude(
                generator_name=GENERATOR_NAME,
                headers=[
                    "Krystal.Web/CSS/Syntax/ParserContext.hpp",
                    "Krystal.Web/CSS/CSSOM/CSSOMString.hpp",
                    "Krystal.Web/CSS/Values/Keywords/Keyword.hpp",
                ],
            )

            with writer.namespace(namespace="krys::web::css"):
                self._generate_hpp_property_constants(to=writer)
                self._generate_hpp_forward_declarations(to=writer)
                self._generate_hpp_constant_aliases(to=writer)

    def _generate_hpp_property_constants(self, *, to: Writer):
        with to.enum_class_block(name="KeywordId", underlying_type="uint16"):
            to.enum_member(name="Invalid", value=0)
            count = GenerationContext.number_of_predefined_values
            max_length = 0
            for value in self.values:
                to.enum_member(name=value.id_without_prefix, value=count)
                count += 1
                max_length = max(len(value.name), max_length)

        to.newline()
        to.write(f"constexpr uint16 TotalValueKeywords = {count};")
        to.write(f"constexpr size_t MaxValueKeywordLength = {max_length};")
        to.newline()

        to.write("/// @brief Whether @p id is a `-internal-` keyword, which only user agent style sheets may use.")
        with to.function_block(signature="KRYS_NODISCARD constexpr bool IsInternalKeyword(KeywordId id) noexcept"):
            with to.switch_block(expr="id"):
                internal = [value for value in self.values if value.name.startswith("-internal-")]
                with to.multi_case_block(cases=[value.id for value in internal]):
                    to.write("return true;")
                with to.default_case_block():
                    to.write("return false;")
        to.newline()

    def _generate_hpp_forward_declarations(self, *, to: Writer):
        to.write_block("""\
            KRYS_NODISCARD KeywordId FindValueKeyword(CSSOMStringView characters) noexcept;

            KRYS_NODISCARD CSSOMStringView ToString(KeywordId id) noexcept;
            
            /// @brief When serializing a CSS keyword, it should be converted to ASCII lowercase.
            /// @see https://drafts.csswg.org/cssom/#serialize-a-css-component-value
            KRYS_NODISCARD CSSOMStringView ToLower(KeywordId id) noexcept;
            """)

    def _generate_hpp_constant_aliases(self, *, to: Writer):
        with to.namespace(namespace="keywords"):
            for value in self.values:
                to.write(f"using {value.id_without_prefix} = Keyword<{value.id}>;")
            to.newline()

    def generate_keyword_id_gperf(self):
        with open("KeywordId.gperf", "w") as output_file:
            writer = Writer(output_file)

            self._generate_gperf_prelude(to=writer)
            self._generate_gperf_definition(to=writer)
            self._generate_name_string_tables(to=writer)
            self._generate_lookup_functions(to=writer)
            writer.write("}")

    def _generate_gperf_prelude(self, *, to: Writer):
        with to.block(block_start="%{", block_end="%}", indent=False):
            to.cpp_prelude(
                for_header="Krystal.Web/CSS/Values/Keywords/KeywordId.hpp",
                generator_name=GENERATOR_NAME,
                headers=[
                    "Krystal.Core/Containers/SmallList.hpp",
                    "Krystal.Core/Strings/String.hpp",
                ],
            )

            to.write_block("""\
                // Older versions of gperf like to use the `register` keyword.
                #define register""")

            to.write("namespace krys::web::css")
            to.write("{")
            # gperf's own code isn't ours to lint; NOLINTEND follows the keywords.
            to.write("// NOLINTBEGIN")

    def _generate_gperf_definition(self, *, to: Writer):
        to.newline()
        to.write_block("""\
            %struct-type
            struct ValueHashTableEntry
            {
                const char* name;
                uint16 id;
            };
            %language=C++
            %readonly-tables
            %7bit
            %compare-strncmp
            %define class-name ValueKeywordsHash
            %enum""")

        to.newline()

        to.write("%%")
        for value in self.values:
            to.write(f"{value.name_lowercase}, static_cast<uint16>({value.id})")
        to.write("%%")
        to.write("// NOLINTEND")

    def _generate_name_string_tables(self, *, to: Writer):
        to.write(f"constexpr CSSOMStringView KeywordNamesList[TotalValueKeywords] = {{")
        with to.indent():
            to.write(f'u8"",')
            for value in self.values:
                to.write(f'u8"{value.name}",')
        to.write("};")

        to.write(f"constexpr CSSOMStringView KeywordNamesListLowercase[TotalValueKeywords] = {{")
        with to.indent():
            to.write(f'u8"",')
            for value in self.values:
                to.write(f'u8"{value.name_lowercase}",')
        to.write("};")

    def _generate_lookup_functions(self, *, to: Writer):
        to.write(textwrap.dedent("""
            KeywordId FindValueKeyword(CSSOMStringView characters) noexcept
            {
                auto* value = ValueKeywordsHash::in_word_set(reinterpret_cast<const char*>(characters.data()), characters.size());
                return value ? static_cast<KeywordId>(value->id) : KeywordId::Invalid;
            }

            CSSOMStringView ToString(KeywordId id) noexcept
            {
                if (static_cast<uint16>(id) >= TotalValueKeywords)
                {
                    return {};
                }

                return KeywordNamesList[static_cast<uint16>(id)];
            }

            CSSOMStringView ToLower(KeywordId id) noexcept
            {
                if (static_cast<uint16>(id) >= TotalValueKeywords)
                {
                    return {};
                }

                return KeywordNamesListLowercase[static_cast<uint16>(id)];
            }"""))
