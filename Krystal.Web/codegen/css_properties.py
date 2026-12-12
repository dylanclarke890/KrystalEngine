#
# Copyright (C) 2022-2023 Apple Inc. All rights reserved.
# Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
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

from builtins import *  # pyright: ignore[reportWildcardImportFromLibrary]
import argparse
import collections
from collections.abc import Callable, Iterable
import enum
import functools
import itertools
import json
import os
import re
from typing import Any, NamedTuple
from utils import Writer, run_gperf

GENERATOR_NAME = "codegen/css_properties.py"


def generate(args: argparse.Namespace):
    with open(args.properties, "r", encoding="utf-8-sig") as properties_file:
        properties_json = json.load(properties_file)

    parsing_context = ParsingContext(properties_json, verbose=args.verbose)

    parsing_context.parse_properties_and_descriptors()
    assert parsing_context.parsed_properties_and_descriptors is not None

    if args.verbose:
        for set in parsing_context.parsed_properties_and_descriptors.all_sets:
            print(f"{len(set.all)} {set.name} {set.noun} active for code generation")
        print(
            f"{len(parsing_context.parsed_properties_and_descriptors.style_properties.all)} properties active for code generation"
        )

    generation_context = GenerationContext(
        parsing_context.parsed_properties_and_descriptors,
        verbose=args.verbose,
        gperf_executable=args.gperf_executable,
        output_hpp_dir=args.output_headers_dir,
        output_cpp_dir=args.output_sources_dir,
    )

    [
        generator(generation_context).generate()
        for generator in [
            GenerateInitialValues,
            GeneratePropertyId,
            GeneratePropertyParsing,
            GenerateDescriptors,
            GeneratePropertyShorthandFunctions,
            GenerateStyleBuilderLonghandTraits,
            GenerateStyleChangedAnimatablePropertiesGenerated,
            GenerateComputedStyleStorage,
            GenerateStyleComputedStyleProperties,
            GenerateStyleExtractorGenerated,
            GenerateStyleInterpolationWrapperMap,
        ]
    ]


# region Schema


class Schema:
    """A collection of entries that define the expected structure and types of a dictionary."""

    class Entry:
        def __init__(
            self,
            key,
            *,
            allowed_types,
            default_value=None,
            required=False,
            convert_to=None,
        ):
            if default_value and required:
                raise Exception(
                    f"Invalid Schema.Entry for '{key}'. Cannot specify both 'default_value' and 'required'."
                )

            self.key = key
            self.allowed_types = allowed_types
            self.default_value = default_value
            self.required = required
            self.convert_to = convert_to

    def __init__(self, *entries):
        self.entries = {}

        # Give the schema an implement entry called `comment`, allowing each group to have a top level comment.
        self.entries["comment"] = Schema.Entry("comment", allowed_types=[str])

        # For each entry, add it to the entries dictionary along with a support entry with key `*-comment` to
        # support all fields having an implicit `*-comment` field to go along with it.
        for entry in entries:
            self.entries[entry.key] = entry
            self.entries[entry.key + "-comment"] = Schema.Entry(entry.key + "-comment", allowed_types=[str])

    def __add__(self, other: Schema):
        return Schema(*list({**self.entries, **other.entries}.values()))

    def _validate_keys(self, key_path: str, dictionary: dict, *, label: str):
        invalid_keys = list(filter(lambda key: key not in self.entries.keys(), dictionary.keys()))
        if len(invalid_keys) == 1:
            raise Exception(f"Invalid key for '{label} - {key_path}': {invalid_keys[0]}")
        if len(invalid_keys) > 1:
            raise Exception(f"Invalid keys for '{label} - {key_path}': {invalid_keys}")

    def _validate_types(self, key_path: str, dictionary: dict, *, label: str):
        for key, value in dictionary.items():
            if type(value) not in self.entries[key].allowed_types:
                raise Exception(
                    f"Invalid type '{type(value)}' for key '{key}' in '{label} - {key_path}'. Expected type in set '{self.entries[key].allowed_types}'."
                )

    def _validate_requirements(self, key_path: str, dictionary: dict, *, label: str):
        for key, entry in self.entries.items():
            if entry.required and key not in dictionary:
                raise Exception(f"Required key '{key}' not found in '{label} - {key_path}'.")

    def _apply_conversions(self, parsing_context: ParsingContext, key_path: str, dictionary: dict):
        for key, entry in self.entries.items():
            if entry.convert_to and key in dictionary:
                dictionary[key] = entry.convert_to.from_json(parsing_context, key_path, dictionary[key])

    def validate_dictionary(
        self,
        parsing_context: ParsingContext,
        key_path: str,
        dictionary: dict,
        *,
        label: str,
    ):
        self._validate_keys(key_path, dictionary, label=label)
        self._validate_types(key_path, dictionary, label=label)
        self._validate_requirements(key_path, dictionary, label=label)
        self._apply_conversions(parsing_context, key_path, dictionary)

    def set_attributes_from_dictionary(self, dictionary: dict, *, instance: object):
        for entry in self.entries.values():
            setattr(
                instance,
                entry.key.replace("-", "_"),
                dictionary.get(entry.key, entry.default_value),
            )


class Specification:
    """Represents the specification information for a CSS style property or descriptor."""

    schema = Schema(
        Schema.Entry("module", allowed_types=[str], required=True),
        Schema.Entry("url", allowed_types=[str], required=True),
    )

    module: str
    url: str
    comment: str | None

    def __init__(self, **dictionary):
        Specification.schema.set_attributes_from_dictionary(dictionary, instance=self)

    def __str__(self):
        return f"Specification {vars(self)}"

    def __repr__(self):
        return self.__str__()

    @staticmethod
    def from_json(parsing_context: ParsingContext, key_path: str, json_value: dict):
        assert type(json_value) is dict
        Specification.schema.validate_dictionary(
            parsing_context,
            f"{key_path}.specification",
            json_value,
            label=f"Specification",
        )
        return Specification(**json_value)


class Value:
    """Represents a keyword value for a CSS style property or descriptor."""

    schema = Schema(
        Schema.Entry("value", allowed_types=[str], required=True),
        Schema.Entry("status", allowed_types=[str]),
        Schema.Entry("url", allowed_types=[str]),
    )

    value: str
    status: str | None
    url: str | None
    comment: str | None

    def __init__(self, **dictionary):
        Value.schema.set_attributes_from_dictionary(dictionary, instance=self)
        self.value_keyword_name = ValueKeywordName(self.value)

    def __str__(self):
        return f"Value {vars(self)}"

    def __repr__(self):
        return self.__str__()

    def __eq__(self, other: object):
        if not isinstance(other, Value):
            return NotImplemented
        return self.value == other.value

    def __lt__(self, other: Value):
        return self.value < other.value

    @staticmethod
    def from_json(parsing_context: ParsingContext, key_path: str, json_value: str | dict):
        if type(json_value) is str:
            return Value.from_json(parsing_context, key_path, {"value": json_value})

        assert type(json_value) is dict
        Value.schema.validate_dictionary(parsing_context, f"{key_path}.values", json_value, label=f"Value")

        if json_value.get("status") == "unimplemented":
            if parsing_context.verbose:
                print(
                    f"SKIPPED: value {json_value['value']} in {key_path} - 'status' designated as {json_value['status']}."
                )
            return None

        if json_value.get("status") != "internal":
            if json_value["value"].startswith("-internal-"):
                raise Exception(
                    f'Value "{json_value}" starts with "-internal-" but does not have "status": "internal" set.'
                )

        return Value(**json_value)

    @property
    def is_internal(self):
        return self.status == "internal"

    # Whether it depends on the parser's state, and not only on the property.
    @property
    def requires_state(self):
        return self.is_internal

    @property
    def id_without_prefix(self):
        return self.value_keyword_name.id_without_prefix

    @property
    def id_without_scope(self):
        return self.value_keyword_name.id_without_scope

    @property
    def id(self):
        return self.value_keyword_name.id

    @property
    def name_for_methods(self):
        return self.value_keyword_name.name_for_methods  # type: ignore

    @property
    def name(self):
        return self.value_keyword_name.name


class LogicalPropertyGroup:
    schema = Schema(
        Schema.Entry("name", allowed_types=[str], required=True),
        Schema.Entry("resolver", allowed_types=[str], required=True),
    )

    name: str
    resolver: str

    logical_property_group_resolvers = {
        "logical": {
            # Order matches LogicalBoxAxis enum in Krystal.Web/Css/Properties/Enums/BoxSides.hpp.
            "axis": ["inline", "block"],
            # Order matches LogicalBoxSide enum in Krystal.Web/Css/Properties/Enums/BoxSides.hpp.
            "side": ["block-start", "inline-end", "block-end", "inline-start"],
            # Order matches LogicalBoxCorner enum in Krystal.Web/Css/Properties/Enums/BoxSides.hpp.
            "corner": ["start-start", "start-end", "end-start", "end-end"],
        },
        "physical": {
            # Order matches BoxAxis enum in Krystal.Web/Css/Properties/Enums/BoxSides.hpp.
            "axis": ["horizontal", "vertical"],
            # Order matches BoxSide enum in Krystal.Web/Css/Properties/Enums/BoxSides.hpp.
            "side": ["top", "right", "bottom", "left"],
            # Order matches BoxCorner enum in Krystal.Web/Css/Properties/Enums/BoxSides.hpp.
            "corner": ["top-left", "top-right", "bottom-left", "bottom-right"],
        },
    }

    def __init__(self, **dictionary):
        LogicalPropertyGroup.schema.set_attributes_from_dictionary(dictionary, instance=self)
        self._update_kind_and_logic()

    def __str__(self):
        return f"LogicalPropertyGroup {vars(self)}"

    def __repr__(self):
        return self.__str__()

    def _update_kind_and_logic(self):
        for (
            current_logic,
            current_resolvers_for_logic,
        ) in LogicalPropertyGroup.logical_property_group_resolvers.items():
            for current_kind, resolver_list in current_resolvers_for_logic.items():
                for current_resolver in resolver_list:
                    if current_resolver == self.resolver:
                        self.kind = current_kind
                        self.logic = current_logic
                        return
        raise Exception(f'Unrecognized resolver "{self.resolver}"')

    @staticmethod
    def from_json(parsing_context: ParsingContext, key_path: str, json_value: dict):
        assert type(json_value) is dict
        LogicalPropertyGroup.schema.validate_dictionary(
            parsing_context,
            f"{key_path}.logical-property-group",
            json_value,
            label=f"LogicalPropertyGroup",
        )
        return LogicalPropertyGroup(**json_value)


class Longhand:
    schema = Schema(
        Schema.Entry("value", allowed_types=[str], required=True),
    )

    value: str

    def __init__(self, **dictionary):
        Longhand.schema.set_attributes_from_dictionary(dictionary, instance=self)

    def __str__(self):
        return f"Longhand {vars(self)}"

    def __repr__(self):
        return self.__str__()

    @staticmethod
    def from_json(parsing_context: ParsingContext, key_path: str, json_value: str):
        if type(json_value) is not str:
            raise Exception(f"{key_path}.longhands must list longhand names.")
        return Longhand(value=json_value)


class StylePropertyCodeGenProperties:
    schema = Schema(
        Schema.Entry("longhands", allowed_types=[list]),
        Schema.Entry("separator", allowed_types=[str]),
        Schema.Entry("parser-shorthand", allowed_types=[str]),
        Schema.Entry("logical-property-group", allowed_types=[dict]),
        Schema.Entry("internal-only", allowed_types=[bool], default_value=False),
        # Whether the `all` shorthand resets it: every CSS property but direction and unicode-bidi, and none of the
        # internal properties that hold what markup sets (https://drafts.csswg.org/css-cascade-5/#all-shorthand).
        Schema.Entry("affected-by-all", allowed_types=[bool], default_value=True),
        Schema.Entry("color-property", allowed_types=[bool], default_value=False),
        Schema.Entry("disables-native-appearance", allowed_types=[bool], default_value=False),
        Schema.Entry("font-property", allowed_types=[bool], default_value=False),
        Schema.Entry("fast-path-inherited", allowed_types=[bool], default_value=False),
        Schema.Entry("parser-function", allowed_types=[str]),
        Schema.Entry(
            "parser-function-allows-number-or-integer-input",
            allowed_types=[bool],
            default_value=False,
        ),
        Schema.Entry("parser-exported", allowed_types=[bool], default_value=False),
        Schema.Entry("shorthand-pattern", allowed_types=[str]),
        Schema.Entry("shorthand-parser-pattern", allowed_types=[str]),
        Schema.Entry("shorthand-style-extractor-pattern", allowed_types=[str]),
        Schema.Entry("top-priority", allowed_types=[bool], default_value=False),
        Schema.Entry("top-priority-reason", allowed_types=[str]),
        Schema.Entry("high-priority", allowed_types=[bool], default_value=False),
        Schema.Entry("medium-priority", allowed_types=[bool], default_value=False),
        Schema.Entry("sink-priority", allowed_types=[bool], default_value=False),
        Schema.Entry("skip-parser", allowed_types=[bool], default_value=False),
        Schema.Entry("skip-computed-style-getter", allowed_types=[bool], default_value=False),
        Schema.Entry("skip-computed-style-initial", allowed_types=[bool], default_value=False),
        Schema.Entry("skip-computed-style-setter", allowed_types=[bool], default_value=False),
        Schema.Entry("skip-style-builder", allowed_types=[bool], default_value=False),
        Schema.Entry("skip-style-extractor", allowed_types=[bool], default_value=False),
        Schema.Entry("accepts-quirky-color", allowed_types=[bool], default_value=False),
        Schema.Entry("accepts-quirky-length", allowed_types=[bool], default_value=False),
        Schema.Entry("coordinated-value-list-property-item-type", allowed_types=[str]),
        Schema.Entry("coordinated-value-list-property", allowed_types=[bool], default_value=False),
        Schema.Entry("animation-wrapper", allowed_types=[str]),
        Schema.Entry("animation-wrapper-acceleration", allowed_types=[str]),
        Schema.Entry("animation-wrapper-requires-getter", allowed_types=[str]),
        Schema.Entry(
            "animation-wrapper-requires-non-additive-or-cumulative-interpolation",
            allowed_types=[bool],
            default_value=False,
        ),
        Schema.Entry(
            "animation-wrapper-requires-non-normalized-discrete-interpolation",
            allowed_types=[bool],
            default_value=False,
        ),
        Schema.Entry("animation-wrapper-requires-override-parameters", allowed_types=[list]),
        Schema.Entry("animation-wrapper-requires-setter", allowed_types=[str]),
        Schema.Entry("font-description-name-for-methods", allowed_types=[str]),
        Schema.Entry("font-description-setter", allowed_types=[str]),
        Schema.Entry(
            "computed-style-changed-for-animation-custom",
            allowed_types=[bool],
            default_value=False,
        ),
        Schema.Entry("computed-style-getter", allowed_types=[str]),
        Schema.Entry("computed-style-getter-constexpr", allowed_types=[bool], default_value=False),
        Schema.Entry("computed-style-getter-custom", allowed_types=[bool], default_value=False),
        Schema.Entry("computed-style-getter-exported", allowed_types=[bool], default_value=False),
        Schema.Entry("computed-style-getter-inline", allowed_types=[bool], default_value=True),
        Schema.Entry(
            "computed-style-has-explicitly-set-storage-container",
            allowed_types=[str],
            default_value="data",
        ),
        Schema.Entry("computed-style-has-explicitly-set-storage-name", allowed_types=[str]),
        Schema.Entry("computed-style-has-explicitly-set-storage-path", allowed_types=[list]),
        Schema.Entry("computed-style-initial", allowed_types=[str]),
        Schema.Entry("computed-style-initial-constexpr", allowed_types=[bool], default_value=False),
        Schema.Entry("computed-style-initial-custom", allowed_types=[bool], default_value=False),
        Schema.Entry("computed-style-name-for-methods", allowed_types=[str]),
        Schema.Entry("computed-style-setter", allowed_types=[str]),
        Schema.Entry("computed-style-setter-custom", allowed_types=[bool], default_value=False),
        Schema.Entry(
            "computed-style-setter-returns-if-changed",
            allowed_types=[bool],
            default_value=False,
        ),
        Schema.Entry("computed-style-storage-container", allowed_types=[str], default_value="data"),
        Schema.Entry("computed-style-storage-kind", allowed_types=[str]),
        Schema.Entry("computed-style-storage-name", allowed_types=[str]),
        Schema.Entry("computed-style-storage-path", allowed_types=[list]),
        Schema.Entry("computed-style-type", allowed_types=[str]),
        Schema.Entry("specified-type", allowed_types=[str]),
        Schema.Entry("style-builder-custom", allowed_types=[str]),
        Schema.Entry("style-extractor-custom", allowed_types=[bool], default_value=False),
    )

    longhands: list[Longhand] | list[StyleProperty] | None
    separator: str | None
    parser_shorthand: str | None
    logical_property_group: LogicalPropertyGroup | None

    internal_only: bool
    affected_by_all: bool
    color_property: bool
    disables_native_appearance: bool
    font_property: bool
    fast_path_inherited: bool

    parser_function: str | None
    parser_function_allows_number_or_integer_input: bool
    parser_exported: bool

    shorthand_pattern: str | None
    shorthand_parser_pattern: str | None
    shorthand_style_extractor_pattern: str | None

    top_priority: bool
    top_priority_reason: str | None
    high_priority: bool
    medium_priority: bool
    sink_priority: bool

    skip_parser: bool
    skip_computed_style_getter: bool
    skip_computed_style_initial: bool
    skip_computed_style_setter: bool
    skip_style_builder: bool
    skip_style_extractor: bool

    accepts_quirky_color: bool
    accepts_quirky_length: bool

    coordinated_value_list_property_item_type: str | None
    coordinated_value_list_property: bool

    animations_wrapper: str | None
    animation_wrapper_acceleration: str | None
    animation_wrapper_requires_getter: str | None
    animation_wrapper_requires_non_additive_or_cumulative_interpolation: bool
    animation_wrapper_requires_non_normalized_discrete_interpolation: bool
    animation_wrapper_requires_override_parameters: list[str]
    animation_wrapper_requires_setter: str | None

    font_description_name_for_methods: str | None
    font_description_setter: str | None

    computed_style_changed_for_animation_custom: bool
    computed_style_getter: str | None
    computed_style_getter_constexpr: bool
    computed_style_getter_custom: bool
    computed_style_getter_exported: bool
    computed_style_getter_inline: bool
    computed_style_has_explicitly_set_storage_container: str
    computed_style_has_explicitly_set_storage_name: str | None
    computed_style_has_explicitly_set_storage_path: list | None
    computed_style_initial: str | None
    computed_style_initial_constexpr: bool
    computed_style_initial_custom: bool
    computed_style_name_for_methods: str | None
    computed_style_setter: str | None
    computed_style_setter_custom: bool
    computed_style_setter_returns_if_changed: bool
    computed_style_storage_container: str
    computed_style_storage_kind: str | None
    computed_style_storage_name: str | None
    computed_style_storage_path: list | None
    computed_style_type: str | None
    # The specified type of a property that only takes keywords: an enum of them, or a variant.
    specified_type: str | None

    style_builder_custom: str | None
    style_extractor_custom: bool

    def __init__(self, property_name: PropertyName, **dictionary):
        StylePropertyCodeGenProperties.schema.set_attributes_from_dictionary(dictionary, instance=self)
        self.property_name = property_name

    def __str__(self):
        return f"StylePropertyCodeGenProperties {vars(self)}"

    def __repr__(self):
        return self.__str__()

    @staticmethod
    def _complete_name_family(json_value: dict, family_name: str, property_name: PropertyName):
        if f"{family_name}-name-for-methods" not in json_value:
            json_value[f"{family_name}-name-for-methods"] = property_name.name_for_methods
            if family_name in ("computed-style", "font-description"):
                # Non-standard and internal properties keep their `-webkit-` or `-internal-` prefix but not in
                # their accessor names.
                json_value[f"{family_name}-name-for-methods"] = (
                    property_name.name_for_methods.replace("Webkit", "").removeprefix("Internal")
                )

        if family_name == "computed-style":
            StylePropertyCodeGenProperties._complete_computed_style_name_family(json_value)
            return

        if f"{family_name}-setter" not in json_value:
            json_value[f"{family_name}-setter"] = "set" + json_value[f"{family_name}-name-for-methods"]

    @staticmethod
    def _complete_computed_style_name_family(json_value: dict):
        # The render style accessors are PascalCase (`Width()`, `SetWidth()`, `InitialWidth()`), and the storage is
        # named after the getter.
        name = json_value["computed-style-name-for-methods"]

        if "computed-style-getter" not in json_value:
            json_value["computed-style-getter"] = name

        if "computed-style-storage-name" not in json_value:
            json_value["computed-style-storage-name"] = json_value["computed-style-getter"]

        if "computed-style-setter" not in json_value:
            json_value["computed-style-setter"] = "Set" + name

        if "computed-style-initial" not in json_value:
            json_value["computed-style-initial"] = "Initial" + name

    @staticmethod
    def from_json(parsing_context: ParsingContext, key_path: str, name: str, json_value: dict):
        assert type(json_value) is dict
        StylePropertyCodeGenProperties.schema.validate_dictionary(
            parsing_context,
            f"{key_path}.codegen-properties",
            json_value,
            label=f"StylePropertyCodeGenProperties",
        )

        property_name = PropertyName(name)

        if "longhands" in json_value:
            json_value["longhands"] = list(
                compact_map(
                    lambda value: Longhand.from_json(parsing_context, f"{key_path}.codegen-properties", value),
                    json_value["longhands"],
                )
            )
            if not json_value["longhands"]:
                del json_value["longhands"]
            elif "parser-shorthand" not in json_value:
                json_value["parser-shorthand"] = f"{property_name.id_without_prefix}Shorthand"

        if "logical-property-group" in json_value:
            if "longhands" in json_value:
                raise Exception(f"{key_path} is a shorthand, but belongs to a logical property group.")
            json_value["logical-property-group"] = LogicalPropertyGroup.from_json(
                parsing_context,
                f"{key_path}.codegen-properties",
                json_value["logical-property-group"],
            )

        if "parser-function" in json_value:
            for entry_name in ["skip-parser"]:
                if entry_name in json_value:
                    raise Exception(f"{key_path} can't have both 'parser-function' and '{entry_name}'.")

        if "specified-type" in json_value:
            for entry_name in ["parser-function", "longhands", "skip-parser"]:
                if entry_name in json_value:
                    raise Exception(f"{key_path} can't have both 'specified-type' and '{entry_name}'.")

        if "shorthand-pattern" in json_value:
            if "shorthand-parser-pattern" in json_value:
                raise Exception(f"{key_path} can't specify both 'shorthand-pattern' and 'shorthand-parser-pattern'.")
            if "shorthand-style-extractor-pattern" in json_value:
                raise Exception(
                    f"{key_path} can't specify both 'shorthand-pattern' and 'shorthand-style-extractor-pattern'."
                )
            json_value["shorthand-parser-pattern"] = json_value["shorthand-pattern"]
            json_value["shorthand-style-extractor-pattern"] = json_value["shorthand-pattern"]

        if "top-priority" in json_value:
            if "top-priority-reason" not in json_value:
                raise Exception(f"{key_path} has top priority, but no reason justifying it.")
            if "longhands" in json_value:
                raise Exception(f"{key_path} is a shorthand, but has top priority.")
            if "high-priority" in json_value:
                raise Exception(f"{key_path} can't have conflicting top/high priority.")
            if "medium-priority" in json_value:
                raise Exception(f"{key_path} can't have conflicting top/medium priority.")

        if "high-priority" in json_value:
            if "medium-priority" in json_value:
                raise Exception(f"{key_path} can't have conflicting high/medium priority.")
            if "longhands" in json_value:
                raise Exception(f"{key_path} is a shorthand, but has high priority.")

        if "medium-priority" in json_value:
            if "longhands" in json_value:
                raise Exception(f"{key_path} is a shorthand, but has medium priority.")

        if "sink-priority" in json_value:
            if "longhands" in json_value:
                raise Exception(f"{key_path} is a shorthand, but has sink priority.")

        StylePropertyCodeGenProperties._complete_name_family(json_value, "computed-style", property_name)

        if "font-property" in json_value:
            StylePropertyCodeGenProperties._complete_name_family(json_value, "font-description", property_name)

        if "animation-wrapper-acceleration" in json_value:
            if json_value["animation-wrapper-acceleration"] != "always":
                raise Exception(f"{key_path} must be 'always'.")

        if "computed-style-storage-kind" in json_value:
            valid_kinds = ["reference", "value", "enum", "raw"]
            if json_value["computed-style-storage-kind"] not in valid_kinds:
                raise Exception(f"{key_path} must be one of {valid_kinds}.")

            # Default the `computed-style-initial` function to constexpr if the values is an 'enum' or 'raw'.
            if "computed-style-initial-constexpr" not in json_value:
                if json_value["computed-style-storage-kind"] in ["enum", "raw"]:
                    json_value["computed-style-initial-constexpr"] = True

        if "computed-style-storage-container" in json_value:
            valid_containers = ["data", "struct", "physical-group", "wrapped-physical-group", "opaque"]
            if json_value["computed-style-storage-container"] not in valid_containers:
                raise Exception(f"{key_path} must be one of {valid_containers}.")

            if json_value["computed-style-storage-container"] == "opaque":
                json_value["computed-style-getter-custom"] = True
                json_value["computed-style-setter-custom"] = True

        if "computed-style-has-explicitly-set-storage-container" in json_value:
            valid_containers = ["data", "struct", "physical-group", "wrapped-physical-group", "opaque"]
            if json_value["computed-style-has-explicitly-set-storage-container"] not in valid_containers:
                raise Exception(f"{key_path} must be one of {valid_containers}.")

        if "computed-style-has-explicitly-set-storage-name" not in json_value:
            json_value["computed-style-has-explicitly-set-storage-name"] = (
                f"HasExplicitlySet{json_value['computed-style-name-for-methods']}"
            )

        if "style-builder-custom" not in json_value:
            json_value["style-builder-custom"] = ""
        elif json_value["style-builder-custom"] == "All":
            json_value["style-builder-custom"] = "Initial|Inherit|Value"
        json_value["style-builder-custom"] = frozenset(json_value["style-builder-custom"].split("|"))

        return StylePropertyCodeGenProperties(property_name, **json_value)

    @property
    def is_logical(self):
        if not self.logical_property_group:
            return False

        resolver = self.logical_property_group.resolver
        for logical_resolvers in LogicalPropertyGroup.logical_property_group_resolvers["logical"].values():
            for logical_resolver in logical_resolvers:
                if resolver == logical_resolver:
                    return True

        return False


class StyleProperty:
    schema = Schema(
        Schema.Entry("initial", allowed_types=[str]),
        Schema.Entry("inherited", allowed_types=[bool], default_value=False),
        Schema.Entry("animation-type", allowed_types=[str]),
        Schema.Entry("values", allowed_types=[list]),
        Schema.Entry("codegen-properties", allowed_types=[dict]),
        Schema.Entry("specification", allowed_types=[dict], convert_to=Specification),
    )

    initial: InitialValue | None
    inherited: bool
    animation_type: str | None
    values: list[Value] | None
    internal_only: bool
    codegen_properties: StylePropertyCodeGenProperties
    specification: Specification | None

    def __init__(self, **dictionary):
        StyleProperty.schema.set_attributes_from_dictionary(dictionary, instance=self)
        self.property_name = self.codegen_properties.property_name

    def __str__(self):
        return self.name

    def __repr__(self):
        return self.__str__()

    @staticmethod
    def from_json(parsing_context: ParsingContext, key_path: str, name: str, json_value: dict):
        assert type(json_value) is dict
        StyleProperty.schema.validate_dictionary(parsing_context, f"{key_path}.{name}", json_value, label=f"Property")

        codegen_properties = StylePropertyCodeGenProperties.from_json(
            parsing_context,
            f"{key_path}.{name}",
            name,
            json_value.get("codegen-properties", {}),
        )
        json_value["codegen-properties"] = codegen_properties

        if "animation-type" in json_value:
            VALID_ANIMATION_TYPES = [
                "discrete",
                "by computed value",
                "repeatable list",
                "see prose",
                "not animatable",
                "not animatable (needs triage)",
                "not animatable (legacy)",
                "not animatable (internal)",
            ]
            if json_value["animation-type"] not in VALID_ANIMATION_TYPES:
                raise Exception(
                    f"'{name}' specified invalid animation type '{json_value['animation-type']}'. Must specify an animation type from {VALID_ANIMATION_TYPES}."
                )
        else:
            if not (codegen_properties.is_logical or codegen_properties.longhands):
                raise Exception(f"'{name}' must specify an 'animation-type'.")

        if "initial" in json_value:
            json_value["initial"] = InitialValue(json_value["initial"])
        else:
            if not (
                codegen_properties.is_logical
                or codegen_properties.longhands
                or codegen_properties.skip_style_builder
            ):
                raise Exception(f"'{name}' must specify 'initial'.")

        if "values" in json_value:
            if not (
                codegen_properties.specified_type
                or codegen_properties.skip_parser
                or codegen_properties.parser_function
                or codegen_properties.longhands
            ):
                raise Exception(
                    f"'{name}' must specify a 'specified-type', 'skip-parser', 'parser-function' or 'longhands' when specifying a 'values' array."
                )

            json_value["values"] = list(
                filter(
                    lambda value: value is not None,
                    map(
                        lambda value: Value.from_json(parsing_context, f"{key_path}.{name}", value),
                        json_value["values"],
                    ),
                )
            )

        if codegen_properties.specified_type and not json_value.get("values"):
            raise Exception(f"'{name}' has a 'specified-type', so it needs the keywords it takes in a 'values' array.")

        return StyleProperty(**json_value)

    def _perform_fixups_for_longhands(self, all_properties: StyleProperties):
        # If 'longhands' was specified, replace the names with references to the Property objects.
        if self.codegen_properties.longhands:
            self.codegen_properties.longhands = [
                all_properties.all_by_name[longhand.value] for longhand in self.codegen_properties.longhands  # type: ignore
            ]

    def _perform_fixups_for_logical_property_groups(self, all_properties: StyleProperties):
        if self.codegen_properties.logical_property_group:
            group_name = self.codegen_properties.logical_property_group.name
            resolver = self.codegen_properties.logical_property_group.resolver
            kind = self.codegen_properties.logical_property_group.kind
            logic = self.codegen_properties.logical_property_group.logic

            all_properties.logical_property_groups.setdefault(group_name, {})

            existing_kind = all_properties.logical_property_groups[group_name].get("kind")
            if existing_kind and existing_kind != kind:
                raise Exception(
                    f'Logical property group "{group_name}" has resolvers of different kinds: {kind} and {existing_kind}.'
                )

            all_properties.logical_property_groups[group_name]["kind"] = kind

            existing_logic = all_properties.logical_property_groups[group_name].get(logic)
            if existing_logic:
                existing_property = existing_logic.get(resolver)
                if existing_property:
                    raise Exception(
                        f'Logical property group "{group_name}" has multiple "{resolver}" properties: {self.name} and {existing_property.name}.'
                    )
            all_properties.logical_property_groups[group_name].setdefault(logic, {})
            all_properties.logical_property_groups[group_name][logic][resolver] = self

    def perform_fixups(self, all_properties: StyleProperties):
        self._perform_fixups_for_longhands(all_properties)
        self._perform_fixups_for_logical_property_groups(all_properties)

    @property
    def id_without_prefix(self):
        return self.property_name.id_without_prefix

    @property
    def id_without_scope(self):
        return self.property_name.id_without_scope

    @property
    def id(self):
        return self.property_name.id

    # Used for parsing and consume methods. It is prefixed with a 'kind' for descriptors, and left un-prefixed for style properties.
    # Examples:
    #       style property 'column-width' would generate a consume method called `ConsumeColumnWidth`
    #       @font-face descriptor 'font-display' would generate a consume method called `ConsumeFontFaceFontDisplay`
    @property
    def name_for_parsing_methods(self):
        return self.id_without_prefix

    @property
    def name(self):
        return self.property_name.name

    @property
    def is_skipped_from_computed_style(self):
        if self.codegen_properties.internal_only:
            return True

        if self.codegen_properties.skip_style_extractor:
            return True

        if self.codegen_properties.skip_style_builder and not self.codegen_properties.is_logical:
            return True

        if self.codegen_properties.longhands is not None:
            for longhand in self.codegen_properties.longhands:
                assert type(longhand) is StyleProperty
                if not longhand.is_skipped_from_computed_style:
                    return True

        return False

    @property
    def is_animatable(self):
        NOT_ANIMATABLE_TYPES = [
            "not animatable",
            "not animatable (needs triage)",
            "not animatable (legacy)",
            "not animatable (internal)",
        ]
        return self.animation_type not in NOT_ANIMATABLE_TYPES

    # Specialized accessors for coordinated list value properties.

    @property
    def method_name_for_ensure_coordinated_value_list(self):
        if "animation-" in self.name:
            return "EnsureAnimations"
        if "transition-" in self.name:
            return "EnsureTransitions"
        if "background-" in self.name:
            return "EnsureBackgroundLayers"
        if "mask-" in self.name:
            return "EnsureMaskLayers"
        raise Exception(f"Unrecognized coordinated list value property name: '{self.name}")

    @property
    def method_name_for_get_coordinated_value_list(self):
        if "animation-" in self.name:
            return "Animations"
        if "transition-" in self.name:
            return "Transitions"
        if "background-" in self.name:
            return "BackgroundLayers"
        if "mask-" in self.name:
            return "MaskLayers"
        raise Exception(f"Unrecognized coordinated list value property name: '{self.name}")

    @property
    def type_name_for_coordinated_value_list(self):
        if "animation-" in self.name:
            return "css::computed::Animations"
        if "transition-" in self.name:
            return "css::computed::Transitions"
        if "background-" in self.name:
            return "css::computed::BackgroundLayers"
        if "mask-" in self.name:
            return "css::computed::MaskLayers"
        raise Exception(f"Unrecognized coordinated list value property name: '{self.name}")

    # Computes the return type of the getter.
    @property
    def getter_return_type(self):
        if self.codegen_properties.computed_style_storage_kind == "reference":
            return f"const {self.codegen_properties.computed_style_type} &"
        return f"{self.codegen_properties.computed_style_type}"

    # Computes the argument type of the setter. A setter takes its value over, so it takes it by value.
    @property
    def setter_argument_type(self):
        return f"{self.codegen_properties.computed_style_type}"

    # Computes the return type of the setter.
    @property
    def setter_return_type(self):
        if self.codegen_properties.computed_style_setter_returns_if_changed:
            return f"bool"
        return f"void"

    # Computes the return type of the initial.
    @property
    def initial_return_type(self):
        return f"{self.codegen_properties.computed_style_type}"

    # Computes the annotations, if any, of the getter's declaration.
    @property
    def getter_declaration_annotations(self):
        annotations = []
        if self.codegen_properties.computed_style_getter_constexpr:
            annotations += ["constexpr"]
        elif self.codegen_properties.computed_style_getter_inline:
            annotations += ["inline"]
        elif self.codegen_properties.computed_style_getter_exported:
            pass  # Exported functions need no annotation: Krystal.Web is a static library.
        return " ".join(annotations) + " " if annotations else ""

    # Computes the annotations, if any, of the getter's definition.
    @property
    def getter_definition_annotations(self):
        annotations = []
        if self.codegen_properties.computed_style_getter_constexpr:
            annotations += ["constexpr"]
        elif self.codegen_properties.computed_style_getter_inline:
            annotations += ["inline"]
        return " ".join(annotations) + " " if annotations else ""

    # Computes the annotations, if any, of the setter's declaration.
    @property
    def setter_declaration_annotations(self):
        return "inline "

    # Computes the annotations, if any, of the setter's definition.
    @property
    def setter_definition_annotations(self):
        return "inline "

    # Computes the annotations, if any, of the initial's declaration.
    @property
    def initial_declaration_annotations(self):
        return "constexpr " if self.codegen_properties.computed_style_initial_constexpr else "inline "

    # Computes the annotations, if any, of the initial's definition.
    @property
    def initial_definition_annotations(self):
        return "constexpr " if self.codegen_properties.computed_style_initial_constexpr else "inline "


class StyleProperties:
    properties: list[StyleProperty]
    properties_by_name: dict[str, StyleProperty]
    logical_property_groups: dict
    shorthand_by_longhand: dict[StyleProperty, StyleProperty]

    _all: list[StyleProperty] | None
    _all_computed: list[StyleProperty] | None

    def __init__(self, properties: list[StyleProperty]):
        self.properties = properties
        self.properties_by_name = {property.name: property for property in properties}
        self.logical_property_groups = {}
        self._all = None
        self._all_computed = None

        self._perform_fixups()

        self.shorthand_by_longhand = {}
        for shorthand in self.all_shorthands:
            assert shorthand.codegen_properties.longhands is not None
            for longhand in shorthand.codegen_properties.longhands:
                assert type(longhand) is StyleProperty
                self.shorthand_by_longhand[longhand] = shorthand

    def __str__(self):
        return "StyleProperties"

    def __repr__(self):
        return self.__str__()

    @property
    def id(self):
        return "StyleProperty"

    @property
    def name(self):
        return "style"

    @property
    def noun(self):
        return "property"

    @property
    def supports_shorthands(self):
        return True

    @staticmethod
    def from_json(parsing_context: ParsingContext, key_path: str, json_value: dict):
        return StyleProperties(
            list(
                compact_map(
                    lambda item: StyleProperty.from_json(parsing_context, key_path, item[0], item[1]),
                    json_value.items(),
                )
            )
        )

    # Updates any references to other properties that were by name (e.g. string) with a direct
    # reference to the property object.
    def _perform_fixups(self):
        for property in self.properties:
            property.perform_fixups(self)

    # Returns the set of all properties. Default decreasing priority and name sorting.
    @property
    def all(self):
        if not self._all:
            self._all = sorted(
                self.properties,
                key=functools.cmp_to_key(StyleProperties._sort_by_descending_priority_and_name),
            )
        return self._all

    # Returns the map of property names to properties.
    @property
    def all_by_name(self):
        return self.properties_by_name

    # Returns the set of all properties that are included in computed styles. Sorted lexically by name with prefixed properties last.
    @property
    def all_computed(self):
        if not self._all_computed:
            self._all_computed = sorted(
                [property for property in self.all if not property.is_skipped_from_computed_style],
                key=functools.cmp_to_key(StyleProperties._sort_with_prefixed_properties_last),
            )
        return self._all_computed

    # Returns a generator for the set of properties that have an associate longhand, the so-called shorthands. Default decreasing priority and name sorting.
    @property
    def all_shorthands(self):
        return (property for property in self.all if property.codegen_properties.longhands)

    # Returns a generator for the set of properties that do not have an associate longhand. Default decreasing priority and name sorting.
    @property
    def all_non_shorthands(self):
        return (property for property in self.all if not property.codegen_properties.longhands)

    # Returns a generator for the set of properties that are in a logical property group, either logical or physical. Sorted first by property group name, then logical/physical, and then property name.
    @property
    def all_in_logical_property_group(self):
        for group_name, property_group in sorted(self.logical_property_groups.items(), key=lambda x: x[0]):
            for kind in ["logical", "physical"]:
                for resolver, property in sorted(property_group[kind].items(), key=lambda x: x[1].name):
                    yield property

    # Default sorting algorithm for properties.
    @staticmethod
    def _sort_by_descending_priority_and_name(a, b):
        # Sort shorthands to the back
        a_is_shorthand = a.codegen_properties.longhands is not None
        b_is_shorthand = b.codegen_properties.longhands is not None
        if a_is_shorthand and not b_is_shorthand:
            return 1
        if not a_is_shorthand and b_is_shorthand:
            return -1

        # Sort longhands with top priority to the front
        a_is_top_priority = a.codegen_properties.top_priority
        b_is_top_priority = b.codegen_properties.top_priority
        if a_is_top_priority and not b_is_top_priority:
            return -1
        if not a_is_top_priority and b_is_top_priority:
            return 1

        # Sort longhands with high priority to the front
        a_is_high_priority = a.codegen_properties.high_priority
        b_is_high_priority = b.codegen_properties.high_priority
        if a_is_high_priority and not b_is_high_priority:
            return -1
        if not a_is_high_priority and b_is_high_priority:
            return 1

        # Sort longhands with medium priority to the front
        a_is_medium_priority = a.codegen_properties.medium_priority
        b_is_medium_priority = b.codegen_properties.medium_priority
        if a_is_medium_priority and not b_is_medium_priority:
            return -1
        if not a_is_medium_priority and b_is_medium_priority:
            return 1

        # Sort logical longhands in a logical property group to the back, before shorthands.
        a_is_in_logical_property_group_logical = (
            a.codegen_properties.logical_property_group
            and a.codegen_properties.logical_property_group.logic == "logical"
        )
        b_is_in_logical_property_group_logical = (
            b.codegen_properties.logical_property_group
            and b.codegen_properties.logical_property_group.logic == "logical"
        )
        if a_is_in_logical_property_group_logical and not b_is_in_logical_property_group_logical:
            return 1
        if not a_is_in_logical_property_group_logical and b_is_in_logical_property_group_logical:
            return -1

        # Sort physical longhands in a logical property group to the back, before shorthands.
        a_is_in_logical_property_group_physical = (
            a.codegen_properties.logical_property_group
            and a.codegen_properties.logical_property_group.logic == "physical"
        )
        b_is_in_logical_property_group_physical = (
            b.codegen_properties.logical_property_group
            and b.codegen_properties.logical_property_group.logic == "physical"
        )
        if a_is_in_logical_property_group_physical and not b_is_in_logical_property_group_physical:
            return 1
        if not a_is_in_logical_property_group_physical and b_is_in_logical_property_group_physical:
            return -1

        # Sort sunken names at the end of their priority bucket.
        a_is_sink_priority = a.codegen_properties.sink_priority
        b_is_sink_priority = b.codegen_properties.sink_priority
        if a_is_sink_priority and not b_is_sink_priority:
            return 1
        if not a_is_sink_priority and b_is_sink_priority:
            return -1

        return StyleProperties._sort_with_prefixed_properties_last(a, b)

    @staticmethod
    def _sort_with_prefixed_properties_last(a, b):
        # Sort prefixed names to the back.
        a_starts_with_prefix = a.name[0] == "-"
        b_starts_with_prefix = b.name[0] == "-"
        if a_starts_with_prefix and not b_starts_with_prefix:
            return 1
        if not a_starts_with_prefix and b_starts_with_prefix:
            return -1

        # Finally, sort by name.
        if a.name < b.name:
            return -1
        elif a.name > b.name:
            return 1
        return 0


class DescriptorCodeGenProperties:
    schema = Schema(
        Schema.Entry("parser-function", allowed_types=[str], required=True),
    )

    descriptor_name: PropertyName
    parser_function: str

    def __init__(self, descriptor_name: PropertyName, **dictionary):
        DescriptorCodeGenProperties.schema.set_attributes_from_dictionary(dictionary, instance=self)
        self.descriptor_name = descriptor_name

        # The code shared with style properties reads these, which no descriptor sets.
        self.longhands = None
        self.internal_only = False
        self.parser_function_allows_number_or_integer_input = False
        self.parser_exported = None
        self.skip_parser = False
        self.accepts_quirky_color = False
        self.accepts_quirky_length = False

        # By defining these to None, we can utilize the shared sorting method, StyleProperties._sort_by_descending_priority_and_name.
        self.top_priority = None
        self.high_priority = None
        self.medium_priority = None
        self.sink_priority = None
        self.logical_property_group = None

    def __str__(self):
        return f"DescriptorCodeGenProperties {vars(self)}"

    def __repr__(self):
        return self.__str__()

    @staticmethod
    def from_json(parsing_context: ParsingContext, key_path: str, name: str, json_value: dict):
        assert type(json_value) is dict
        DescriptorCodeGenProperties.schema.validate_dictionary(
            parsing_context,
            f"{key_path}.codegen-properties",
            json_value,
            label=f"DescriptorCodeGenProperties",
        )
        return DescriptorCodeGenProperties(PropertyName(name), **json_value)


class Descriptor:
    schema = Schema(
        Schema.Entry("values", allowed_types=[list]),
        Schema.Entry("codegen-properties", allowed_types=[dict]),
        Schema.Entry("specification", allowed_types=[dict], convert_to=Specification),
    )

    descriptor_set_name: str
    descriptor_name: PropertyName

    values: list[Value] | None
    codegen_properties: DescriptorCodeGenProperties
    specification: Specification | None

    def __init__(self, descriptor_set_name: str, **dictionary):
        Descriptor.schema.set_attributes_from_dictionary(dictionary, instance=self)
        self.descriptor_set_name = descriptor_set_name
        self.descriptor_name = self.codegen_properties.descriptor_name

    def __str__(self):
        return f"{self.descriptor_name} ({self.descriptor_set_name})"

    def __repr__(self):
        return self.__str__()

    @staticmethod
    def from_json(
        parsing_context: ParsingContext,
        key_path: str,
        name: str,
        json_value: dict,
        descriptor_set_name: str,
    ):
        assert type(json_value) is dict
        Descriptor.schema.validate_dictionary(parsing_context, f"{key_path}.{name}", json_value, label=f"Descriptor")

        codegen_properties = DescriptorCodeGenProperties.from_json(
            parsing_context,
            f"{key_path}.{name}",
            name,
            json_value.get("codegen-properties", {}),
        )
        json_value["codegen-properties"] = codegen_properties

        if "values" in json_value:
            json_value["values"] = list(
                filter(
                    lambda value: value is not None,
                    map(
                        lambda value: Value.from_json(parsing_context, f"{key_path}.{name}", value),
                        json_value["values"],
                    ),
                )
            )

        return Descriptor(descriptor_set_name, **json_value)

    # The name of its member in the struct of its at-rule's descriptors.
    @property
    def member_name(self):
        return self.descriptor_name.id_without_prefix

    @property
    def id_without_scope(self):
        return Name.convert_name_to_id(self.descriptor_set_name[1:]) + self.descriptor_name.id_without_prefix

    @property
    def id(self):
        return f"DescriptorId::{self.id_without_scope}"

    @property
    def name(self):
        return self.descriptor_name.name


# Provides access to each descriptor in a grouped set of descriptor (e.g. @font-face, @counter-styles, etc.) There is
# one of these per rule type, e.g. @font-face, @counter-styles, etc.
class DescriptorSet:
    name: str
    descriptors: list[Descriptor]
    descriptors_by_name: dict[str, Descriptor]

    _all: list[Descriptor] | None

    def __init__(self, name: str, descriptors: list[Descriptor]):
        self.name = name
        self.descriptors = descriptors
        self.descriptors_by_name = {descriptor.name: descriptor for descriptor in descriptors}

        self._all = None

    @staticmethod
    def from_json(parsing_context: ParsingContext, key_path: str, name: str, json_value: dict):
        return DescriptorSet(
            name,
            list(
                compact_map(
                    lambda item: Descriptor.from_json(parsing_context, f"{key_path}.{name}", item[0], item[1], name),
                    json_value.items(),
                )
            ),
        )

    @property
    def rule_type(self):
        return Name.convert_name_to_id(self.name[1:])

    # The struct of the at-rule's descriptors.
    @property
    def struct_name(self):
        return f"{self.rule_type}Descriptors"

    @property
    def noun(self):
        return "descriptor"

    @property
    def supports_shorthands(self):
        return False

    @property
    def all(self):
        if not self._all:
            self._all = sorted(
                self.descriptors,
                key=functools.cmp_to_key(StyleProperties._sort_by_descending_priority_and_name),
            )
        return self._all

    @property
    def all_by_name(self):
        return self.descriptors_by_name


# Provides access to each of the grouped sets of descriptor (e.g. @font-face, @counter-styles, etc. which are
# stored as DescriptorSet instances) via either the `descriptor_sets` list or by name as dynamic attributes.
#
# e.g. font_face_descriptor_set = descriptors.font_face
#
class Descriptors:
    descriptor_sets: list[DescriptorSet]

    def __init__(self, descriptor_sets: list[DescriptorSet]):
        self.descriptor_sets = descriptor_sets
        for descriptor_set in descriptor_sets:
            setattr(
                self,
                descriptor_set.name.replace("@", "at-").replace("-", "_"),
                descriptor_set,
            )

    def __str__(self):
        return f"Descriptors"

    def __repr__(self):
        return self.__str__()

    @staticmethod
    def from_json(parsing_context: ParsingContext, key_path: str, json_value: dict):
        return Descriptors(
            [
                DescriptorSet.from_json(parsing_context, key_path, name, descriptors)
                for (name, descriptors) in json_value.items()
            ]
        )

    # Returns a generator for the set of descriptors.
    @property
    def all(self):
        return itertools.chain.from_iterable(descriptor_set.all for descriptor_set in self.descriptor_sets)


class ComputedStyleStorageTreeNode:
    name: str
    kind: str
    children: dict[str, "ComputedStyleStorageTreeNode"]
    properties: list[StyleProperty]

    def __init__(self, name: str):
        self.name = name
        self.kind = "data"
        self.children = {}
        self.properties = []

    def __str__(self):
        return f"ComputedStyleStorageTreeNode {vars(self)}"

    def __repr__(self):
        return self.__str__()

    def __eq__(self, other):
        return self.name == other.name

    def __hash__(self):
        return hash(self.name)


class PropertiesAndDescriptors:
    style_properties: StyleProperties
    descriptors: Descriptors

    _computed_style_storage_model: ComputedStyleStorageTreeNode | None

    def __init__(self, style_properties: StyleProperties, descriptors: Descriptors):
        self.style_properties = style_properties
        self.descriptors = descriptors
        self._computed_style_storage_model = None

    def __str__(self):
        return "PropertiesAndDescriptors"

    def __repr__(self):
        return self.__str__()

    @staticmethod
    def from_json(
        parsing_context: ParsingContext,
        *,
        properties_json_value: dict,
        descriptors_json_value: dict,
    ):
        return PropertiesAndDescriptors(
            StyleProperties.from_json(parsing_context, "properties", properties_json_value),
            Descriptors.from_json(parsing_context, "descriptors", descriptors_json_value),
        )

    def _compute_computed_style_storage_model(self):
        root = ComputedStyleStorageTreeNode("ComputedStyle")

        for property in self.style_properties.all:
            if property.codegen_properties.is_logical:
                continue
            if property.codegen_properties.longhands:
                continue

            if not property.codegen_properties.computed_style_storage_path:
                raise Exception(f"Missing ComputedStyle storage path for property {property.id}.")

            tree_node = root
            for path_entry in property.codegen_properties.computed_style_storage_path:
                path_entry_node = ComputedStyleStorageTreeNode(path_entry)

                if path_entry_node.name not in tree_node.children:
                    tree_node.children.update({path_entry_node.name: path_entry_node})
                tree_node = tree_node.children[path_entry_node.name]

            if (
                tree_node.kind != "data"
                and tree_node.kind != property.codegen_properties.computed_style_storage_container
            ):
                raise Exception(
                    f"Storage container '{'/'.join(property.codegen_properties.computed_style_storage_path)}' has multiple container kinds specified: '{tree_node.kind}' and '{property.codegen_properties.computed_style_storage_container}'"
                )

            tree_node.kind = property.codegen_properties.computed_style_storage_container
            tree_node.properties.append(property)

        return root

    # Returns a list of all the property or descriptor sets (e.g. 'style', '@counter-style', '@font-face', etc.).
    @property
    def all_sets(self):
        return [self.style_properties] + self.descriptors.descriptor_sets

    # Returns a tree representing the storage structure underlying ComputedStyle.
    @property
    def computed_style_storage_model(self):
        if not self._computed_style_storage_model:
            self._computed_style_storage_model = self._compute_computed_style_storage_model()
        return self._computed_style_storage_model


# endregion

# region Names


class Name(object):
    special_case_name_to_id = {
        "url": "Url",
    }

    name: str
    id_without_prefix: str

    def __init__(self, name):
        self.name = name
        self.id_without_prefix = Name.convert_name_to_id(self.name)

    def __str__(self):
        return self.name

    def __repr__(self):
        return self.__str__()

    @staticmethod
    def convert_name_to_id(name: str):
        return Name.special_case_name_to_id.get(name) or re.sub(
            r"(^[^-])|-(.)", lambda m: (m[1] or m[2]).upper(), name
        ).replace(".", "_").replace("(", "").replace(")", "")


class PropertyName(Name):
    def __init__(self, name):
        super().__init__(name)

    def __str__(self):
        return self.name

    def __repr__(self):
        return self.__str__()

    @property
    def id_without_scope(self):
        return f"Property{self.id_without_prefix}"

    @property
    def id(self):
        return f"PropertyId::{self.id_without_prefix}"

    @property
    def name_for_methods(self):
        return self.id_without_prefix.replace("Krystal", "")


class ValueKeywordName(Name):
    special_case_name_to_enum = {
        "WindRule": {"Nonzero": "NonZero", "Evenodd": "EvenOdd"},
        "FlexWrap": {"Nowrap": "NoWrap"},
        "TextDirection": {"Ltr": "LTR", "Rtl": "RTL"},
    }

    def __init__(self, name):
        super().__init__(name)

    def __str__(self):
        return self.name

    def __repr__(self):
        return self.__str__()

    def from_json(self, json_value):
        assert type(json_value) is str
        return ValueKeywordName(json_value)

    @property
    def id_without_scope(self):
        return f"Value{self.id_without_prefix}"

    @property
    def id(self):
        return f"ValueId::{self.id_without_prefix}"

    def cpp_enum_literal(self, base: str):
        override_id = ValueKeywordName.special_case_name_to_enum.get(base.split("::")[-1], {}).get(self.id_without_prefix)
        if override_id:
            return f"{base}::{override_id}"
        return f"{base}::{self.id_without_prefix}"

    @property
    def cpp_literal(self):
        return f"css::keywords::{self.id_without_prefix} {{}}"

    @property
    def requires_using_namespace_css_literals(self):
        return False


# endregion

# region Values


class NumericLiteral(object):
    digits: str
    kind: NumericLiteral.Kind

    class Kind(enum.Enum):
        NUMBER = ""
        PERCENTAGE = "%"
        PX = "px"
        S = "s"
        MS = "ms"
        DEG = "deg"

        @staticmethod
        def from_suffix(suffix: str):
            for kind in NumericLiteral.Kind:
                if kind.value == suffix:
                    return kind
            raise Exception(f"Invalid numeric literal suffix: {suffix}")

    def __init__(self, string: str):
        match = re.fullmatch(r"(\d+)([a-z%]*)", string)
        if not match:
            raise Exception(f"Invalid numeric literal specified: {string}")

        digits, suffix = match.groups()
        self.digits = digits
        self.kind = NumericLiteral.Kind.from_suffix(suffix)

    def __str__(self):
        return f"NumericLiteral {self.digits}{self.kind.value}"

    def __repr__(self):
        return self.__str__()

    @property
    def cpp_unit_type(self):
        if self.kind == NumericLiteral.Kind.NUMBER:
            return f"UnitType::Number"
        elif self.kind == NumericLiteral.Kind.PERCENTAGE:
            return f"UnitType::Percentage"
        else:
            return f"UnitType::{self.kind.value}"

    @property
    def cpp_literal(self):
        if self.kind == NumericLiteral.Kind.NUMBER:
            return f"{self.digits}_css_number"
        elif self.kind == NumericLiteral.Kind.PERCENTAGE:
            return f"{self.digits}_css_percentage"
        else:
            return f"{self.digits}_css_{self.kind.value}"

    @property
    def requires_using_namespace_css_literals(self):
        return True


class SpecialLiteral(Name):
    def __init__(self, name):
        super().__init__(name)

    def __str__(self):
        return f"SpecialLiteral {self.name}"

    def __repr__(self):
        return self.__str__()

    @property
    def requires_using_namespace_css_literals(self):
        return False


class InitialValue(object):
    string: str
    list: list[ValueKeywordName | NumericLiteral | SpecialLiteral]

    @staticmethod
    def process(element):
        if re.fullmatch(r"[A-Za-z-]+", element):
            return ValueKeywordName(element)
        elif re.fullmatch(r"\d+[a-z%]*", element):
            return NumericLiteral(element)
        elif re.fullmatch(r"@[A-Za-z-]+", element):
            return SpecialLiteral(element)
        else:
            raise Exception(f"Unknown element '{element}' in initial value")

    def __init__(self, string: str):
        self.string = string
        self.list = [InitialValue.process(element) for element in re.split(r",?\s+", string)]

    def __str__(self):
        return f"InitialValue {vars(self)}"

    def __repr__(self):
        return self.__str__()

    def __eq__(self, other):
        return self.string == other.string

    def __hash__(self):
        return hash(self.string)

    @property
    def requires_using_namespace_css_literals(self):
        return any(element.requires_using_namespace_css_literals for element in self.list)


# endregion

# region Property Consumers

# Each CSS property has a corresponding `PropertyConsumer` which defines how that property's
# parsing works, if the parsing function for the property should be exported in the header for
# use in other areas of WebCore, and what fast paths it exposes. The current set of kinds of
# `PropertyConsumer` are:
#
#   - `SkipPropertyConsumer`:
#        Used when the property is not eligible for parsing, and should be skipped. Used for
#        descriptor-only properties, shorthand properties, and properties marked 'skip-parser`.
#
#   - `CustomPropertyConsumer`:
#        Used when the property has been marked with `parser-function`. These property consumers never
#        generate a `consume` function of their own, and call the defined `consume` function declared
#        in `parser-function` directly from the main `parse` function.
#
#   - `KeywordOnlyPropertyConsumer`:
#        Used when the property has a `specified-type`, so only takes the keywords in its `values`. These
#        property consumers emit a predicate (`IsKeywordValidFor*`), which both the main `parse` function and
#        the keyword fast path use. They only generate a `consume` function when the property has been marked
#        with `parser-exported`.
#
# `PropertyConsumer` abstract interface:
#
#   def generate_call_string(self, *, range_string, state_string):
#   def generate_export_declaration(self, *, to):
#   def generate_definition(self, *, to):
#   var is_exported
#   var keyword_fast_path_generator


# Used by the `PropertyConsumer` classes to generate a `keyword-only fast path` function
# (e.g. `isKeywordValidFor*`) for use both in the keyword only fast path and in the main
# `parse` function.
class KeywordFastPathGenerator:
    def __init__(self, name, values: list[Value]):
        self.values = values
        self.requires_state = any(value.requires_state for value in values)
        self.signature = KeywordFastPathGenerator._build_signature(name, self.requires_state)

    @staticmethod
    def _build_parameters(requires_state):
        parameters = [FunctionParameter("ValueId", "keyword")]
        if requires_state:
            parameters += [FunctionParameter("PropertyParserState &", "state")]
        return parameters

    @staticmethod
    def _build_signature(name, requires_state):
        return FunctionSignature(
            result_type="bool",
            scope=None,
            name=name,
            parameters=KeywordFastPathGenerator._build_parameters(requires_state),
        )

    def generate_reference_string(self):
        return self.signature.reference_string

    def generate_call_string(self, *, keyword_string, state_string):
        parameters = [keyword_string]
        if self.requires_state:
            parameters += [state_string]

        return self.signature.generate_call_string(parameters)

    def generate_definition(self, *, to: Writer):
        with to.function_block(signature=f"KRYS_NODISCARD static {self.signature.definition_string}"):
            # Build up a list of pairs of (value, return-expression-to-use-for-value), taking
            # into account mode checks for internal values. Leave the return expression as an
            # empty array for the default return expression "return true;".

            ValueReturnExpression = collections.namedtuple(
                "ValueReturnExpression", ["value", "return_expression"]
            )
            value_and_return_expressions: list[ValueReturnExpression] = []

            for value in self.values:
                return_expression: list[str] = []
                if value.is_internal:
                    return_expression.append("IsUASheetBehavior(state.Context.Mode)")

                value_and_return_expressions.append(ValueReturnExpression(value, return_expression))

            # Take the list of pairs of (value, return-expression-to-use-for-value), and
            # group them by their 'return-expression' to avoid unnecessary duplication of
            # return statements.
            with to.switch_block(expr="keyword"):
                for return_expression, group in itertools.groupby(
                    sorted(
                        value_and_return_expressions,
                        key=lambda x: x.return_expression,
                    ),
                    lambda x: x.return_expression,
                ):
                    with to.multi_case_block(cases=[value.id for value, _ in group]):
                        to.write(f"return {' && '.join(return_expression or ['true'])};")

                with to.default_case_block():
                    to.write(f"return false;")
        to.newline()


class PropertyConsumer(object):
    @property
    def is_exported(self):
        return False

    @staticmethod
    def make(property):
        if property.codegen_properties.longhands or property.codegen_properties.skip_parser:
            return SkipPropertyConsumer(property)

        if property.codegen_properties.parser_function:
            return CustomPropertyConsumer(property)

        if property.codegen_properties.specified_type:
            return KeywordOnlyPropertyConsumer(property)

        raise Exception(
            f"Invalid property definition for '{property.id}'. Style properties need a 'specified-type' or a 'parser-function'."
        )

    def generate_export_declaration(self, *, to):
        pass


# Property consumer used for properties that should not be parsed.
class SkipPropertyConsumer(PropertyConsumer):
    def __init__(self, property):
        self.property = property

    def __str__(self):
        return f"SkipPropertyConsumer for {self.property}"

    def __repr__(self):
        return self.__str__()

    def generate_call_string(self, *, range_string, state_string):
        return None

    def generate_export_declaration(self, *, to):
        pass

    def generate_definition(self, *, to):
        pass

    @property
    def is_exported(self):
        return False

    @property
    def keyword_fast_path_generator(self):
        return None


# Property consumer used for properties with `parser-function` defined.
class CustomPropertyConsumer(PropertyConsumer):
    def __init__(self, property):
        self.property = property

    def __str__(self):
        return f"CustomPropertyConsumer for {self.property}"

    def __repr__(self):
        return self.__str__()

    def generate_call_string(self, *, range_string, state_string):
        return f"Property::Create(id, {self.property.codegen_properties.parser_function}({range_string}, {state_string}))"

    def generate_export_declaration(self, *, to):
        pass

    def generate_definition(self, *, to):
        pass

    @property
    def is_exported(self):
        return False

    @property
    def keyword_fast_path_generator(self):
        return None


# Property consumer used for properties with `specified-type` defined, which only take keywords.
class KeywordOnlyPropertyConsumer(PropertyConsumer):
    def __init__(self, property):
        self.property = property
        self.keyword_fast_path_generator = KeywordFastPathGenerator(
            f"IsKeywordValidFor{property.name_for_parsing_methods}",
            sorted(property.values, key=functools.cmp_to_key(StyleProperties._sort_with_prefixed_properties_last)),
        )
        self.signature = KeywordOnlyPropertyConsumer._build_signature(
            property, self.keyword_fast_path_generator
        )

    def __str__(self):
        return f"KeywordOnlyPropertyConsumer for {self.property}"

    def __repr__(self):
        return self.__str__()

    @staticmethod
    def _build_scope(property):
        if property.codegen_properties.parser_exported:
            return "PropertyParsing"
        return None

    @staticmethod
    def _build_parameters(keyword_fast_path_generator):
        parameters = [FunctionParameter("TokenRange &", "range")]
        if keyword_fast_path_generator.requires_state:
            parameters += [FunctionParameter("PropertyParserState &", "state")]
        return parameters

    @staticmethod
    def _build_signature(property, keyword_fast_path_generator):
        return FunctionSignature(
            result_type="Maybe<Property>",
            scope=KeywordOnlyPropertyConsumer._build_scope(property),
            name=f"Consume{property.name_for_parsing_methods}",
            parameters=KeywordOnlyPropertyConsumer._build_parameters(keyword_fast_path_generator),
        )

    def generate_call_string(self, *, range_string, state_string):
        # NOTE: Even in the case that we generate a `consume` function, we don't generate a call to it,
        # but rather always directly use `consumeIdent` with the keyword-only fast path predicate.
        parameters = [range_string, self.keyword_fast_path_generator.generate_reference_string()]
        if self.keyword_fast_path_generator.requires_state:
            parameters.append(state_string)
        return f"PropertyParsing::CreateKeywordProperty({self.property.id}, ConsumeIdent({', '.join(parameters)}))"

    # The property specific definition is only generated if the property has been marked as exported.

    @property
    def is_exported(self):
        return self.property.codegen_properties.parser_exported

    def generate_export_declaration(self, *, to: Writer):
        if self.is_exported:
            to.write(f"KRYS_NODISCARD static {self.signature.declaration_string};")

    def generate_definition(self, *, to: Writer):
        if self.is_exported:
            with to.function_block(signature=self.signature.definition_string):
                to.write(f"return {self.generate_call_string(range_string='range', state_string='state')};")
            to.newline()


# endregion

# region Utilities


def count_iterable(iterable) -> int:
    return sum(1 for _ in iterable)


def compact(iterable):
    return filter(lambda value: value is not None, iterable)


def compact_map(function, iterable):
    return compact(map(function, iterable))


# Helper class for representing a function parameter.
class FunctionParameter:
    def __init__(self, type: str, name: str):
        self.type = type
        self.name = name

    @property
    def declaration_string(self):
        if self.type.endswith("*") or self.type.endswith("&"):
            return f"{self.type}{self.name}"

        return f"{self.type} {self.name}"

    @property
    def definition_string(self):
        if self.type.endswith("*") or self.type.endswith("&"):
            return f"{self.type}{self.name}"
        return f"{self.type} {self.name}"


# Helper class for representing a function signature.
class FunctionSignature:
    def __init__(
        self,
        *,
        result_type: str,
        scope: str | None,
        name: str,
        parameters: list[FunctionParameter],
    ):
        self.result_type = result_type
        self.scope = scope
        self.name = name
        self.parameters = parameters

    @property
    def _declaration_parameters_string(self):
        return ", ".join(parameter.declaration_string for parameter in self.parameters)

    @property
    def _definition_parameters_string(self):
        return ", ".join(parameter.definition_string for parameter in self.parameters)

    @property
    def _scope_string(self):
        return f"{self.scope}::" if self.scope else ""

    @property
    def declaration_string(self):
        return f"{self.result_type} {self.name}({self._declaration_parameters_string}) noexcept"

    @property
    def definition_string(self):
        return f"{self.result_type} {self._scope_string}{self.name}({self._definition_parameters_string}) noexcept"

    @property
    def reference_string(self):
        return f"{self._scope_string}{self.name}"

    def generate_call_string(self, parameters):
        return f"{self._scope_string}{self.name}({', '.join(parameters)})"


# endregion


class ParsingContext:
    class TopLevelObject:
        schema = Schema(
            Schema.Entry("instructions", allowed_types=[list], required=True),
            Schema.Entry("properties", allowed_types=[dict], required=True),
            Schema.Entry("descriptors", allowed_types=[dict], required=True),
        )

    def __init__(self, json_value: dict, *, verbose: bool):
        ParsingContext.TopLevelObject.schema.validate_dictionary(self, "$", json_value, label="top level object")

        self.json_value = json_value
        self.verbose = verbose
        self.parsed_properties_and_descriptors = None

    def parse_properties_and_descriptors(self):
        self.parsed_properties_and_descriptors = PropertiesAndDescriptors.from_json(
            self,
            properties_json_value=self.json_value["properties"],
            descriptors_json_value=self.json_value["descriptors"],
        )


class GenerationContext:
    def __init__(
        self,
        properties_and_descriptors: PropertiesAndDescriptors,
        *,
        verbose: bool,
        gperf_executable: str,
        output_hpp_dir: str,
        output_cpp_dir: str,
    ):
        self.properties_and_descriptors = properties_and_descriptors
        self.verbose = verbose
        self.gperf_executable = gperf_executable
        self.output_hpp_dir = output_hpp_dir
        self.output_cpp_dir = output_cpp_dir

    # Shared generation constants.
    # Generated files mirror the layout of the hand-written ones (`Krystal.Web/Css/Cascade/ComputedStyle/...` in the generated
    # headers directory is included as `"Krystal.Web/Css/Cascade/ComputedStyle/..."`), so these create the directories.
    def output_hpp_path(self, relative_path: str) -> str:
        path = os.path.join(self.output_hpp_dir, relative_path)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        return path

    def output_cpp_path(self, relative_path: str) -> str:
        path = os.path.join(self.output_cpp_dir, relative_path)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        return path

    number_of_predefined_properties = 2

    def generate_property_id_switch_function(
        self,
        *,
        to: Writer,
        signature: str,
        iterable: Iterable[Any],
        mapping: Callable[[Any], str],
        default: str,
        mapping_to_property: Callable[[Any], StyleProperty] = lambda p: p,
        prologue: str | None = None,
        epilogue: str | None = None,
    ):
        grouped_by_return_value = {}
        for item in iterable:
            grouped_by_return_value.setdefault(mapping(item), []).append(mapping_to_property(item).id)

        with to.function_block(signature=signature):
            if prologue:
                to.write(prologue)

            if not grouped_by_return_value:
                to.write(default)
                if epilogue:
                    to.write(epilogue)
                return

            with to.switch_block(expr="id"):
                for return_expr, property_ids in grouped_by_return_value.items():
                    with to.multi_case_block(cases=property_ids):
                        to.write(return_expr)

                with to.default_case_block():
                    to.write(default)

            if epilogue:
                to.write(epilogue)

    def generate_property_id_switch_function_bool(
        self,
        *,
        to: Writer,
        signature: str,
        iterable: Iterable[Any],
        mapping_to_property: Callable[[Any], StyleProperty] = lambda p: p,
    ):
        cases = [mapping_to_property(item).id for item in iterable]
        with to.function_block(signature=signature):
            if (len(cases) == 0):
                to.write("return false;")
                return
            
            with to.switch_block(expr="id"):
                with to.multi_case_block(cases=cases):
                    to.write("return true;")
                with to.default_case_block():
                    to.write("return false;")


# region Generators


class GenerateInitialValues:
    """Generates `Specified/InitialValues.hpp`: each longhand's initial value as it's declared."""

    def __init__(self, generation_context: GenerationContext):
        self.generation_context = generation_context

    def generate(self):
        with open(self.generation_context.output_hpp_path("Krystal.Web/Css/Properties/Specified/InitialValues.hpp"), "w") as output_file:
            writer = Writer(output_file)
            writer.hpp_prelude(
                generator_name=GENERATOR_NAME,
                headers=[
                    "Krystal.Web/Css/Properties/PropertyId.hpp",
                    "Krystal.Web/Css/Values/Units/UnitType.hpp",
                    "Krystal.Web/Css/Values/Keywords/ValueId.hpp",
                    "Krystal.Core/Types/Variant.hpp",
                ],
            )

            with writer.namespace(namespace="krys::web::css::specified"):
                with writer.struct_block(name="InitialNumericValue"):
                    writer.write("double Number;")
                    writer.write("UnitType Type { UnitType::Number };")

                writer.newline()
                writer.write(f"using InitialValue = Variant<ValueId, InitialNumericValue>;")

                writer.newline()
                self._generate_property_initial_values_generated_inlines_hpp_initial_value_for_longhand(to=writer)

    def _generate_property_initial_values_generated_inlines_hpp_initial_value_for_longhand(self, *, to: Writer):
        initial_value_to_property_list: dict[InitialValue, list] = {}
        for property in self.generation_context.properties_and_descriptors.style_properties.all_non_shorthands:
            if property.initial is None:
                to.write_if(
                    self.generation_context.verbose,
                    f"// Skipping {property.id}, initial is None",
                )
                continue

            if len(property.initial.list) != 1:
                to.write_if(
                    self.generation_context.verbose,
                    f"// Skipping {property.id}, initial is a list with multiple values {property.initial.list}",
                )
                continue

            if isinstance(property.initial.list[0], SpecialLiteral):
                to.write_if(
                    self.generation_context.verbose,
                    f"// Skipping {property.id}, initial is a special value {property.initial.list}",
                )
                continue

            initial_value_to_property_list.setdefault(property.initial, [])
            initial_value_to_property_list[property.initial].append(property)

        with to.function_block(
            signature="KRYS_NODISCARD constexpr static InitialValue InitialValueForLonghand(PropertyId longhand) noexcept",
        ):
            with to.switch_block(expr="longhand"):
                for initial, group in initial_value_to_property_list.items():
                    with to.multi_case_block(cases=[property.id for property in sorted(group, key=lambda x: x.id)]):
                        if isinstance(initial.list[0], NumericLiteral):
                            to.write(
                                f"return InitialNumericValue {{{initial.list[0].digits}, {initial.list[0].cpp_unit_type}}};"
                            )
                        elif isinstance(initial.list[0], ValueKeywordName):
                            to.write(f"return {initial.list[0].id};")

                with to.default_case_block():
                    to.write(f"krys_unreachable();")


class GeneratePropertyId:
    """Generates `PropertyId.hpp` and `PropertyId.cpp` (from `PropertyId.gperf`)."""

    def __init__(self, generation_context: GenerationContext):
        self.generation_context = generation_context

    @property
    def properties_and_descriptors(self):
        return self.generation_context.properties_and_descriptors

    def generate(self):
        self._generate_property_id_hpp()
        self._generate_property_queries_hpp()
        self._generate_property_queries_cpp()
        self._generate_property_id_gperf()
        run_gperf(
            gperf_executable=self.generation_context.gperf_executable,
            filename="PropertyId",
            output_cpp_dir=os.path.join(self.generation_context.output_cpp_dir, "Css/Properties"),
            remove_gperf_file=True,
        )

    # region PropertyQueries.hpp and PropertyQueries.cpp

    def _generate_property_queries_hpp(self):
        groups = [
            (name, PropertyName.convert_name_to_id(name))
            for name, _ in sorted(
                self.generation_context.properties_and_descriptors.style_properties.logical_property_groups.items(),
                key=lambda x: x[0],
            )
        ]
        with open(self.generation_context.output_hpp_path("Krystal.Web/Css/Properties/PropertyQueries.hpp"), "w") as output_file:
            writer = Writer(output_file)
            writer.hpp_prelude(
                generator_name=GENERATOR_NAME,
                headers=[
                    "Krystal.Web/Css/Properties/PropertyId.hpp",
                    "Krystal.Web/Css/Values/Keywords/ValueId.hpp",
                    "Krystal.Web/Css/Values/Modifiers/ValueSeparator.hpp",
                    "Krystal.Core/Containers/Span.hpp",
                    "Krystal.Core/Types/Maybe.hpp",
                ],
            )

            with writer.namespace(namespace="krys::web"):
                writer.write("class WritingMode;")
            writer.newline()

            with writer.namespace(namespace="krys::web::css"):
                writer.write("struct ParserContext;")
                writer.newline()
                writer.write_block("""\
                    /// @brief Whether @p id is inherited by default.
                    /// @see https://drafts.csswg.org/css-cascade-5/#inherited-property
                    KRYS_NODISCARD bool IsInheritedProperty(PropertyId id) noexcept;

                    /// @brief Whether @p id takes a colour.
                    KRYS_NODISCARD bool IsColorProperty(PropertyId id) noexcept;

                    /// @brief The separator between a list-valued property's items, or null if @p id isn't one.
                    KRYS_NODISCARD Maybe<ValueSeparator> ListValuedPropertySeparator(PropertyId id) noexcept;

                    /// @brief Whether @p id takes a list of items, as custom properties do.
                    /// @see https://drafts.css-houdini.org/css-typed-om-1/#list-valued-property
                    KRYS_NODISCARD inline bool IsListValuedProperty(PropertyId id) noexcept
                    {
                      return ListValuedPropertySeparator(id).has_value() || id == PropertyId::Custom;
                    }

                    /// @brief Whether @p id takes a bare `<number>` or `<integer>`.
                    KRYS_NODISCARD bool AllowsNumberOrIntegerInput(PropertyId id) noexcept;

                    /// @brief Whether an author value for @p id turns off an element's native appearance.
                    /// @see https://drafts.csswg.org/css-ui-4/#appearance-disabling-property
                    KRYS_NODISCARD bool DisablesNativeAppearance(PropertyId id) noexcept;""")
                for name, group_id in groups:
                    writer.newline()
                    writer.write(f"/// @brief Whether @p id is in the `{name}` logical property group, or is a shorthand for one that is.")
                    writer.write(f"KRYS_NODISCARD bool Is{group_id}Property(PropertyId id) noexcept;")
                writer.newline()
                writer.write_block("""\
                    /// @brief Whether @p id is a sizing property.
                    /// @see https://drafts.csswg.org/css-sizing-3/#sizing-property
                    KRYS_NODISCARD inline bool IsSizingProperty(PropertyId id) noexcept
                    {
                      return IsSizeProperty(id) || IsMinSizeProperty(id) || IsMaxSizeProperty(id);
                    }

                    /// @brief Whether @p id is in a logical property group.
                    /// @see https://drafts.csswg.org/css-logical-1/#logical-property-group
                    KRYS_NODISCARD bool IsInLogicalPropertyGroup(PropertyId id) noexcept;

                    /// @brief Whether @p a and @p b are in the same logical property group, one logical and the other physical.
                    KRYS_NODISCARD bool AreInSameLogicalPropertyGroupWithDifferentMappingLogic(PropertyId a, PropertyId b) noexcept;

                    /// @brief The physical property logical property @p id maps to in @p writingMode, or @p id if it isn't logical.
                    KRYS_NODISCARD PropertyId ResolveDirectionAwareProperty(PropertyId id, WritingMode writingMode) noexcept;

                    /// @brief The logical property that maps to physical property @p id in @p writingMode, or @p id if it isn't physical.
                    KRYS_NODISCARD PropertyId UnresolvePhysicalProperty(PropertyId id, WritingMode writingMode) noexcept;

                    /// @brief Whether @p id takes a hex colour without its `#` in quirks mode.
                    /// @see https://quirks.spec.whatwg.org/#the-hashless-hex-color-quirk
                    KRYS_NODISCARD bool AcceptsQuirkyColor(PropertyId id) noexcept;

                    /// @brief Whether @p id takes a length without its unit in quirks mode.
                    /// @see https://quirks.spec.whatwg.org/#the-unitless-length-quirk
                    KRYS_NODISCARD bool AcceptsQuirkyLength(PropertyId id) noexcept;

                    /// @brief Whether @p id takes an angle without its unit in quirks mode.

                    /// @brief Whether @p id interpolates without additive or accumulative composition.
                    KRYS_NODISCARD bool AnimationUsesNonAdditiveOrCumulativeInterpolation(PropertyId id) noexcept;

                    /// @brief Whether @p id interpolates discretely at its non-normalised progress.
                    KRYS_NODISCARD bool AnimationUsesNonNormalizedDiscreteInterpolation(PropertyId id) noexcept;

                    /// @brief Whether animations of @p id can run off the main thread.
                    KRYS_NODISCARD bool AnimationIsAccelerated(PropertyId id) noexcept;

                    /// @brief The physical properties logical properties resolve to, which depend on the writing mode.
                    KRYS_NODISCARD Span<const PropertyId> PhysicalProperties() noexcept;""")

    def _generate_property_queries_cpp(self):
        with open(self.generation_context.output_cpp_path("Css/Properties/PropertyQueries.cpp"), "w") as output_file:
            writer = Writer(output_file)
            writer.cpp_prelude(
                generator_name=GENERATOR_NAME,
                for_header="Krystal.Web/Css/Properties/PropertyQueries.hpp",
                headers=[
                    "Krystal.Web/Css/Syntax/ParserContext.hpp",
                    "Krystal.Web/Graphics/Geometry/BoxSides.hpp",
                    "Krystal.Web/Text/WritingMode.hpp",
                ],
                system_headers=["algorithm"],
            )

            with writer.namespace(namespace="krys::web::css"):
                self._generate_is_inherited_property(to=writer)

                self.generation_context.generate_property_id_switch_function_bool(
                    to=writer,
                    signature="bool IsColorProperty(PropertyId id) noexcept",
                    iterable=(p for p in self.properties_and_descriptors.style_properties.all if p.codegen_properties.color_property),
                )

                self.generation_context.generate_property_id_switch_function(
                    to=writer,
                    signature="Maybe<ValueSeparator> ListValuedPropertySeparator(PropertyId id) noexcept",
                    iterable=(
                        p for p in self.properties_and_descriptors.style_properties.all if p.codegen_properties.separator
                    ),
                    mapping=lambda p: "return ValueSeparator::{};".format(
                        {" ": "Space", ",": "Comma", "/": "Slash"}[p.codegen_properties.separator[0]]
                    ),
                    default="break;",
                    epilogue="return null;",
                )

                self.generation_context.generate_property_id_switch_function_bool(
                    to=writer,
                    signature="bool AllowsNumberOrIntegerInput(PropertyId id) noexcept",
                    iterable=(
                        p
                        for p in self.properties_and_descriptors.style_properties.all
                        if p.codegen_properties.parser_function_allows_number_or_integer_input
                    )
                )

                self.generation_context.generate_property_id_switch_function_bool(
                    to=writer,
                    signature="bool DisablesNativeAppearance(PropertyId id) noexcept",
                    iterable=(
                        p
                        for p in self.properties_and_descriptors.style_properties.all
                        if p.codegen_properties.disables_native_appearance
                    )
                )

                for group_name, property_group in sorted(
                    self.generation_context.properties_and_descriptors.style_properties.logical_property_groups.items(),
                    key=lambda x: x[0],
                ):
                    properties = set()
                    for kind in ["logical", "physical"]:
                        for property in property_group[kind].values():
                            properties.add(property)
                            if (
                                property
                                in self.generation_context.properties_and_descriptors.style_properties.shorthand_by_longhand
                            ):
                                properties.add(
                                    self.generation_context.properties_and_descriptors.style_properties.shorthand_by_longhand[
                                        property
                                    ]
                                )

                    group_id = PropertyName.convert_name_to_id(group_name)
                    self.generation_context.generate_property_id_switch_function_bool(
                        to=writer,
                        signature=f"bool Is{group_id}Property(PropertyId id) noexcept",
                        iterable=sorted(properties, key=lambda x: x.name),
                    )

                self.generation_context.generate_property_id_switch_function_bool(
                    to=writer,
                    signature="bool IsInLogicalPropertyGroup(PropertyId id) noexcept",
                    iterable=self.properties_and_descriptors.style_properties.all_in_logical_property_group,
                )

                self._generate_are_in_same_logical_property_group_with_different_mappings_logic(to=writer)

                self._generate_physical_logical_conversion_function(
                    to=writer,
                    signature="PropertyId ResolveDirectionAwareProperty(PropertyId id, WritingMode writingMode) noexcept",
                    source="logical",
                    destination="physical",
                    resolver_enum_prefix="LogicalBox",
                )

                self._generate_physical_logical_conversion_function(
                    to=writer,
                    signature="PropertyId UnresolvePhysicalProperty(PropertyId id, WritingMode writingMode) noexcept",
                    source="physical",
                    destination="logical",
                    resolver_enum_prefix="Box",
                )

                self.generation_context.generate_property_id_switch_function_bool(
                    to=writer,
                    signature="bool AcceptsQuirkyColor(PropertyId id) noexcept",
                    iterable=(
                        p
                        for p in self.properties_and_descriptors.style_properties.all
                        if p.codegen_properties.accepts_quirky_color
                    ),
                )

                self.generation_context.generate_property_id_switch_function_bool(
                    to=writer,
                    signature="bool AcceptsQuirkyLength(PropertyId id) noexcept",
                    iterable=(
                        p
                        for p in self.properties_and_descriptors.style_properties.all
                        if p.codegen_properties.accepts_quirky_length
                    ),
                )

                self._generate_animation_property_functions(to=writer)
                self._generate_property_lists(to=writer)

    # endregion

    # region PropertyId.hpp

    def _generate_property_id_hpp(self):
        with open(self.generation_context.output_hpp_path("Krystal.Web/Css/Properties/PropertyId.hpp"), "w") as output_file:
            writer = Writer(output_file)
            writer.hpp_prelude(
                generator_name=GENERATOR_NAME,
                headers=[
                    "Krystal.Web/Css/CSSOM/CSSOMString.hpp",
                    "Krystal.Core/Attributes.hpp",
                    "Krystal.Core/Containers/Array.hpp",
                    "Krystal.Core/Containers/Span.hpp",
                    "Krystal.Core/Numeric.hpp",
                ],
            )

            with writer.namespace(namespace="krys::web::css"):
                self._generate_property_id_hpp_property_constants(to=writer)
                self._generate_property_id_hpp_declarations(to=writer)
                writer.newline()
                writer.write("consteval PropertyId MaxEnumValue(PropertyId) noexcept")
                writer.write("{")
                writer.write("  return static_cast<PropertyId>(TotalPropertyIdValues - 1);")
                writer.write("}")
            writer.newline()

            with writer.namespace(namespace="std"):
                writer.write_block("""\
                  template<>
                  struct iterator_traits<krys::web::css::AllPropertiesRange::Iterator>
                  {
                    using value_type = krys::web::css::PropertyId;
                  };

                  template<>
                  struct iterator_traits<krys::web::css::AllLonghandPropertiesRange::Iterator>
                  { 
                    using value_type = krys::web::css::PropertyId;
                  };""")

    def _generate_property_id_hpp_property_constants(self, *, to: Writer):
        first_shorthand_property = None
        last_shorthand_property = None
        first_top_priority_property = None
        last_top_priority_property = None
        first_high_priority_property = None
        last_high_priority_property = None
        first_medium_priority_property = None
        last_medium_priority_property = None
        first_low_priority_property = None
        last_low_priority_property = None
        first_logical_group_physical_property = None
        last_logical_group_physical_property = None
        first_logical_group_logical_property = None
        last_logical_group_logical_property = None

        first = GenerationContext.number_of_predefined_properties
        count = GenerationContext.number_of_predefined_properties
        max_length = 0
        with to.enum_class_block(name="PropertyId", underlying_type="uint16"):
            to.enum_member(name="Invalid", value=0)
            to.enum_member(name="Custom", value=1)
            for property in self.generation_context.properties_and_descriptors.style_properties.all:
                to.enum_member(name=property.id_without_prefix, value=count)

                count += 1
                max_length = max(len(property.name), max_length)

                if property.codegen_properties.longhands:
                    if not first_shorthand_property:
                        first_shorthand_property = property
                    last_shorthand_property = property
                elif property.codegen_properties.top_priority:
                    if not first_top_priority_property:
                        first_top_priority_property = property
                    last_top_priority_property = property
                elif property.codegen_properties.high_priority:
                    if not first_high_priority_property:
                        first_high_priority_property = property
                    last_high_priority_property = property
                elif property.codegen_properties.medium_priority:
                    if not first_medium_priority_property:
                        first_medium_priority_property = property
                    last_medium_priority_property = property
                elif not property.codegen_properties.logical_property_group:
                    if not first_low_priority_property:
                        first_low_priority_property = property
                    last_low_priority_property = property
                elif property.codegen_properties.logical_property_group.logic == "physical":
                    if not first_logical_group_physical_property:
                        first_logical_group_physical_property = property
                    last_logical_group_physical_property = property
                elif property.codegen_properties.logical_property_group.logic == "logical":
                    if not first_logical_group_logical_property:
                        first_logical_group_logical_property = property
                    last_logical_group_logical_property = property
                else:
                    raise Exception(
                        f"{property.id_without_scope} is not part of any priority bucket. {property.codegen_properties.logical_property_group}"
                    )
        to.newline()

        assert first_shorthand_property is not None
        assert last_shorthand_property is not None
        assert first_top_priority_property is not None
        assert last_top_priority_property is not None
        assert first_high_priority_property is not None
        assert last_high_priority_property is not None
        assert first_medium_priority_property is not None
        assert last_medium_priority_property is not None
        assert first_low_priority_property is not None
        assert last_low_priority_property is not None
        assert first_logical_group_physical_property is not None
        assert last_logical_group_physical_property is not None
        assert first_logical_group_logical_property is not None
        assert last_logical_group_logical_property is not None

        to.write(f'/// @brief Enum value of the first "real" CSS property, which excludes')
        to.write(f"/// PropertyId::Invalid and PropertyId::Custom.")
        to.write(f"constexpr uint16 FirstProperty = {first};")
        to.newline()

        to.write(f"/// @brief Total number of enum values in the PropertyId enum. If making an array")
        to.write(f"/// that can be indexed into using the enum value, use this as the size.")
        to.write(f"constexpr uint16 TotalPropertyIdValues = {count};")
        to.newline()

        to.write(f'/// @brief Number of "real" CSS properties. This differs from TotalPropertyIdValues,')
        to.write(f"/// as this doesn't consider PropertyId::Invalid and PropertyId::Custom.")
        to.write(f"constexpr uint16 TotalProperties = {count - first};")
        to.write(f"constexpr auto MaxPropertyNameLength = {max_length}uz;")
        to.newline()

        to.write(f"constexpr auto FirstTopPriorityProperty = {first_top_priority_property.id};")
        to.write(f"constexpr auto LastTopPriorityProperty = {last_top_priority_property.id};")
        to.write(f"constexpr auto FirstHighPriorityProperty = {first_high_priority_property.id};")
        to.write(f"constexpr auto LastHighPriorityProperty = {last_high_priority_property.id};")
        to.write(f"constexpr auto FirstMediumPriorityProperty = {first_medium_priority_property.id};")
        to.write(f"constexpr auto LastMediumPriorityProperty = {last_medium_priority_property.id};")
        to.write(f"constexpr auto FirstLowPriorityProperty = {first_low_priority_property.id};")
        to.write(f"constexpr auto LastLowPriorityProperty = {last_low_priority_property.id};")
        to.write(f"constexpr auto FirstLogicalGroupPhysicalProperty = {first_logical_group_physical_property.id};")
        to.write(f"constexpr auto LastLogicalGroupPhysicalProperty = {last_logical_group_physical_property.id};")
        to.write(f"constexpr auto FirstLogicalGroupLogicalProperty = {first_logical_group_logical_property.id};")
        to.write(f"constexpr auto LastLogicalGroupLogicalProperty = {last_logical_group_logical_property.id};")
        to.write(f"constexpr auto FirstLogicalGroupProperty = FirstLogicalGroupPhysicalProperty;")
        to.write(f"constexpr auto LastLogicalGroupProperty = LastLogicalGroupLogicalProperty;")
        to.write(f"constexpr auto FirstShorthandProperty = {first_shorthand_property.id};")
        to.write(f"constexpr auto LastShorthandProperty = {last_shorthand_property.id};")
        to.write(
            f"constexpr auto TotalLonghandProperties = static_cast<uint16>(FirstShorthandProperty) - FirstProperty;"
        )
        to.newline()

        to.write(
            f"extern const Array<PropertyId, {count_iterable(self.properties_and_descriptors.style_properties.all_computed)}uz> ComputedPropertyIds;"
        )
        to.newline()

        with to.template_struct_block(template_signature="PropertyId C", name="PropertyNameConstant"):
            to.write(f"constexpr static auto value = C;")
            to.write(f"constexpr bool operator==(const PropertyNameConstant &) const noexcept = default;")
            to.write(f"constexpr bool operator==(PropertyId other) const noexcept {{ return value == other; }}")
        to.newline()

    def _generate_property_id_hpp_declarations(self, *, to: Writer):
        to.write_block("""\
            KRYS_NODISCARD bool IsInternal(PropertyId id) noexcept;

            /// @brief Whether @p id is a property style sheets and the CSSOM can use: valid and not internal.
            KRYS_NODISCARD bool IsExposed(PropertyId id) noexcept;

            KRYS_NODISCARD PropertyId FindProperty(CSSOMStringView characters) noexcept;

            KRYS_NODISCARD CSSOMStringView ToString(PropertyId id) noexcept;

            /// @brief The property's name as an IDL attribute: camel-cased (`backgroundColor`), with a leading
            /// dash dropped (`webkitLineClamp`).
            KRYS_NODISCARD CSSOMString NameForIDL(PropertyId id) noexcept;

            template<PropertyId First, PropertyId Last>
            struct PropertiesRange
            {
                struct Iterator
                {
                    uint16 Index { static_cast<uint16>(First) };

                    constexpr PropertyId operator*() const noexcept
                    {
                      return static_cast<PropertyId>(Index);
                    }
                    
                    constexpr Iterator &operator++() noexcept
                    {
                      ++Index;
                      return *this;
                    }
                    
                    constexpr bool operator==(std::nullptr_t) const noexcept
                    {
                      return Index > static_cast<uint16>(Last);
                    }
                };

                KRYS_NODISCARD constexpr static Iterator begin() noexcept
                {
                  return {};
                }
                
                KRYS_NODISCARD constexpr static std::nullptr_t end() noexcept
                {
                  return nullptr;
                }
                
                KRYS_NODISCARD constexpr static uint16 size() noexcept
                {
                  return static_cast<uint16>(static_cast<uint16>(Last) - static_cast<uint16>(First) + 1);
                }
            };

            using AllPropertiesRange = PropertiesRange<static_cast<PropertyId>(FirstProperty), LastShorthandProperty>;
            KRYS_NODISCARD constexpr AllPropertiesRange AllProperties() noexcept
            {
              return {};
            }

            using AllLonghandPropertiesRange = PropertiesRange<static_cast<PropertyId>(FirstProperty), LastLogicalGroupProperty>;
            KRYS_NODISCARD constexpr AllLonghandPropertiesRange AllLonghandProperties() noexcept
            {
              return {};
            }

            KRYS_NODISCARD constexpr bool IsLonghand(PropertyId property) noexcept
            {
                return static_cast<uint16>(property) >= FirstProperty
                    && static_cast<uint16>(property) < static_cast<uint16>(FirstShorthandProperty);
            }

            KRYS_NODISCARD constexpr bool IsShorthand(PropertyId property) noexcept
            {
                return static_cast<uint16>(property) >= static_cast<uint16>(FirstShorthandProperty)
                    && static_cast<uint16>(property) <= static_cast<uint16>(LastShorthandProperty);
            }

            KRYS_NODISCARD constexpr bool IsLogicalPropertyGroupProperty(PropertyId property) noexcept
            {
                return static_cast<uint16>(property) >= static_cast<uint16>(FirstLogicalGroupPhysicalProperty)
                    && static_cast<uint16>(property) <= static_cast<uint16>(LastLogicalGroupLogicalProperty);
            }

            KRYS_NODISCARD constexpr bool IsLogicalPropertyGroupPhysicalProperty(PropertyId property) noexcept
            {
                return static_cast<uint16>(property) >= static_cast<uint16>(FirstLogicalGroupPhysicalProperty)
                    && static_cast<uint16>(property) <= static_cast<uint16>(LastLogicalGroupPhysicalProperty);
            }

            KRYS_NODISCARD constexpr bool IsLogicalPropertyGroupLogicalProperty(PropertyId property) noexcept
            {
                return static_cast<uint16>(property) >= static_cast<uint16>(FirstLogicalGroupLogicalProperty)
                    && static_cast<uint16>(property) <= static_cast<uint16>(LastLogicalGroupLogicalProperty);
            }""")

    # endregion

    def _generate_property_id_gperf(self):
        with open("PropertyId.gperf", "w") as output_file:
            writer = Writer(output_file)

            self._generate_gperf_prelude(to=writer)
            self._generate_gperf_declarations(to=writer)
            self._generate_gperf_keywords(to=writer)

            writer._indentation_level += 1

            self._generate_lookup_functions(to=writer)

            self.generation_context.generate_property_id_switch_function_bool(
                to=writer,
                signature="bool IsInternal(KRYS_MAYBE_UNUSED PropertyId id) noexcept",
                iterable=(p for p in self.properties_and_descriptors.style_properties.all if p.codegen_properties.internal_only),
            )

            self._generate_is_exposed_functions(to=writer)


            writer.write("}")  # closes namespace krys::web

    def _generate_gperf_prelude(self, *, to: Writer):
        with to.block(block_start="%{", block_end="%}", indent=False):
            to.cpp_prelude(
                for_header="Krystal.Web/Css/Properties/PropertyId.hpp",
                generator_name=GENERATOR_NAME,
                headers=[
                    "Krystal.Web/Css/Syntax/ParserContext.hpp",
                    "Krystal.Web/Css/Values/Keywords/ValueId.hpp",
                    "Krystal.Core/Strings/ASCII.hpp",
                    "Krystal.Core/Containers/SmallList.hpp",
                    "Krystal.Core/Strings/String.hpp",
                ],
            )

            to.write_block("""\
                // Older versions of gperf like to use the `register` keyword.
                #define register
            """)

            to.write("namespace krys::web::css")
            to.write("{")
            with to.indent():
                to.write_block("""\
                    static_assert(TotalPropertyIdValues <= (std::numeric_limits<uint16>::max() + 1), "PropertyId should fit into uint16.");
                """)

                to.write(
                    f"const Array<PropertyId, {len(self.properties_and_descriptors.style_properties.all_computed)}> ComputedPropertyIds {{"
                )
                with to.indent():
                    to.write_lines(
                        f"{property.id}," for property in self.properties_and_descriptors.style_properties.all_computed
                    )
                to.write("};")
                to.newline()

                to.write("constexpr CSSOMStringView PropertyNameStrings[TotalProperties] = {")
                with to.indent():
                    to.write_lines(f'u8"{property.name}",' for property in self.properties_and_descriptors.style_properties.all)
                to.write("};")
                to.newline()

            # gperf's own code isn't ours to lint; NOLINTEND follows the keywords.
            to.write("// NOLINTBEGIN")

    def _generate_gperf_declarations(self, *, to: Writer):
        to.write_block("""\
            %struct-type
            struct PropertyHashTableEntry
            {
                const char* name;
                uint16 id;
            };
            %language=C++
            %readonly-tables
            %global-table
            %7bit
            %compare-strncmp
            %define class-name PropertyNamesHash
            %enum""")

    def _generate_gperf_keywords(self, *, to: Writer):
        # Sorted for consistent output.
        all_property_names_with_ids = sorted(
            f"{property.name}, static_cast<uint16>({property.id})"
            for property in self.properties_and_descriptors.style_properties.all
        )

        to.write("%%")
        to.write_lines(all_property_names_with_ids)
        to.write("%%")
        to.write("// NOLINTEND")

    def _generate_lookup_functions(self, *, to: Writer):
        to.write_block("""\
            PropertyId FindProperty(CSSOMStringView characters) noexcept
            {
              auto* value = PropertyNamesHash::in_word_set(reinterpret_cast<const char*>(characters.data()), characters.length());
              return value ? static_cast<PropertyId>(value->id) : PropertyId::Invalid;
            }

            CSSOMStringView ToString(PropertyId id) noexcept
            {
              auto value = static_cast<uint16>(id);
              if (value < FirstProperty)
              {
                return {};
              }

              size_t index = value - FirstProperty;
              if (index >= TotalProperties)
              {
                return {};
              }

              return PropertyNameStrings[index];
            }

            CSSOMString NameForIDL(PropertyId id) noexcept
            {
              auto nameForCSS = ToString(id);
              CSSOMString characters;
              characters.reserve(nameForCSS.size());
              for (size_t i = 0; i < nameForCSS.size(); ++i)
              {
                auto character = nameForCSS[i];
                if (character == u8'-')
                {
                  if (++i == nameForCSS.size())
                  {
                    break;
                  }
                  character = i != 1 ? text::ToASCIIUpper(nameForCSS[i]) : nameForCSS[i];
                }
                characters.push_back(character);
              }
              return characters;
            }
          """)

    def _generate_physical_logical_conversion_function(
        self, *, to: Writer, signature, source, destination, resolver_enum_prefix
    ):
        source_as_id = PropertyName.convert_name_to_id(source)
        destination_as_id = PropertyName.convert_name_to_id(destination)

        with to.function_block(signature=signature):
            with to.switch_block(expr="id"):
                for _, property_group in sorted(
                    self.properties_and_descriptors.style_properties.logical_property_groups.items(),
                    key=lambda x: x[0],
                ):
                    kind = property_group["kind"]
                    kind_as_id = PropertyName.convert_name_to_id(kind)

                    destinations = LogicalPropertyGroup.logical_property_group_resolvers[destination][kind]
                    properties = [property_group[destination][a_destination].id for a_destination in destinations]

                    for resolver, property in sorted(property_group[source].items(), key=lambda x: x[0]):
                        resolver_as_id = PropertyName.convert_name_to_id(resolver)
                        resolver_enum = f"{resolver_enum_prefix}{kind_as_id}::{resolver_as_id}"

                        with to.case_block(case=property.id):
                            to.write(
                                f"constexpr static PropertyId properties[{len(properties)}] = {{{', '.join(properties)}}};"
                            )
                            to.write(
                                f"return properties[static_cast<size_t>(Map{kind_as_id}{source_as_id}To{destination_as_id}(writingMode, {resolver_enum}))];"
                            )

                with to.default_case_block():
                    to.write(f"return id;")
        to.newline()

    def _generate_is_exposed_functions(self, *, to: Writer):
        to.write_block("""\
                bool IsExposed(PropertyId id) noexcept
                {
                  return id != PropertyId::Invalid && !IsInternal(id);
                }""")
        to.newline()

    def _generate_is_inherited_property(self, *, to: Writer):
        all_inherited_and_ids = (
            f'{"true " if hasattr(property, "inherited") and property.inherited else "false"}, // {property.id}'  # type: ignore
            for property in self.properties_and_descriptors.style_properties.all
        )

        to.write("constexpr bool IsInheritedPropertyTable[TotalPropertyIdValues] = {")
        with to.indent():
            to.write(f"false, // PropertyId::Invalid")
            to.write(f"true , // PropertyId::Custom")
            to.write_lines(all_inherited_and_ids)
        to.write("};")
        to.newline()

        to.write_block("""\
            bool IsInheritedProperty(PropertyId id) noexcept
            {
              krys_debug_assert(static_cast<size_t>(id) < TotalPropertyIdValues);
              krys_debug_assert(id != PropertyId::Invalid);
              return IsInheritedPropertyTable[static_cast<size_t>(id)];
            }""")
        to.newline()

    def _generate_are_in_same_logical_property_group_with_different_mappings_logic(self, *, to: Writer):
        with to.function_block(
            signature="bool AreInSameLogicalPropertyGroupWithDifferentMappingLogic(PropertyId id1, PropertyId id2) noexcept",
        ):
            with to.switch_block(expr="id1"):
                for group_name, property_group in sorted(
                    self.properties_and_descriptors.style_properties.logical_property_groups.items(),
                    key=lambda x: x[0],
                ):
                    logical = property_group["logical"]
                    physical = property_group["physical"]
                    for first in [logical, physical]:
                        second = physical if first is logical else logical
                        with to.multi_case_block(
                            cases=[property.id for _, property in sorted(first.items(), key=lambda x: x[1].name)]
                        ):
                            with to.switch_block(expr="id2"):
                                with to.multi_case_block(
                                    cases=[
                                        property.id for _, property in sorted(second.items(), key=lambda x: x[1].name)
                                    ]
                                ):
                                    to.write(f"return true;")

                                with to.default_case_block():
                                    to.write(f"return false;")

                with to.default_case_block():
                    to.write(f"return false;")

        to.newline()

    def _generate_animation_property_functions(self, *, to: Writer):
        self.generation_context.generate_property_id_switch_function_bool(
            to=to,
            signature="bool AnimationUsesNonAdditiveOrCumulativeInterpolation(PropertyId id) noexcept",
            iterable=(
                p
                for p in self.properties_and_descriptors.style_properties.all
                if p.codegen_properties.animation_wrapper_requires_non_additive_or_cumulative_interpolation
            ),
        )

        self.generation_context.generate_property_id_switch_function_bool(
            to=to,
            signature="bool AnimationUsesNonNormalizedDiscreteInterpolation(PropertyId id) noexcept",
            iterable=(
                p
                for p in self.properties_and_descriptors.style_properties.all
                if p.codegen_properties.animation_wrapper_requires_non_normalized_discrete_interpolation
            ),
        )

        self.generation_context.generate_property_id_switch_function(
            to=to,
            signature="bool AnimationIsAccelerated(PropertyId id) noexcept",
            iterable=(
                p
                for p in self.properties_and_descriptors.style_properties.all
                if p.codegen_properties.animation_wrapper_acceleration
            ),
            mapping=lambda p: "return true;",
            default="return false;",
        )

    def _generate_property_lists(self, *, to: Writer):
        def write_list(signature, properties):
            with to.function_block(signature=signature):
                to.write("static constexpr PropertyId properties[] {")
                with to.indent():
                    for property in properties:
                        to.write(f"{property.id},")
                to.write("};")
                to.write("return properties;")

        physical_properties = []
        for _, property_group in sorted(
            self.generation_context.properties_and_descriptors.style_properties.logical_property_groups.items(),
            key=lambda x: x[0],
        ):
            kind = property_group["kind"]
            destinations = LogicalPropertyGroup.logical_property_group_resolvers["physical"][kind]
            for property in [property_group["physical"][a_destination] for a_destination in destinations]:
                physical_properties.append(property)

        write_list(
            "Span<const PropertyId> PhysicalProperties() noexcept",
            sorted(list(set(physical_properties)), key=lambda x: x.id),
        )


# The parsers of the properties, and the specified types they return.
PROPERTY_PARSER_HEADERS = [
    "Krystal.Web/Css/Align/AlignParsing.hpp",
    "Krystal.Web/Css/Align/Specified/AlignContent.hpp",
    "Krystal.Web/Css/Align/Specified/AlignItems.hpp",
    "Krystal.Web/Css/Align/Specified/AlignSelf.hpp",
    "Krystal.Web/Css/Align/Specified/GapGutter.hpp",
    "Krystal.Web/Css/Align/Specified/JustifyContent.hpp",
    "Krystal.Web/Css/Align/Specified/JustifyItems.hpp",
    "Krystal.Web/Css/Align/Specified/JustifySelf.hpp",
    "Krystal.Web/Css/AnchorPosition/AnchorPositionParsing.hpp",
    "Krystal.Web/Css/AnchorPosition/PositionTryParsing.hpp",
    "Krystal.Web/Css/AnchorPosition/Specified/AnchorName.hpp",
    "Krystal.Web/Css/AnchorPosition/Specified/NameScope.hpp",
    "Krystal.Web/Css/AnchorPosition/Specified/PositionAnchor.hpp",
    "Krystal.Web/Css/AnchorPosition/Specified/PositionArea.hpp",
    "Krystal.Web/Css/AnchorPosition/Specified/PositionTryFallback.hpp",
    "Krystal.Web/Css/AnchorPosition/Specified/PositionTryOrder.hpp",
    "Krystal.Web/Css/AnchorPosition/Specified/PositionVisibility.hpp",
    "Krystal.Web/Css/Animations/AnimationsParsing.hpp",
    "Krystal.Web/Css/Animations/Specified/SingleAnimationComposition.hpp",
    "Krystal.Web/Css/Animations/Specified/SingleAnimationDelay.hpp",
    "Krystal.Web/Css/Animations/Specified/SingleAnimationDirection.hpp",
    "Krystal.Web/Css/Animations/Specified/SingleAnimationDuration.hpp",
    "Krystal.Web/Css/Animations/Specified/SingleAnimationFillMode.hpp",
    "Krystal.Web/Css/Animations/Specified/SingleAnimationIterationCount.hpp",
    "Krystal.Web/Css/Animations/Specified/SingleAnimationName.hpp",
    "Krystal.Web/Css/Animations/Specified/SingleAnimationPlayState.hpp",
    "Krystal.Web/Css/Animations/Specified/SingleAnimationTimeline.hpp",
    "Krystal.Web/Css/Backgrounds/BackgroundsParsing.hpp",
    "Krystal.Web/Css/Backgrounds/Specified/BackgroundAttachment.hpp",
    "Krystal.Web/Css/Backgrounds/Specified/BackgroundClip.hpp",
    "Krystal.Web/Css/Backgrounds/Specified/BackgroundOrigin.hpp",
    "Krystal.Web/Css/Backgrounds/Specified/BackgroundSize.hpp",
    "Krystal.Web/Css/Backgrounds/Specified/RepeatStyle.hpp",
    "Krystal.Web/Css/Borders/BordersParsing.hpp",
    "Krystal.Web/Css/Borders/Specified/BorderImage.hpp",
    "Krystal.Web/Css/Borders/Specified/BorderImageOutset.hpp",
    "Krystal.Web/Css/Borders/Specified/BorderImageRepeat.hpp",
    "Krystal.Web/Css/Borders/Specified/BorderImageSlice.hpp",
    "Krystal.Web/Css/Borders/Specified/BorderImageSource.hpp",
    "Krystal.Web/Css/Borders/Specified/BorderImageWidth.hpp",
    "Krystal.Web/Css/Borders/Specified/BorderRadius.hpp",
    "Krystal.Web/Css/Borders/Specified/BorderStyle.hpp",
    "Krystal.Web/Css/Borders/Specified/BoxShadow.hpp",
    "Krystal.Web/Css/Borders/Specified/CornerShapeValue.hpp",
    "Krystal.Web/Css/Borders/Specified/LineWidth.hpp",
    "Krystal.Web/Css/Box/Specified/Margin.hpp",
    "Krystal.Web/Css/Box/Specified/MarginTrim.hpp",
    "Krystal.Web/Css/Box/Specified/Padding.hpp",
    "Krystal.Web/Css/Break/BreakParsing.hpp",
    "Krystal.Web/Css/Break/Specified/BoxDecorationBreak.hpp",
    "Krystal.Web/Css/Break/Specified/BreakBetween.hpp",
    "Krystal.Web/Css/Break/Specified/BreakInside.hpp",
    "Krystal.Web/Css/Break/Specified/Orphans.hpp",
    "Krystal.Web/Css/Break/Specified/Widows.hpp",
    "Krystal.Web/Css/Color/ColorParsing.hpp",
    "Krystal.Web/Css/Color/Specified/Color.hpp",
    "Krystal.Web/Css/Color/Specified/ColorOrAuto.hpp",
    "Krystal.Web/Css/Color/Specified/OpacityValue.hpp",
    "Krystal.Web/Css/ColorAdjust/ColorAdjustParsing.hpp",
    "Krystal.Web/Css/ColorAdjust/Specified/ColorScheme.hpp",
    "Krystal.Web/Css/ColorAdjust/Specified/PrintColorAdjust.hpp",
    "Krystal.Web/Css/ColorHDR/Specified/DynamicRangeLimit.hpp",
    "Krystal.Web/Css/Compositing/Specified/BackgroundBlendMode.hpp",
    "Krystal.Web/Css/Compositing/Specified/Isolation.hpp",
    "Krystal.Web/Css/Compositing/Specified/MixBlendMode.hpp",
    "Krystal.Web/Css/Contain/ContainParsing.hpp",
    "Krystal.Web/Css/Contain/Specified/Contain.hpp",
    "Krystal.Web/Css/Contain/Specified/ContainerName.hpp",
    "Krystal.Web/Css/Contain/Specified/ContainerType.hpp",
    "Krystal.Web/Css/Contain/Specified/ContentVisibility.hpp",
    "Krystal.Web/Css/Content/Specified/Content.hpp",
    "Krystal.Web/Css/Content/Specified/Quotes.hpp",
    "Krystal.Web/Css/CSS2/Specified/Clear.hpp",
    "Krystal.Web/Css/CSS2/Specified/Float.hpp",
    "Krystal.Web/Css/CSS2/Specified/ZIndex.hpp",
    "Krystal.Web/Css/Display/Specified/Display.hpp",
    "Krystal.Web/Css/Display/Specified/Order.hpp",
    "Krystal.Web/Css/Display/Specified/Visibility.hpp",
    "Krystal.Web/Css/Easing/EasingParsing.hpp",
    "Krystal.Web/Css/Easing/Specified/EasingFunction.hpp",
    "Krystal.Web/Css/FillStroke/Specified/StrokeDasharray.hpp",
    "Krystal.Web/Css/FillStroke/Specified/StrokeDashoffset.hpp",
    "Krystal.Web/Css/FillStroke/Specified/StrokeLinecap.hpp",
    "Krystal.Web/Css/FillStroke/Specified/StrokeLinejoin.hpp",
    "Krystal.Web/Css/FillStroke/Specified/StrokeMiterlimit.hpp",
    "Krystal.Web/Css/FillStroke/Specified/StrokeWidth.hpp",
    "Krystal.Web/Css/FilterEffects/FilterEffectsParsing.hpp",
    "Krystal.Web/Css/FilterEffects/Specified/Filter.hpp",
    "Krystal.Web/Css/Flexbox/FlexboxParsing.hpp",
    "Krystal.Web/Css/Flexbox/Specified/FlexBasis.hpp",
    "Krystal.Web/Css/Flexbox/Specified/FlexDirection.hpp",
    "Krystal.Web/Css/Flexbox/Specified/FlexGrow.hpp",
    "Krystal.Web/Css/Flexbox/Specified/FlexShrink.hpp",
    "Krystal.Web/Css/Flexbox/Specified/FlexWrap.hpp",
    "Krystal.Web/Css/Fonts/FontsParsing.hpp",
    "Krystal.Web/Css/Fonts/Specified/FontFamily.hpp",
    "Krystal.Web/Css/Fonts/Specified/FontFeatureSettings.hpp",
    "Krystal.Web/Css/Fonts/Specified/FontKerning.hpp",
    "Krystal.Web/Css/Fonts/Specified/FontOpticalSizing.hpp",
    "Krystal.Web/Css/Fonts/Specified/FontPalette.hpp",
    "Krystal.Web/Css/Fonts/Specified/FontSize.hpp",
    "Krystal.Web/Css/Fonts/Specified/FontSizeAdjust.hpp",
    "Krystal.Web/Css/Fonts/Specified/FontStyle.hpp",
    "Krystal.Web/Css/Fonts/Specified/FontSynthesisSmallCaps.hpp",
    "Krystal.Web/Css/Fonts/Specified/FontSynthesisStyle.hpp",
    "Krystal.Web/Css/Fonts/Specified/FontSynthesisWeight.hpp",
    "Krystal.Web/Css/Fonts/Specified/FontVariantAlternates.hpp",
    "Krystal.Web/Css/Fonts/Specified/FontVariantCaps.hpp",
    "Krystal.Web/Css/Fonts/Specified/FontVariantEastAsian.hpp",
    "Krystal.Web/Css/Fonts/Specified/FontVariantEmoji.hpp",
    "Krystal.Web/Css/Fonts/Specified/FontVariantLigatures.hpp",
    "Krystal.Web/Css/Fonts/Specified/FontVariantNumeric.hpp",
    "Krystal.Web/Css/Fonts/Specified/FontVariantPosition.hpp",
    "Krystal.Web/Css/Fonts/Specified/FontVariationSettings.hpp",
    "Krystal.Web/Css/Fonts/Specified/FontWeight.hpp",
    "Krystal.Web/Css/Fonts/Specified/FontWidth.hpp",
    "Krystal.Web/Css/Grid/GridParsing.hpp",
    "Krystal.Web/Css/Grid/Specified/GridAutoFlow.hpp",
    "Krystal.Web/Css/Grid/Specified/GridLine.hpp",
    "Krystal.Web/Css/Grid/Specified/GridTemplateAreas.hpp",
    "Krystal.Web/Css/Grid/Specified/GridTemplateList.hpp",
    "Krystal.Web/Css/Grid/Specified/GridTrackSizes.hpp",
    "Krystal.Web/Css/Grid/Specified/ItemTolerance.hpp",
    "Krystal.Web/Css/Images/ImagesParsing.hpp",
    "Krystal.Web/Css/Images/Specified/ImageOrientation.hpp",
    "Krystal.Web/Css/Images/Specified/ImageOrNone.hpp",
    "Krystal.Web/Css/Images/Specified/ImageRendering.hpp",
    "Krystal.Web/Css/Images/Specified/ObjectFit.hpp",
    "Krystal.Web/Css/Images/Specified/ObjectPosition.hpp",
    "Krystal.Web/Css/Inline/InlineParsing.hpp",
    "Krystal.Web/Css/Inline/Specified/AlignmentBaseline.hpp",
    "Krystal.Web/Css/Inline/Specified/BaselineShift.hpp",
    "Krystal.Web/Css/Inline/Specified/DominantBaseline.hpp",
    "Krystal.Web/Css/Inline/Specified/InitialLetter.hpp",
    "Krystal.Web/Css/Inline/Specified/LineFitEdge.hpp",
    "Krystal.Web/Css/Inline/Specified/LineHeight.hpp",
    "Krystal.Web/Css/Inline/Specified/TextBoxEdge.hpp",
    "Krystal.Web/Css/Inline/Specified/TextBoxTrim.hpp",
    "Krystal.Web/Css/Inline/Specified/VerticalAlign.hpp",
    "Krystal.Web/Css/Lists/ListsParsing.hpp",
    "Krystal.Web/Css/Lists/Specified/CounterIncrement.hpp",
    "Krystal.Web/Css/Lists/Specified/CounterReset.hpp",
    "Krystal.Web/Css/Lists/Specified/CounterSet.hpp",
    "Krystal.Web/Css/Lists/Specified/ListStylePosition.hpp",
    "Krystal.Web/Css/Lists/Specified/ListStyleType.hpp",
    "Krystal.Web/Css/Masking/MaskingParsing.hpp",
    "Krystal.Web/Css/Masking/Specified/Clip.hpp",
    "Krystal.Web/Css/Masking/Specified/ClipPath.hpp",
    "Krystal.Web/Css/Masking/Specified/ClipRule.hpp",
    "Krystal.Web/Css/Masking/Specified/MaskBorderOutset.hpp",
    "Krystal.Web/Css/Masking/Specified/MaskBorderRepeat.hpp",
    "Krystal.Web/Css/Masking/Specified/MaskBorderSlice.hpp",
    "Krystal.Web/Css/Masking/Specified/MaskBorderSource.hpp",
    "Krystal.Web/Css/Masking/Specified/MaskBorderWidth.hpp",
    "Krystal.Web/Css/Masking/Specified/MaskClip.hpp",
    "Krystal.Web/Css/Masking/Specified/MaskComposite.hpp",
    "Krystal.Web/Css/Masking/Specified/MaskMode.hpp",
    "Krystal.Web/Css/Masking/Specified/MaskOrigin.hpp",
    "Krystal.Web/Css/Masking/Specified/MaskSize.hpp",
    "Krystal.Web/Css/Masking/Specified/MaskType.hpp",
    "Krystal.Web/Css/MathML/Specified/MathDepth.hpp",
    "Krystal.Web/Css/MathML/Specified/MathShift.hpp",
    "Krystal.Web/Css/MathML/Specified/MathStyle.hpp",
    "Krystal.Web/Css/Motion/MotionParsing.hpp",
    "Krystal.Web/Css/Motion/Specified/OffsetAnchor.hpp",
    "Krystal.Web/Css/Motion/Specified/OffsetDistance.hpp",
    "Krystal.Web/Css/Motion/Specified/OffsetPath.hpp",
    "Krystal.Web/Css/Motion/Specified/OffsetPosition.hpp",
    "Krystal.Web/Css/Motion/Specified/OffsetRotate.hpp",
    "Krystal.Web/Css/Multicol/MulticolParsing.hpp",
    "Krystal.Web/Css/Multicol/Specified/ColumnCount.hpp",
    "Krystal.Web/Css/Multicol/Specified/ColumnFill.hpp",
    "Krystal.Web/Css/Multicol/Specified/ColumnSpan.hpp",
    "Krystal.Web/Css/Multicol/Specified/ColumnWidth.hpp",
    "Krystal.Web/Css/Overflow/OverflowParsing.hpp",
    "Krystal.Web/Css/Overflow/Specified/BlockEllipsis.hpp",
    "Krystal.Web/Css/Overflow/Specified/MaxLines.hpp",
    "Krystal.Web/Css/Overflow/Specified/Overflow.hpp",
    "Krystal.Web/Css/Overflow/Specified/OverflowContinue.hpp",
    "Krystal.Web/Css/Overflow/Specified/ScrollbarGutter.hpp",
    "Krystal.Web/Css/Overflow/Specified/ScrollBehavior.hpp",
    "Krystal.Web/Css/Overflow/Specified/TextOverflow.hpp",
    "Krystal.Web/Css/Overscroll/Specified/OverscrollBehavior.hpp",
    "Krystal.Web/Css/PointerEvents/Specified/TouchAction.hpp",
    "Krystal.Web/Css/Position/Specified/InsetEdge.hpp",
    "Krystal.Web/Css/Position/Specified/Overlay.hpp",
    "Krystal.Web/Css/Position/Specified/PositionType.hpp",
    "Krystal.Web/Css/Rhythm/RhythmParsing.hpp",
    "Krystal.Web/Css/Rhythm/Specified/BlockStepAlign.hpp",
    "Krystal.Web/Css/Rhythm/Specified/BlockStepInsert.hpp",
    "Krystal.Web/Css/Rhythm/Specified/BlockStepRound.hpp",
    "Krystal.Web/Css/Rhythm/Specified/BlockStepSize.hpp",
    "Krystal.Web/Css/Ruby/Specified/RubyAlign.hpp",
    "Krystal.Web/Css/Ruby/Specified/RubyOverhang.hpp",
    "Krystal.Web/Css/Ruby/Specified/RubyPosition.hpp",
    "Krystal.Web/Css/ScrollAnchoring/Specified/OverflowAnchor.hpp",
    "Krystal.Web/Css/ScrollAnimations/ScrollAnimationsParsing.hpp",
    "Krystal.Web/Css/ScrollAnimations/Specified/ScrollTimelineAxis.hpp",
    "Krystal.Web/Css/ScrollAnimations/Specified/SingleAnimationRange.hpp",
    "Krystal.Web/Css/ScrollAnimations/Specified/SingleAnimationRangeEnd.hpp",
    "Krystal.Web/Css/ScrollAnimations/Specified/SingleAnimationRangeStart.hpp",
    "Krystal.Web/Css/ScrollAnimations/Specified/SingleScrollTimelineName.hpp",
    "Krystal.Web/Css/ScrollAnimations/Specified/SingleViewTimelineInset.hpp",
    "Krystal.Web/Css/ScrollAnimations/Specified/ViewTimelineInset.hpp",
    "Krystal.Web/Css/Scrollbars/Specified/ScrollbarColor.hpp",
    "Krystal.Web/Css/Scrollbars/Specified/ScrollbarWidth.hpp",
    "Krystal.Web/Css/ScrollSnap/Specified/ScrollMargin.hpp",
    "Krystal.Web/Css/ScrollSnap/Specified/ScrollPadding.hpp",
    "Krystal.Web/Css/ScrollSnap/Specified/ScrollSnapAlign.hpp",
    "Krystal.Web/Css/ScrollSnap/Specified/ScrollSnapStop.hpp",
    "Krystal.Web/Css/ScrollSnap/Specified/ScrollSnapType.hpp",
    "Krystal.Web/Css/Shapes/ShapesParsing.hpp",
    "Krystal.Web/Css/Shapes/Specified/FillRule.hpp",
    "Krystal.Web/Css/Shapes/Specified/ShapeImageThreshold.hpp",
    "Krystal.Web/Css/Shapes/Specified/ShapeMargin.hpp",
    "Krystal.Web/Css/Shapes/Specified/ShapeOutside.hpp",
    "Krystal.Web/Css/Sizing/Specified/AspectRatio.hpp",
    "Krystal.Web/Css/Sizing/Specified/BoxSizing.hpp",
    "Krystal.Web/Css/Sizing/Specified/ContainIntrinsicSize.hpp",
    "Krystal.Web/Css/Sizing/Specified/MaximumSize.hpp",
    "Krystal.Web/Css/Sizing/Specified/MinimumSize.hpp",
    "Krystal.Web/Css/Sizing/Specified/PreferredSize.hpp",
    "Krystal.Web/Css/Speech/Specified/SpeakAs.hpp",
    "Krystal.Web/Css/SVG/Specified/ColorInterpolation.hpp",
    "Krystal.Web/Css/SVG/Specified/PointerEvents.hpp",
    "Krystal.Web/Css/SVG/Specified/ShapeRendering.hpp",
    "Krystal.Web/Css/SVG/Specified/SVGCenterCoordinateComponent.hpp",
    "Krystal.Web/Css/SVG/Specified/SVGCoordinateComponent.hpp",
    "Krystal.Web/Css/SVG/Specified/SVGMarkerResource.hpp",
    "Krystal.Web/Css/SVG/Specified/SVGPaint.hpp",
    "Krystal.Web/Css/SVG/Specified/PaintOrder.hpp",
    "Krystal.Web/Css/SVG/Specified/SVGPathData.hpp",
    "Krystal.Web/Css/SVG/Specified/SVGRadius.hpp",
    "Krystal.Web/Css/SVG/Specified/SVGRadiusComponent.hpp",
    "Krystal.Web/Css/SVG/Specified/TextAnchor.hpp",
    "Krystal.Web/Css/SVG/Specified/TextRendering.hpp",
    "Krystal.Web/Css/SVG/Specified/VectorEffect.hpp",
    "Krystal.Web/Css/SVG/SVGParsing.hpp",
    "Krystal.Web/Css/Syntax/TokenRange.hpp",
    "Krystal.Web/Css/Tables/Specified/BorderCollapse.hpp",
    "Krystal.Web/Css/Tables/Specified/BorderSpacing.hpp",
    "Krystal.Web/Css/Tables/Specified/CaptionSide.hpp",
    "Krystal.Web/Css/Tables/Specified/EmptyCells.hpp",
    "Krystal.Web/Css/Tables/Specified/TableLayout.hpp",
    "Krystal.Web/Css/Text/Specified/ContentLanguage.hpp",
    "Krystal.Web/Css/Text/Specified/HangingPunctuation.hpp",
    "Krystal.Web/Css/Text/Specified/HyphenateCharacter.hpp",
    "Krystal.Web/Css/Text/Specified/HyphenateLimitChars.hpp",
    "Krystal.Web/Css/Text/Specified/HyphenateLimitLines.hpp",
    "Krystal.Web/Css/Text/Specified/Hyphens.hpp",
    "Krystal.Web/Css/Text/Specified/LetterSpacing.hpp",
    "Krystal.Web/Css/Text/Specified/LineBreak.hpp",
    "Krystal.Web/Css/Text/Specified/OverflowWrap.hpp",
    "Krystal.Web/Css/Text/Specified/TabSize.hpp",
    "Krystal.Web/Css/Text/Specified/TextAlign.hpp",
    "Krystal.Web/Css/Text/Specified/TextAlignLast.hpp",
    "Krystal.Web/Css/Text/Specified/TextAutospace.hpp",
    "Krystal.Web/Css/Text/Specified/TextGroupAlign.hpp",
    "Krystal.Web/Css/Text/Specified/TextIndent.hpp",
    "Krystal.Web/Css/Text/Specified/TextJustify.hpp",
    "Krystal.Web/Css/Text/Specified/TextSecurity.hpp",
    "Krystal.Web/Css/Text/Specified/TextSpacing.hpp",
    "Krystal.Web/Css/Text/Specified/TextSpacingTrim.hpp",
    "Krystal.Web/Css/Text/Specified/TextTransform.hpp",
    "Krystal.Web/Css/Text/Specified/TextWrapMode.hpp",
    "Krystal.Web/Css/Text/Specified/TextWrapStyle.hpp",
    "Krystal.Web/Css/Text/Specified/WhiteSpaceCollapse.hpp",
    "Krystal.Web/Css/Text/Specified/WordBreak.hpp",
    "Krystal.Web/Css/Text/Specified/WordSpacing.hpp",
    "Krystal.Web/Css/Text/TextParsing.hpp",
    "Krystal.Web/Css/TextDecoration/Specified/TextDecorationLine.hpp",
    "Krystal.Web/Css/TextDecoration/Specified/TextDecorationSkipInk.hpp",
    "Krystal.Web/Css/TextDecoration/Specified/TextDecorationStyle.hpp",
    "Krystal.Web/Css/TextDecoration/Specified/TextDecorationThickness.hpp",
    "Krystal.Web/Css/TextDecoration/Specified/TextEmphasisPosition.hpp",
    "Krystal.Web/Css/TextDecoration/Specified/TextEmphasisStyle.hpp",
    "Krystal.Web/Css/TextDecoration/Specified/TextShadow.hpp",
    "Krystal.Web/Css/TextDecoration/Specified/TextUnderlineOffset.hpp",
    "Krystal.Web/Css/TextDecoration/Specified/TextUnderlinePosition.hpp",
    "Krystal.Web/Css/TextDecoration/TextDecorationParsing.hpp",
    "Krystal.Web/Css/Transforms/Specified/BackfaceVisibility.hpp",
    "Krystal.Web/Css/Transforms/Specified/Perspective.hpp",
    "Krystal.Web/Css/Transforms/Specified/PerspectiveOrigin.hpp",
    "Krystal.Web/Css/Transforms/Specified/Rotate.hpp",
    "Krystal.Web/Css/Transforms/Specified/Scale.hpp",
    "Krystal.Web/Css/Transforms/Specified/Transform.hpp",
    "Krystal.Web/Css/Transforms/Specified/TransformBox.hpp",
    "Krystal.Web/Css/Transforms/Specified/TransformOrigin.hpp",
    "Krystal.Web/Css/Transforms/Specified/TransformStyle.hpp",
    "Krystal.Web/Css/Transforms/Specified/Translate.hpp",
    "Krystal.Web/Css/Transforms/TransformsParsing.hpp",
    "Krystal.Web/Css/Transitions/Specified/SingleTransitionDelay.hpp",
    "Krystal.Web/Css/Transitions/Specified/SingleTransitionDuration.hpp",
    "Krystal.Web/Css/Transitions/Specified/SingleTransitionProperty.hpp",
    "Krystal.Web/Css/Transitions/Specified/TransitionBehavior.hpp",
    "Krystal.Web/Css/Transitions/TransitionsParsing.hpp",
    "Krystal.Web/Css/UI/Specified/Appearance.hpp",
    "Krystal.Web/Css/UI/Specified/Cursor.hpp",
    "Krystal.Web/Css/UI/Specified/FieldSizing.hpp",
    "Krystal.Web/Css/UI/Specified/InputSecurity.hpp",
    "Krystal.Web/Css/UI/Specified/OutlineStyle.hpp",
    "Krystal.Web/Css/UI/Specified/Resize.hpp",
    "Krystal.Web/Css/UI/Specified/UserDrag.hpp",
    "Krystal.Web/Css/UI/Specified/UserModify.hpp",
    "Krystal.Web/Css/UI/Specified/UserSelect.hpp",
    "Krystal.Web/Css/Values/Parsing/Ident.hpp",
    "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp",
    "Krystal.Web/Css/Values/Specified/Number.hpp",
    "Krystal.Web/Css/Values/Specified/Position.hpp",
    "Krystal.Web/Css/Values/Specified/SharedNumbers.hpp",
    "Krystal.Web/Css/Values/Traits/Parse.hpp",
    "Krystal.Web/Css/Viewport/Specified/Zoom.hpp",
    "Krystal.Web/Css/WillChange/Specified/WillChange.hpp",
    "Krystal.Web/Css/WritingModes/Specified/Direction.hpp",
    "Krystal.Web/Css/WritingModes/Specified/TextCombineUpright.hpp",
    "Krystal.Web/Css/WritingModes/Specified/TextOrientation.hpp",
    "Krystal.Web/Css/WritingModes/Specified/UnicodeBidi.hpp",
    "Krystal.Web/Css/WritingModes/Specified/WritingMode.hpp",
    "Krystal.Web/Css/WritingModes/WritingModesParsing.hpp",
]


class GeneratePropertyParsing:
    """Generates `PropertyParsing.hpp` and `PropertyParsing.cpp`"""

    def __init__(self, generation_context: GenerationContext):
        self.generation_context = generation_context

        # Create a handler for each property and add it to the `property_consumers` map.
        self.property_consumers = {
            property: PropertyConsumer.make(property)
            for property in generation_context.properties_and_descriptors.style_properties.all
        }

    @property
    def properties_and_descriptors(self):
        return self.generation_context.properties_and_descriptors

    @property
    def all_property_consumers(self):
        return (
            self.property_consumers[property]
            for property in self.properties_and_descriptors.style_properties.all
        )

    @property
    def all_property_parsing_collections(self):
        ParsingCollection = collections.namedtuple(
            "ParsingCollection",
            ["id", "name", "noun", "supports_shorthands", "consumers"],
        )

        result: list[ParsingCollection] = []
        for set in [self.properties_and_descriptors.style_properties]:
            result += [
                ParsingCollection(
                    set.id,
                    set.name,
                    set.noun,
                    set.supports_shorthands,
                    list(self.property_consumers[property] for property in set.all),
                )
            ]
        return result

    @property
    def all_consumers_grouped_by_kind(self):
        class ConsumerCollection(NamedTuple):
            description: str
            consumers: list[PropertyConsumer]

        return [
            ConsumerCollection(
                f"{parsing_collection.name} {parsing_collection.noun}",
                parsing_collection.consumers,
            )
            for parsing_collection in self.all_property_parsing_collections
        ]

    def generate(self):
        self._generate_property_parsing_hpp()
        self._generate_property_parsing_cpp()
        self._generate_keyword_properties_cpp()
        self._generate_property_specified_hpp()
        self._generate_property_specified_cpp()

    @property
    def keyword_only_style_property_consumers(self):
        return [
            consumer
            for consumer in self.all_property_consumers
            if isinstance(consumer, KeywordOnlyPropertyConsumer)
        ]

    def _generate_keyword_properties_cpp(self):
        with open(self.generation_context.output_cpp_path("Css/Properties/KeywordProperties.cpp"), "w") as output_file:
            writer = Writer(output_file)
            writer.cpp_prelude(
                generator_name=GENERATOR_NAME,
                for_header="Krystal.Web/Css/Properties/PropertyParsing.hpp",
                headers=[
                    "Krystal.Web/Css/Properties/PropertySpecified.hpp",
                    "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp",
                    "Krystal.Web/Css/Values/Keywords/KeywordVariant.hpp",
                ],
            )

            with writer.namespace(namespace="krys::web::css"):
                with writer.function_block(
                    signature="Maybe<Property> PropertyParsing::CreateKeywordProperty(PropertyId id, Maybe<ValueId> keyword) noexcept"
                ):
                    writer.write("if (!keyword)")
                    writer.write("{")
                    writer.write("  return null;")
                    writer.write("}")
                    ids = collections.defaultdict(list)
                    for consumer in self.keyword_only_style_property_consumers:
                        ids[consumer.property.codegen_properties.specified_type].append(consumer.property.id)
                    with writer.switch_block(expr="id"):
                        for specified_type, cases in ids.items():
                            with writer.multi_case_block(cases=cases):
                                writer.write(f"return Property::Create(id, FromValueId<{specified_type}>(*keyword));")
                        with writer.default_case_block():
                            writer.write("return null;")

    def _generate_property_specified_hpp(self):
        with open(self.generation_context.output_hpp_path("Krystal.Web/Css/Properties/PropertySpecified.hpp"), "w") as output_file:
            writer = Writer(output_file)
            writer.hpp_prelude(
                generator_name=GENERATOR_NAME,
                headers=[
                    "Krystal.Web/Css/CSSOM/Property.hpp",
                    *PROPERTY_PARSER_HEADERS,
                    "Krystal.Web/Css/Variables/Specified/CustomProperty.hpp",
                    "Krystal.Web/Css/Properties/PropertyId.hpp",
                ],
            )

            with writer.namespace(namespace="krys::web::css"):
                with writer.namespace(namespace="detail"):
                    writer.write("using namespace parse_property;")
                    writer.newline()
                    writer.write("template <PropertyId>")
                    writer.write("struct PropertySpecifiedType;")
                    writer.newline()
                    writer.write("template <>")
                    with writer.struct_block(name="PropertySpecifiedType<PropertyId::Custom>"):
                        writer.write("using type = specified::CustomProperty;")
                    writer.newline()
                    for consumer in self.all_property_consumers:
                        property = consumer.property
                        if isinstance(consumer, KeywordOnlyPropertyConsumer):
                            type = property.codegen_properties.specified_type
                        elif isinstance(consumer, CustomPropertyConsumer):
                            type = f"typename decltype({property.codegen_properties.parser_function}(std::declval<TokenRange &>(), std::declval<PropertyParserState &>()))::value_type"
                        else:
                            continue
                        writer.write("template <>")
                        with writer.struct_block(name=f"PropertySpecifiedType<{property.id}>"):
                            writer.write(f"using type = {type};")
                        writer.newline()

                writer.write("/// @brief The specified type the longhand @p Id parses into.")
                writer.write("template <PropertyId Id>")
                writer.write("using PropertySpecified = typename detail::PropertySpecifiedType<Id>::type;")
                writer.newline()
                writer.write("/// @brief The specified value that @p property declares, as longhand @p Id's.")
                writer.write("/// @pre @p property has a specified value, and is @p Id or one of the same type.")
                writer.write("template <PropertyId Id>")
                writer.write("KRYS_NODISCARD const PropertySpecified<Id> &SpecifiedValue(const Property &property) noexcept")
                with writer.block():
                    writer.write("return property.Get<PropertySpecified<Id>>();")

    def _generate_property_specified_cpp(self):
        with open(self.generation_context.output_cpp_path("Css/Properties/PropertySpecified.cpp"), "w") as output_file:
            writer = Writer(output_file)
            writer.cpp_prelude(
                generator_name=GENERATOR_NAME,
                for_header="Krystal.Web/Css/Properties/PropertySpecified.hpp",
                headers=[
                    "Krystal.Core/Containers/Array.hpp",
                    "Krystal.Web/Css/ColorHDR/Specified/DynamicRangeLimitMix.hpp",
                    "Krystal.Web/Css/CSSOM/PropertyValueVTableFor.hpp",
                    "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp",
                ],
            )

            with writer.namespace(namespace="krys::web::css"):
                with writer.function_block(
                    signature="const PropertyValueVTable &VTableOfProperty(PropertyId id) noexcept"
                ):
                    writer.write("// Indexed by id.")
                    writer.write("constexpr static Array<const PropertyValueVTable *, ToUnderlying(LastLogicalGroupProperty) + 1> tables = []")
                    writer.write("{")
                    with writer.indent():
                        writer.write("Array<const PropertyValueVTable *, ToUnderlying(LastLogicalGroupProperty) + 1> table {};")
                        writer.write("table[ToUnderlying(PropertyId::Custom)] = &PropertyValueVTableFor<PropertySpecified<PropertyId::Custom>>;")
                        for consumer in self.all_property_consumers:
                            if isinstance(consumer, (KeywordOnlyPropertyConsumer, CustomPropertyConsumer)):
                                id = consumer.property.id
                                writer.write(f"table[ToUnderlying({id})] = &PropertyValueVTableFor<PropertySpecified<{id}>>;")
                        writer.write("return table;")
                    writer.write("}();")
                    writer.write("krys_debug_assert(tables[ToUnderlying(id)]);")
                    writer.write("return *tables[ToUnderlying(id)];")

    def _generate_property_parsing_hpp(self):
        with open(self.generation_context.output_hpp_path("Krystal.Web/Css/Properties/PropertyParsing.hpp"), "w") as output_file:
            writer = Writer(output_file)
            writer.hpp_prelude(
                generator_name=GENERATOR_NAME,
                headers=[
                    "Krystal.Web/Css/Properties/PropertyId.hpp",
                    "Krystal.Web/Css/CSSOM/Property.hpp",
                    "Krystal.Web/Css/Values/Keywords/ValueId.hpp",
                    "Krystal.Core/Types/Maybe.hpp",
                ],
            )

            with writer.namespace(namespace="krys::web::css"):
                writer.forward_declarations(
                    classes=[
                        "TokenRange",
                    ],
                    structs=[
                        "PropertyParserState",
                        "ShorthandResult",
                    ],
                )

                with writer.struct_block(name="PropertyParsing"):
                    for parsing_collection in self.all_property_parsing_collections:
                        writer.write(
                            f"/// @brief Parse and return a single {'longhand ' if parsing_collection.supports_shorthands else ''}{parsing_collection.name} {parsing_collection.noun}."
                        )
                        func_name = f"Parse{parsing_collection.id}{'Longhand' if parsing_collection.supports_shorthands else ''}"
                        writer.write(
                            f"KRYS_NODISCARD static Maybe<Property> {func_name}(TokenRange &tokens, PropertyId id, PropertyParserState &state) noexcept;"
                        )
                        writer.newline()

                        if parsing_collection.supports_shorthands:
                            writer.write(
                                f"/// @brief Parse a shorthand {parsing_collection.name} {parsing_collection.noun}, adding longhands to the provided result collection."
                            )
                            writer.write("/// @returns true on success, false on failure.")
                            writer.write(
                                f"KRYS_NODISCARD static bool Parse{parsing_collection.id}Shorthand(TokenRange &tokens, PropertyId id, PropertyParserState &state, ShorthandResult &result) noexcept;"
                            )
                            writer.newline()

                        writer.write(f"/// @brief Fast path bare-keyword support.")
                        writer.write(
                            f"KRYS_NODISCARD static bool IsKeywordValidFor{parsing_collection.id}(PropertyId id, ValueId keyword, PropertyParserState &state) noexcept;"
                        )
                        writer.write(
                            f"KRYS_NODISCARD static bool IsKeywordFastPathEligible{parsing_collection.id}(PropertyId id) noexcept;"
                        )
                        writer.newline()

                    writer.write(f"/// @brief The declaration of a keyword-only style property with @p keyword, or null for none.")
                    writer.write(
                        f"KRYS_NODISCARD static Maybe<Property> CreateKeywordProperty(PropertyId id, Maybe<ValueId> keyword) noexcept;"
                    )
                    writer.newline()

                    writer.write(f"// Direct consumers.")
                    for description, consumers in self.all_consumers_grouped_by_kind:
                        exported_consumers = [consumer for consumer in consumers if consumer.is_exported]
                        if exported_consumers:
                            writer.newline()
                            writer.write(f"// Exported {description} consumers.")
                            for consumer in exported_consumers:
                                consumer.generate_export_declaration(to=writer)

    def _generate_property_parsing_cpp(self):
        with open(self.generation_context.output_cpp_path("Css/Properties/PropertyParsing.cpp"), "w") as output_file:
            writer = Writer(output_file)
            writer.cpp_prelude(
                generator_name=GENERATOR_NAME,
                for_header="Krystal.Web/Css/Properties/PropertyParsing.hpp",
                headers=[
                    "Krystal.Web/Css/Syntax/ParserContext.hpp",
                    "Krystal.Web/Css/CSSOM/ParserIdioms.hpp",
                    "Krystal.Web/Css/Values/Parsing/PropertyParser.hpp",
                    "Krystal.Web/Css/Properties/PropertyShorthandFunctions.hpp",
                    "Krystal.Web/Css/Values/Parsing/ShorthandResult.hpp",
                    *PROPERTY_PARSER_HEADERS,
                    "Krystal.Web/Css/Values/Parsing/ShorthandParsing.hpp",
                    "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp",
                    "Krystal.Web/Css/Cascade/PropertyShorthand.hpp",
                    "Krystal.Web/Css/Color/ColorType.hpp",
                    "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp",
                ],
            )

            with writer.namespace(namespace="krys::web::css"):
                writer.using_namespace_declarations(namespaces=["parse_property"])

                self._generate_property_parsing_cpp_property_parsing_functions(to=writer)

                for parsing_collection in self.all_property_parsing_collections:
                    self._generate_property_parsing_cpp_parse_longhand_property(
                        to=writer, parsing_collection=parsing_collection
                    )

                    self._generate_property_parsing_cpp_parse_shorthand_property(
                        to=writer, parsing_collection=parsing_collection
                    )

                    keyword_fast_path_eligible_property_consumers = [
                        consumer for consumer in parsing_collection.consumers if consumer.keyword_fast_path_generator
                    ]

                    self._generate_property_parsing_cpp_is_keyword_valid_for_property(
                        to=writer,
                        parsing_collection=parsing_collection,
                        keyword_fast_path_eligible_property_consumers=keyword_fast_path_eligible_property_consumers,
                    )

                    self._generate_property_parsing_cpp_is_keyword_fast_path_eligible_for_property(
                        to=writer,
                        parsing_collection=parsing_collection,
                        keyword_fast_path_eligible_property_consumers=keyword_fast_path_eligible_property_consumers,
                    )

    # MARK: - Helper generator functions for PropertyParsing.cpp

    def _generate_property_parsing_cpp_is_keyword_valid_for_property(
        self,
        *,
        to: Writer,
        parsing_collection,
        keyword_fast_path_eligible_property_consumers,
    ):
        if not keyword_fast_path_eligible_property_consumers:
            with to.function_block(
                signature=f"bool PropertyParsing::IsKeywordValidFor{parsing_collection.id}(PropertyId, ValueId, PropertyParserState &) noexcept"
            ):
                to.write(f"return false;")
            to.newline()
            return

        requires_state = any(
            property_consumer.keyword_fast_path_generator.requires_state
            for property_consumer in keyword_fast_path_eligible_property_consumers
        )

        self.generation_context.generate_property_id_switch_function(
            to=to,
            signature=f"bool PropertyParsing::IsKeywordValidFor{parsing_collection.id}(PropertyId id, ValueId keyword, PropertyParserState &{' state' if requires_state else ''}) noexcept",
            iterable=keyword_fast_path_eligible_property_consumers,
            mapping=lambda property_consumer: f"return {property_consumer.keyword_fast_path_generator.generate_call_string(keyword_string='keyword', state_string='state')};",
            default="return false;",
            mapping_to_property=lambda property_consumer: property_consumer.property,
        )
        to.newline()

    def _generate_property_parsing_cpp_is_keyword_fast_path_eligible_for_property(
        self,
        *,
        to: Writer,
        parsing_collection,
        keyword_fast_path_eligible_property_consumers,
    ):
        if not keyword_fast_path_eligible_property_consumers:
            with to.function_block(
                signature=f"bool PropertyParsing::IsKeywordFastPathEligible{parsing_collection.id}(PropertyId) noexcept"
            ):
                to.write(f"return false;")
            to.newline()
            return

        self.generation_context.generate_property_id_switch_function_bool(
            to=to,
            signature=f"bool PropertyParsing::IsKeywordFastPathEligible{parsing_collection.id}(PropertyId id) noexcept",
            iterable=keyword_fast_path_eligible_property_consumers,
            mapping_to_property=lambda property_consumer: property_consumer.property,
        )
        to.newline()

    def _generate_property_parsing_cpp_property_parsing_functions(self, *, to: Writer):
        # First generate definitions for all the keyword-only fast path predicate functions.
        for property_consumer in self.all_property_consumers:
            if property_consumer.keyword_fast_path_generator:
                property_consumer.keyword_fast_path_generator.generate_definition(to=to)

        # Then all the non-exported consume functions (these will be static functions).
        for property_consumer in self.all_property_consumers:
            if not property_consumer.property.codegen_properties.parser_exported:
                property_consumer.generate_definition(to=to)

        # And finally all the exported consume functions (these will be static members of the PropertyParsing struct).
        for property_consumer in self.all_property_consumers:
            if property_consumer.property.codegen_properties.parser_exported:
                property_consumer.generate_definition(to=to)

    def _generate_property_parsing_cpp_parse_longhand_property(self, *, to: Writer, parsing_collection):
        with to.function_block(
            signature=f"Maybe<Property> PropertyParsing::Parse{parsing_collection.id}{'Longhand' if parsing_collection.supports_shorthands else ''}(TokenRange &range, PropertyId id, PropertyParserState &state) noexcept"
        ):
            to.write(f"if (!IsExposed(id) && !IsInternal(id))")
            with to.block():
                to.write(
                    f"// Allow internal properties as we use them to parse several internal-only-shorthands (e.g. background-repeat),"
                )
                to.write(
                    f"// and to handle certain DOM-exposed values."
                )
                to.write(f"krys_debug_assert(false);")
                to.write("return {};")

            # Build up a list of pairs of (property, return-expression-to-use-for-property).

            PropertyReturnExpression = collections.namedtuple(
                "PropertyReturnExpression", ["property", "return_expression"]
            )
            property_and_return_expressions = []

            for consumer in parsing_collection.consumers:
                return_expression = consumer.generate_call_string(range_string="range", state_string="state")

                if return_expression is None:
                    continue

                property_and_return_expressions.append(PropertyReturnExpression(consumer.property, return_expression))

            # Take the list of pairs of (value, return-expression-to-use-for-value), and
            # group them by their 'return-expression' to avoid unnecessary duplication of
            # return statements.

            PropertiesReturnExpression = collections.namedtuple(
                "PropertiesReturnExpression", ["properties", "return_expression"]
            )

            property_and_return_expressions_sorted_by_expression = sorted(
                property_and_return_expressions, key=lambda x: x.return_expression
            )
            property_and_return_expressions_grouped_by_expression = []
            for return_expression, group in itertools.groupby(
                property_and_return_expressions_sorted_by_expression,
                lambda x: x.return_expression,
            ):
                properties = [property_and_return_expression.property for property_and_return_expression in group]
                property_and_return_expressions_grouped_by_expression.append(
                    PropertiesReturnExpression(properties, return_expression)
                )

            def _sort_by_first_property(a, b):
                return StyleProperties._sort_by_descending_priority_and_name(a.properties[0], b.properties[0])

            with to.switch_block(expr="id"):
                for group in sorted(
                    property_and_return_expressions_grouped_by_expression,
                    key=functools.cmp_to_key(_sort_by_first_property),
                ):
                    with to.multi_case_block(cases=[property.id for property in group.properties]):
                        to.write(f"return {group.return_expression};")

                with to.default_case_block():
                    to.write("return {};")
        to.newline()

    def _generate_property_parsing_cpp_parse_shorthand_property(self, *, to: Writer, parsing_collection):
        if not parsing_collection.supports_shorthands:
            return

        with to.function_block(
            signature=f"bool PropertyParsing::Parse{parsing_collection.id}Shorthand(TokenRange &range, PropertyId id, PropertyParserState &state, ShorthandResult &result) noexcept"
        ):
            to.write(f"krys_debug_assert(IsShorthand(id));")
            to.newline()

            with to.switch_block(expr="id"):
                for consumer in parsing_collection.consumers:
                    if not consumer.property.codegen_properties.longhands:
                        continue
                    if consumer.property.codegen_properties.skip_parser:
                        continue

                    with to.case_block(case=consumer.property.id):
                        if consumer.property.codegen_properties.parser_function:
                            to.write(
                                f"return {consumer.property.codegen_properties.parser_function}(range, state, {consumer.property.codegen_properties.parser_shorthand}(), result);"
                            )
                        elif consumer.property.codegen_properties.shorthand_parser_pattern:
                            to.write(
                                f"return parse_property::Consume{consumer.property.codegen_properties.shorthand_parser_pattern}Shorthand(range, state, {consumer.property.codegen_properties.parser_shorthand}(), result);"
                            )
                        else:
                            raise Exception(f"Shorthand property '{consumer.property}' has unknown parsing method.")

                with to.default_case_block():
                    to.write(f"return false;")
        to.newline()


class GenerateDescriptors:
    """Generates `DescriptorId.hpp`, `DescriptorId.cpp`, `Descriptors.hpp` and `Descriptors.cpp`"""

    def __init__(self, generation_context: GenerationContext):
        self.generation_context = generation_context
        self.descriptor_sets = generation_context.properties_and_descriptors.descriptors.descriptor_sets
        for descriptor in generation_context.properties_and_descriptors.descriptors.all:
            if not descriptor.codegen_properties.parser_function:
                raise Exception(f"'{descriptor}' needs a 'parser-function' that gives its typed value.")

    def generate(self):
        self._generate_descriptor_id_hpp()
        self._generate_descriptor_id_cpp()
        self._generate_descriptors_hpp()
        self._generate_descriptors_cpp()

    @property
    def all_descriptors(self):
        return [descriptor for set in self.descriptor_sets for descriptor in set.all]

    @staticmethod
    def _qualified_parser_function(descriptor):
        # The descriptors have a `Parse` of their own.
        function = descriptor.codegen_properties.parser_function
        return f"css::{function}" if function.startswith("Parse<") else f"parse_property::{function}"

    def _generate_descriptor_id_hpp(self):
        with open(self.generation_context.output_hpp_path("Krystal.Web/Css/Properties/DescriptorId.hpp"), "w") as output_file:
            writer = Writer(output_file)
            writer.hpp_prelude(
                generator_name=GENERATOR_NAME,
                headers=[
                    "Krystal.Core/Attributes.hpp",
                    "Krystal.Core/Numeric.hpp",
                    "Krystal.Web/Css/CSSOM/CSSOMString.hpp",
                ],
            )
            with writer.namespace(namespace="krys::web::css"):
                writer.write("/// @brief A descriptor of an at-rule. Descriptors of different at-rules are different, even if they share a name.")
                with writer.enum_class_block(name="DescriptorId"):
                    writer.enum_member(name="Invalid", value=0)
                    for descriptor in self.all_descriptors:
                        writer.enum_member(name=descriptor.id_without_scope)
                writer.newline()
                with writer.function_block(signature="consteval DescriptorId MaxEnumValue(DescriptorId) noexcept"):
                    writer.write(f"return {self.all_descriptors[-1].id};")
                writer.newline()
                writer.write("/// @brief The name @p id has in its at-rule.")
                writer.write("KRYS_NODISCARD CSSOMStringView ToString(DescriptorId id) noexcept;")

    def _generate_descriptor_id_cpp(self):
        with open(self.generation_context.output_cpp_path("Css/Properties/DescriptorId.cpp"), "w") as output_file:
            writer = Writer(output_file)
            writer.cpp_prelude(
                generator_name=GENERATOR_NAME,
                for_header="Krystal.Web/Css/Properties/DescriptorId.hpp",
                headers=[],
            )
            with writer.namespace(namespace="krys::web::css"):
                with writer.function_block(signature="CSSOMStringView ToString(DescriptorId id) noexcept"):
                    with writer.switch_block(expr="id"):
                        for descriptor in self.all_descriptors:
                            writer.write(f'case {descriptor.id}: return u8"{descriptor.name}";')
                        writer.write("case DescriptorId::Invalid: break;")
                    writer.write("return {};")

    def _generate_descriptors_hpp(self):
        with open(self.generation_context.output_hpp_path("Krystal.Web/Css/Properties/Descriptors.hpp"), "w") as output_file:
            writer = Writer(output_file)
            writer.hpp_prelude(
                generator_name=GENERATOR_NAME,
                headers=[
                    "Krystal.Core/Containers/SmallList.hpp",
                    "Krystal.Core/Types/Maybe.hpp",
                    "Krystal.Web/Css/CounterStyles/CounterStylesParsing.hpp",
                    "Krystal.Web/Css/CounterStyles/Specified/CounterStyleSystemDescriptor.hpp",
                    "Krystal.Web/Css/CounterStyles/Specified/CounterStyleRangeDescriptor.hpp",
                    "Krystal.Web/Css/CounterStyles/Specified/CounterStyleSymbols.hpp",
                    "Krystal.Web/Css/CounterStyles/Specified/CounterStyleNegative.hpp",
                    "Krystal.Web/Css/CounterStyles/Specified/CounterStylePad.hpp",
                    "Krystal.Web/Css/CounterStyles/Specified/CounterStyleFallback.hpp",
                    "Krystal.Web/Css/CounterStyles/Specified/CounterStyleSpeakAs.hpp",
                    "Krystal.Web/Css/CounterStyles/Specified/AdditiveSymbols.hpp",
                    "Krystal.Web/Css/Fonts/FontsParsing.hpp",
                    "Krystal.Web/Css/Fonts/Specified/FontDisplay.hpp",
                    "Krystal.Web/Css/Fonts/Specified/FontFaceWeight.hpp",
                    "Krystal.Web/Css/Fonts/Specified/FontFaceWidth.hpp",
                    "Krystal.Web/Css/Fonts/Specified/FontFaceStyle.hpp",
                    "Krystal.Web/Css/Fonts/Specified/FontSizeAdjustPercentage.hpp",
                    "Krystal.Web/Css/Fonts/Specified/FontPaletteFamilies.hpp",
                    "Krystal.Web/Css/Fonts/Specified/BasePalette.hpp",
                    "Krystal.Web/Css/Fonts/Specified/FontFaceSources.hpp",
                    "Krystal.Web/Css/Fonts/Specified/FontFamily.hpp",
                    "Krystal.Web/Css/Fonts/Specified/FontFeatureSettings.hpp",
                    "Krystal.Web/Css/Fonts/Specified/FontStyle.hpp",
                    "Krystal.Web/Css/Fonts/Specified/FontWeight.hpp",
                    "Krystal.Web/Css/Fonts/Specified/FontWidth.hpp",
                    "Krystal.Web/Css/Fonts/Specified/OverrideColors.hpp",
                    "Krystal.Web/Css/Fonts/Specified/UnicodeRanges.hpp",
                    "Krystal.Web/Css/PropertiesValuesApi/Specified/PropertySyntax.hpp",
                    "Krystal.Web/Css/PropertiesValuesApi/Specified/PropertyInherits.hpp",
                    "Krystal.Web/Css/Syntax/Parsing/Syntax.hpp",
                    "Krystal.Web/Css/Syntax/TokenRange.hpp",
                    "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp",
                    "Krystal.Web/Css/Values/Traits/Parse.hpp",
                    "Krystal.Web/Css/Properties/DescriptorId.hpp",
                    "Krystal.Web/Css/CSSOM/RuleType.hpp",
                ],
            )
            with writer.namespace(namespace="krys::web::css::specified"):
                for set in self.descriptor_sets:
                    writer.write(f"/// @brief The descriptors of an `{set.name}` rule, each null unless it's set.")
                    with writer.struct_block(name=set.struct_name):
                        writer.write(f"constexpr static RuleType Rule {{RuleType::{set.rule_type}}};")
                        writer.newline()
                        for descriptor in set.all:
                            parser = self._qualified_parser_function(descriptor)
                            writer.write(
                                f"decltype({parser}(std::declval<TokenRange &>(), std::declval<PropertyParserState &>())) {descriptor.member_name};"
                            )
                        writer.newline()
                        writer.write("/// @brief The descriptors that are set, in the order they're declared in.")
                        writer.write("SmallList<DescriptorId> Order;")
                        writer.newline()
                        writer.write(f"/// @brief The `{set.name}` descriptor called @p name, or `DescriptorId::Invalid`.")
                        writer.write("KRYS_NODISCARD static DescriptorId Find(CSSOMStringView name) noexcept;")
                        writer.newline()
                        writer.write("/// @brief Parses all of @p tokens as the value of @p id, setting its member but not `Order`.")
                        writer.write("/// @return Whether it parsed; if not, nothing changes.")
                        writer.write(
                            "KRYS_NODISCARD bool Parse(DescriptorId id, TokenRange tokens, PropertyParserState &state) noexcept;"
                        )
                        writer.newline()
                        writer.write("/// @brief Calls @p visitor with @p id's member of @p descriptors.")
                        writer.write("static void Visit(auto &descriptors, DescriptorId id, auto &&visitor) noexcept")
                        with writer.block():
                            with writer.switch_block(expr="id"):
                                for descriptor in set.all:
                                    writer.write(f"case {descriptor.id}: visitor(descriptors.{descriptor.member_name}); break;")
                                writer.write("default: break;")
                    writer.newline()

    def _generate_descriptors_cpp(self):
        with open(self.generation_context.output_cpp_path("Css/Properties/Descriptors.cpp"), "w") as output_file:
            writer = Writer(output_file)
            writer.cpp_prelude(
                generator_name=GENERATOR_NAME,
                for_header="Krystal.Web/Css/Properties/Descriptors.hpp",
                headers=[
                    "Krystal.Core/Strings/ASCII.hpp",
                    "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp",
                    "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp",
                ],
            )
            with writer.namespace(namespace="krys::web::css::specified"):
                writer.using_namespace_declarations(namespaces=["parse_property"])
                with writer.namespace(namespace=""):
                    writer.write("/// @brief Sets @p member to @p value, if it's one that took all of @p tokens.")
                    writer.write("template <typename T>")
                    writer.write("KRYS_NODISCARD bool SetParsed(Maybe<T> &member, Maybe<T> value, const TokenRange &tokens) noexcept")
                    with writer.block():
                        writer.write("if (!value || !tokens.IsAtEnd())")
                        with writer.block():
                            writer.write("return false;")
                        writer.write("member = krys::move(value);")
                        writer.write("return true;")
                writer.newline()

                for set in self.descriptor_sets:
                    with writer.function_block(
                        signature=f"DescriptorId {set.struct_name}::Find(CSSOMStringView name) noexcept"
                    ):
                        for descriptor in set.all:
                            writer.write(f'if (text::IsASCIICaselessEqual(name, u8"{descriptor.name}"))')
                            with writer.block():
                                writer.write(f"return {descriptor.id};")
                        writer.write("return DescriptorId::Invalid;")
                    writer.newline()

                    with writer.function_block(
                        signature=f"bool {set.struct_name}::Parse(DescriptorId id, TokenRange tokens, PropertyParserState &state) noexcept"
                    ):
                        with writer.switch_block(expr="id"):
                            for descriptor in set.all:
                                writer.write(
                                    f"case {descriptor.id}: return SetParsed({descriptor.member_name}, {self._qualified_parser_function(descriptor)}(tokens, state), tokens);"
                                )
                            writer.write("default: return false;")
                    writer.newline()


class GeneratePropertyShorthandFunctions:
    """Generates `PropertyShorthandFunctions.hpp` and `PropertyShorthandFunctions.cpp`."""

    def __init__(self, generation_context: GenerationContext):
        self.generation_context = generation_context

    @property
    def style_properties(self):
        return self.generation_context.properties_and_descriptors.style_properties

    def generate(self):
        self._generate_style_property_shorthand_functions_hpp()
        self._generate_style_property_shorthand_functions_cpp()

    def _generate_style_property_shorthand_functions_hpp(self):
        with open(
            self.generation_context.output_hpp_path("Krystal.Web/Css/Properties/PropertyShorthandFunctions.hpp"),
            "w",
        ) as output_file:
            writer = Writer(output_file)
            writer.hpp_prelude(
                generator_name=GENERATOR_NAME,
                headers=[
                    "Krystal.Web/Css/Properties/PropertyId.hpp",
                    "Krystal.Core/Attributes.hpp",
                    "Krystal.Core/Numeric.hpp",
                ],
            )

            with writer.namespace(namespace="krys::web::css"):
                writer.forward_declarations(classes=["PropertyShorthand"])
                for property in self.style_properties.all_shorthands:
                    writer.write(f"KRYS_NODISCARD PropertyShorthand {property.id_without_prefix}Shorthand() noexcept;")

                writer.newline()
                writer.write("/// @brief The most shorthands any longhand belongs to.")
                writer.write(f"constexpr size_t MaxShorthandsForLonghand = {self._max_shorthands_for_longhand()}uz;")
                writer.newline()
                writer.write("/// @brief The most longhands of any shorthand but `all`.")
                max_length = max(
                    len(p.codegen_properties.longhands) for p in self.style_properties.all_shorthands if p.name != "all"
                )
                writer.write(f"constexpr size_t MaxShorthandLength = {max_length}uz;")

    def _max_shorthands_for_longhand(self):
        # Counted as _generate_style_property_shorthand_functions_accessors maps longhands to shorthands.
        counts = {}
        for property in self.style_properties.all_shorthands:
            for longhand in property.codegen_properties.longhands:
                if longhand.name == "all":
                    targets = [
                        p for p in self.style_properties.all_non_shorthands if p.codegen_properties.affected_by_all
                    ]
                else:
                    targets = [longhand]
                for target in targets:
                    counts[target.name] = counts.get(target.name, 0) + 1
        return max(counts.values())

    def _generate_style_property_shorthand_functions_cpp(self):
        with open(self.generation_context.output_cpp_path("Css/Properties/PropertyShorthandFunctions.cpp"), "w") as output_file:
            writer = Writer(output_file)
            writer.cpp_prelude(
                generator_name=GENERATOR_NAME,
                for_header="Krystal.Web/Css/Properties/PropertyShorthandFunctions.hpp",
                headers=[
                    "Krystal.Web/Css/Cascade/PropertyShorthand.hpp",
                    "Krystal.Core/Containers/Array.hpp",
                ],
            )

            with writer.namespace(namespace="krys::web::css"):
                longhand_to_shorthands = {}
                shorthand_to_longhand_count = {}

                self._generate_style_property_shorthand_functions_accessors(
                    to=writer,
                    longhand_to_shorthands=longhand_to_shorthands,
                    shorthand_to_longhand_count=shorthand_to_longhand_count,
                )

                self.generation_context.generate_property_id_switch_function(
                    to=writer,
                    signature="PropertyShorthand ShorthandForProperty(PropertyId id) noexcept",
                    iterable=self.style_properties.all_shorthands,
                    mapping=lambda p: f"return {p.id_without_prefix}Shorthand();",
                    default="return {};",
                )

                self._generate_style_property_shorthand_functions_matching_shorthands_for_longhand(
                    to=writer,
                    longhand_to_shorthands=longhand_to_shorthands,
                    shorthand_to_longhand_count=shorthand_to_longhand_count,
                )

    def _generate_style_property_shorthand_functions_accessors(
        self, *, to: Writer, longhand_to_shorthands, shorthand_to_longhand_count
    ):

        for property in self.style_properties.all_shorthands:
            property_ids = []
            shorthand_to_longhand_count[property] = 0
            assert property.codegen_properties.longhands

            for longhand in property.codegen_properties.longhands:
                assert (
                    type(longhand) is StyleProperty
                ), f"Shorthand property '{property.name}' has a non-StyleProperty longhand '{longhand}'."

                if longhand.name == "all":
                    for inner_property in self.style_properties.all_non_shorthands:
                        if not inner_property.codegen_properties.affected_by_all:
                            continue

                        longhand_to_shorthands.setdefault(inner_property, [])
                        longhand_to_shorthands[inner_property].append(property)
                        shorthand_to_longhand_count[property] += 1
                        property_ids.append(inner_property.id)
                else:
                    longhand_to_shorthands.setdefault(longhand, [])
                    longhand_to_shorthands[longhand].append(property)
                    shorthand_to_longhand_count[property] += 1
                    property_ids.append(longhand.id)
                    
            with to.function_block(
                signature=f"PropertyShorthand {property.id_without_prefix}Shorthand() noexcept"
            ):
                to.write(
                    f"constexpr static Array<PropertyId, {len(property_ids)}uz> properties = {{{{"
                )
                with to.indent():
                    for id in property_ids:
                        to.write(f"{id},")
                to.write("}};")
                to.newline()
                to.write(f"return PropertyShorthand {{{property.id}, Span<const PropertyId, {len(property_ids)}uz>(properties)}};")

            to.newline()

    def _generate_style_property_shorthand_functions_matching_shorthands_for_longhand(
        self, *, to: Writer, longhand_to_shorthands, shorthand_to_longhand_count
    ):
        with to.function_block(signature="PropertyShorthandList MatchingShorthandsForLonghand(PropertyId id) noexcept"):
            with to.switch_block(expr="id"):
                vector_to_longhands = {}

                # https://drafts.csswg.org/cssom/#concept-shorthands-preferred-order
                def preferred_order_for_shorthands(x):
                    return (
                        -shorthand_to_longhand_count[x],
                        x.name.startswith("-"),
                        not x.name.startswith("-webkit-"),
                        x.name,
                    )

                for longhand, shorthands in sorted(list(longhand_to_shorthands.items()), key=lambda item: item[0].name):
                    shorthand_calls = [
                        f"{p.id_without_prefix}Shorthand()"
                        for p in sorted(shorthands, key=preferred_order_for_shorthands)
                    ]
                    vector = f"PropertyShorthandList {{{ ', '.join(shorthand_calls) }}}"
                    vector_to_longhands.setdefault(vector, [])
                    vector_to_longhands[vector].append(longhand)

                for vector, longhands in sorted(list(vector_to_longhands.items()), key=lambda item: item[0]):
                    with to.multi_case_block(cases=[longhand.id for longhand in longhands]):
                        to.write(f"return {vector};")

                with to.default_case_block():
                    to.write("return {};")


# Generates `Krystal.Web/Css/Cascade/Builder/StyleBuilderLonghandTraits.hpp`.
class GenerateStyleBuilderLonghandTraits:
    def __init__(self, generation_context: GenerationContext):
        self.generation_context = generation_context

    @property
    def style_properties(self):
        return self.generation_context.properties_and_descriptors.style_properties

    def generate(self):
        with open(
            self.generation_context.output_hpp_path("Krystal.Web/Css/Cascade/Builder/StyleBuilderLonghandTraits.hpp"), "w"
        ) as output_file:
            writer = Writer(output_file)
            writer.hpp_prelude(
                generator_name=GENERATOR_NAME,
                headers=[
                    "Krystal.Web/Css/Cascade/Builder/StyleBuilderCustom.hpp",
                    "Krystal.Web/Css/Cascade/Builder/StyleBuilderLonghands.hpp",
                    "Krystal.Web/Css/Cascade/Builder/StyleBuilderState.hpp",
                    "Krystal.Web/Css/Cascade/Builder/StyleBuilderStateInlines.hpp",
                    "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+InitialInlines.hpp",
                    "Krystal.Web/Css/Properties/PropertyId.hpp",
                    "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp",
                    "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp",
                ],
            )

            with writer.namespace(namespace="krys::web::css"):
                self._write_trait(writer, "PropertyId::Invalid", "UnappliedLonghand", [])
                self._write_trait(writer, "PropertyId::Custom", "UnexpectedLonghand", [])
                for property in self.style_properties.all:
                    base, members = self._trait(property)
                    self._write_trait(writer, property.id, base, members)

    def _write_trait(self, to: Writer, id, base, members):
        to.write("template <>")
        to.write(f"struct StyleBuilderLonghand<{id}> : {base}")
        to.write("{")
        with to.indent():
            for member in members:
                to.write(member)
        to.write("};")
        to.newline()

    @staticmethod
    def _custom_function(kind, property):
        return f"&StyleBuilderCustom::Apply{kind}{property.id_without_prefix}"

    def _trait(self, property):
        codegen = property.codegen_properties
        if codegen.longhands:
            return "UnexpectedLonghand", []
        if codegen.skip_style_builder:
            return "UnappliedLonghand", []
        if codegen.is_logical:
            raise Exception(f"Property '{property.name}' is logical but doesn't have skip-style-builder.")

        custom = {kind for kind in codegen.style_builder_custom if kind}
        if custom == {"Initial", "Inherit", "Value"}:
            functions = ", ".join(self._custom_function(kind, property) for kind in ("Initial", "Inherit", "Value"))
            return f"CustomLonghand<{functions}>", []

        initial = f"&css::computed::{codegen.computed_style_initial}"
        if codegen.coordinated_value_list_property:
            base = (
                f"CoordinatedListLonghand<css::{property.id}, {codegen.coordinated_value_list_property_item_type}, "
                f"{property.type_name_for_coordinated_value_list}, &ComputedStyle::{property.method_name_for_ensure_coordinated_value_list}, "
                f"&ComputedStyle::{property.method_name_for_get_coordinated_value_list}>"
            )
        elif codegen.font_property:
            setter = codegen.font_description_setter.replace("set", "SetFontDescription", 1)
            base = f"FontLonghand<{codegen.computed_style_type}, &ComputedStyle::{codegen.computed_style_getter}, &StyleBuilderState::{setter}, {initial}>"
        else:
            base = f"StoredLonghand<{codegen.computed_style_type}, &ComputedStyle::{codegen.computed_style_getter}, &ComputedStyle::{codegen.computed_style_setter}, {initial}>"

        members = []
        if codegen.computed_style_has_explicitly_set_storage_path:
            name = codegen.computed_style_name_for_methods
            members.append(f"constexpr static auto HasExplicitlySet = &ComputedStyle::HasExplicitlySet{name};")
            members.append(f"constexpr static auto SetHasExplicitlySet = &ComputedStyle::SetHasExplicitlySet{name};")
            # An inherited property's flag isn't reset or copied: only a value sets it.
            members.append(f"constexpr static bool ExplicitlySetOnlyByValues = {'true' if property.inherited else 'false'};")
        if codegen.fast_path_inherited:
            members.append("constexpr static bool DisallowsFastPathInheritance = true;")
        for kind in ("Initial", "Inherit", "Value"):
            if kind in custom:
                members.append(f"constexpr static auto CustomApply{kind} = {self._custom_function(kind, property)};")
        return base, members


# Generates `Css/CSSOM/Extractor/ComputedStyleExtractorGenerated.cpp`.
class GenerateStyleExtractorGenerated:
    def __init__(self, generation_context: GenerationContext):
        self.generation_context = generation_context

    def generate(self):
        self.generate_style_extractor_generated_cpp()

    @property
    def properties_and_descriptors(self):
        return self.generation_context.properties_and_descriptors

    @property
    def style_properties(self):
        return self.generation_context.properties_and_descriptors.style_properties

    # MARK: - Helper generator functions for ComputedStyleExtractorGenerated.cpp

    @staticmethod
    def wrap_in_serialiser(property, value):
        return f"css::Serialise(builder, {value}, extractorState.Style)"

    def _write_function(self, to: Writer, signature: str, write_body):
        to.write(signature)
        to.write("{")
        with to.indent():
            write_body()
        to.write("}")

    # Animation property getters.

    def _generate_coordinated_value_list_property_value_serialisation_getter(self, to: Writer, property):
        to.write(
            f"auto mapper = [](auto &extractorState, auto &builder, const auto &value, const Maybe<{property.type_name_for_coordinated_value_list}::value_type> &, const auto &)"
        )
        to.write("{")
        with to.indent():
            to.write(f"{GenerateStyleExtractorGenerated.wrap_in_serialiser(property, 'value')};")
        to.write("};")
        to.write(
            f"ExtractCoordinatedValueListSerialisation<css::{property.id}>(extractorState, builder, extractorState.Style.{property.method_name_for_get_coordinated_value_list}(), mapper);"
        )

    # All other property value getters.

    def _generate_property_value_serialisation_getter(self, to: Writer, property):
        to.write(
            f"{GenerateStyleExtractorGenerated.wrap_in_serialiser(property, f'extractorState.Style.{property.codegen_properties.computed_style_getter}()')};"
        )

    # Shorthand property value getter.

    def _generate_style_extractor_generated_cpp_shorthand_value_serialisation_extractor(
        self, to: Writer, property: StyleProperty
    ):
        pattern = property.codegen_properties.shorthand_style_extractor_pattern
        self._write_function(
            to,
            f"static void Extract{property.id_without_prefix}ShorthandSerialisation(ComputedStyleExtractorState &extractorState, StringBuilder &builder) noexcept",
            lambda: to.write(
                f"Extract{pattern}ShorthandSerialisation(extractorState, builder, css::{property.id_without_prefix}Shorthand());"
            ),
        )

    # Longhand property value getter.

    def _generate_style_extractor_generated_cpp_value_serialisation_extractor(
        self, to: Writer, property: StyleProperty
    ):
        def body():
            if property.codegen_properties.coordinated_value_list_property:
                self._generate_coordinated_value_list_property_value_serialisation_getter(to, property)
            else:
                self._generate_property_value_serialisation_getter(to, property)

        self._write_function(
            to,
            f"static void Extract{property.id_without_prefix}Serialisation(ComputedStyleExtractorState &extractorState, StringBuilder &builder) noexcept",
            body,
        )

    def _generate_style_extractor_generated_cpp_extractor_functions_class(self, *, to: Writer):
        to.write("class ExtractorFunctions")
        to.write("{")
        to.write("public:")

        with to.indent():
            for property in self.properties_and_descriptors.style_properties.all:
                if property.codegen_properties.internal_only:
                    continue
                if property.codegen_properties.skip_style_extractor:
                    continue
                if property.codegen_properties.style_extractor_custom:
                    continue
                if property.codegen_properties.is_logical:
                    continue
                if property.codegen_properties.longhands:
                    if not property.codegen_properties.shorthand_style_extractor_pattern:
                        continue
                    self._generate_style_extractor_generated_cpp_shorthand_value_serialisation_extractor(to, property)
                else:
                    self._generate_style_extractor_generated_cpp_value_serialisation_extractor(to, property)

        to.write("};")

    @staticmethod
    def _scope_for_function(property):
        if property.codegen_properties.style_extractor_custom:
            return "ComputedStyleExtractorCustom"
        if property.codegen_properties.longhands and not property.codegen_properties.shorthand_style_extractor_pattern:
            return "ComputedStyleExtractorCustom"
        return "ExtractorFunctions"

    def _generate_dispatch(self, *, to: Writer, signature: str, skipped: str, logical: list[str], shorthand, longhand, after: list[str]):
        to.write(signature)
        to.write("{")
        with to.indent():
            to.write("switch (id)")
            to.write("{")
            with to.indent():
                to.write("case css::PropertyId::Invalid:")
                with to.indent():
                    to.write("break;")
                to.write("case css::PropertyId::Custom:")
                with to.indent():
                    to.write('krys_debug_assert_msg(false, "custom properties are extracted by name");')
                    to.write("break;")

                for property in self.properties_and_descriptors.style_properties.all:
                    to.write(f"case css::{property.id}:")
                    with to.indent():
                        if property.codegen_properties.internal_only:
                            to.write("// Skipped - Internal only")
                            to.write(skipped)
                        elif property.codegen_properties.skip_style_extractor:
                            to.write("// Skipped - Not computable")
                            to.write(skipped)
                        elif (
                            property.codegen_properties.is_logical
                            and not property.codegen_properties.style_extractor_custom
                        ):
                            to.write("// Logical properties are handled by recursing using the direction resolved property.")
                            for line in logical:
                                to.write(line)
                        elif property.codegen_properties.longhands:
                            to.write("krys_debug_assert(css::IsShorthand(id));")
                            for line in shorthand(self._scope_for_function(property), property):
                                to.write(line)
                        else:
                            for line in longhand(self._scope_for_function(property), property):
                                to.write(line)
            to.write("}")
            to.write('krys_debug_assert_msg(false, "unknown property");')
            for line in after:
                to.write(line)
        to.write("}")
        to.newline()

    # Property serialisation dispatch.

    def _generate_style_extractor_generated_cpp_extractor_generated_extract_serialisation(self, *, to: Writer):
        self._generate_dispatch(
            to=to,
            signature="void ComputedStyleExtractorGenerated::ExtractValueSerialisation(ComputedStyleExtractorState &extractorState, StringBuilder &builder, css::PropertyId id) noexcept",
            skipped="return;",
            logical=[
                "ExtractValueSerialisation(extractorState, builder, css::ResolveDirectionAwareProperty(id, extractorState.Style.GetWritingMode()));",
                "return;",
            ],
            shorthand=lambda scope, property: [
                f"{scope}::Extract{property.id_without_prefix}ShorthandSerialisation(extractorState, builder);",
                "return;",
            ],
            longhand=lambda scope, property: [
                f"{scope}::Extract{property.id_without_prefix}Serialisation(extractorState, builder);",
                "return;",
            ],
            after=[],
        )

    def generate_style_extractor_generated_cpp(self):
        with open(self.generation_context.output_cpp_path("Css/CSSOM/Extractor/ComputedStyleExtractorGenerated.cpp"), "w") as output_file:
            writer = Writer(output_file)

            writer.cpp_prelude(
                generator_name=GENERATOR_NAME,
                for_header="Krystal.Web/Css/CSSOM/Extractor/ComputedStyleExtractorGenerated.hpp",
                headers=[
                    "Krystal.Web/Css/CSSOM/Property.hpp",
                    "Krystal.Web/Css/Properties/PropertyId.hpp",
                    "Krystal.Web/Css/Properties/PropertyShorthandFunctions.hpp",
                    "Krystal.Colour/ColourSerialisation.hpp",
                    "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp",
                    "Krystal.Web/Css/CSSOM/Extractor/ComputedStyleExtractorCustom.hpp",
                    "Krystal.Web/Css/CSSOM/Extractor/ComputedStyleExtractorState.hpp",
                ],
            )

            # One case per property, so neighbouring cases often share a body.
            writer.write("// NOLINTBEGIN(bugprone-branch-clone)")
            with writer.namespace(namespace="krys::web::css"):
                self._generate_style_extractor_generated_cpp_extractor_functions_class(to=writer)
                self._generate_style_extractor_generated_cpp_extractor_generated_extract_serialisation(to=writer)
            writer.write("// NOLINTEND(bugprone-branch-clone)")


# Generates `StyleInterpolationWrapperMap.h` and `StyleInterpolationWrapperMap.cpp`.
class GenerateStyleInterpolationWrapperMap:
    def __init__(self, generation_context: GenerationContext):
        self.generation_context = generation_context

    def generate(self):
        self.generate_css_property_animation_wrapper_map_h()
        self.generate_css_property_animation_wrapper_map_cpp()

    @property
    def properties_and_descriptors(self):
        return self.generation_context.properties_and_descriptors

    @property
    def properties(self):
        return self.generation_context.properties_and_descriptors.style_properties

    def generate_css_property_animation_wrapper_map_h(self):
        with open(
            self.generation_context.output_hpp_path("Krystal.Web/Css/Values/Interpolation/InterpolationWrapperMap.hpp"),
            "w",
        ) as output_file:
            writer = Writer(output_file)

            writer.hpp_prelude(
                generator_name=GENERATOR_NAME,
                headers=[
                    "Krystal.Web/Css/Properties/PropertyId.hpp",
                    "Krystal.Core/Containers/Array.hpp",
                    "Krystal.Core/Memory/NeverDestroyed.hpp",
                ],
            )

            with writer.namespace(namespace="krys::web::css::lerp"):
                writer.forward_declarations(classes=["WrapperBase"])
                self._generate_css_property_animation_wrapper_map_h_wrapper_map_declaration(to=writer)

    def generate_css_property_animation_wrapper_map_cpp(self):
        with open(self.generation_context.output_cpp_path("Css/Values/Interpolation/InterpolationWrapperMap.cpp"), "w") as output_file:
            writer = Writer(output_file)

            writer.cpp_prelude(
                generator_name=GENERATOR_NAME,
                for_header="Krystal.Web/Css/Values/Interpolation/InterpolationWrapperMap.hpp",
                headers=[
                    "Krystal.Web/Css/Cascade/PropertyShorthand.hpp",
                    "Krystal.Core/Containers/List.hpp",
                ],
            )

            writer.write("#define KRYS_STYLE_INTERPOLATION_GENERATED_INCLUDE_TRAP 1")
            writer.write('#include "Krystal.Web/Css/Values/Interpolation/InterpolationWrappers.hpp"')
            writer.write("#undef KRYS_STYLE_INTERPOLATION_GENERATED_INCLUDE_TRAP")

            with writer.namespace(namespace="krys::web::css::lerp"):
                self._generate_css_property_animation_wrapper_map_cpp_constructor(to=writer)

    # MARK: - Helper generator functions for StyleInterpolationWrapperMap.h

    def _generate_css_property_animation_wrapper_map_h_wrapper_map_declaration(self, *, to):
        to.write_block("""\
            /// @brief The interpolation wrapper of each animatable property.
            class WrapperMap final
            {
              friend class NeverDestroyed<WrapperMap>;

            private:
              Array<WrapperBase *, css::TotalPropertyIdValues> _wrappers;

              WrapperMap() noexcept;

            public:
              KRYS_NODISCARD static WrapperMap &Singleton() noexcept
              {
                static NeverDestroyed<WrapperMap> map;
                return *map;
              }

              /// @brief The wrapper of @p id, or null if it isn't animatable.
              KRYS_NODISCARD WrapperBase *GetWrapper(css::PropertyId id) const noexcept
              {
                auto index = static_cast<size_t>(id);
                if (index >= css::TotalPropertyIdValues)
                {
                  return nullptr;
                }
                return _wrappers[index];
              }
            };""")

        to.newline()

    # MARK: - Helper generator functions for StyleInterpolationWrapperMap.cpp

    def _generate_css_property_animation_wrapper_map_cpp_longhand_wrapper_construction(self, property):
        # Compute animation wrapper type.
        if property.codegen_properties.animation_wrapper is not None:
            property_wrapper_type = property.codegen_properties.animation_wrapper
        elif (
            property.animation_type == "by computed value"
            or property.animation_type == "repeatable list"
            or property.animation_type == "see prose"
        ):
            if property.codegen_properties.coordinated_value_list_property:
                property_wrapper_type = "CoordinatedValueListPropertyWrapper"
            else:
                property_wrapper_type = "StyleTypeWrapper"
        elif property.animation_type == "discrete":
            if property.codegen_properties.coordinated_value_list_property:
                property_wrapper_type = "DiscreteCoordinatedValueListPropertyWrapper"
            else:
                property_wrapper_type = "DiscreteWrapper"
        else:
            raise Exception(f"'{property.name}' animation wrapper type is not defined")

        # Compute animation wrapper constructor parameters.
        if property.codegen_properties.animation_wrapper_requires_override_parameters is not None:
            property_wrapper_parameters = property.codegen_properties.animation_wrapper_requires_override_parameters
        else:
            # Add PropertyId
            property_wrapper_parameters = [f"css::{property.id}"]

            # Compute style class.
            style_type = "css::ComputedStyle"
            name_for_methods = property.codegen_properties.computed_style_name_for_methods
            getter = property.codegen_properties.computed_style_getter
            setter = property.codegen_properties.computed_style_setter

            if property.codegen_properties.coordinated_value_list_property and property_wrapper_type is not None:
                list_type = property.type_name_for_coordinated_value_list
                if "::" not in list_type:
                    list_type = f"css::{list_type}"
                property_wrapper_parameters = [
                    f"&{style_type}::{property.method_name_for_get_coordinated_value_list}",
                    f"&{style_type}::{property.method_name_for_ensure_coordinated_value_list}",
                ]
                property_wrapper_type = f"{property_wrapper_type}<css::{property.id}, {list_type}>"
            else:
                # Add getter
                if property.codegen_properties.animation_wrapper_requires_getter is not None:
                    property_wrapper_parameters += [
                        f"&{style_type}::{property.codegen_properties.animation_wrapper_requires_getter}"
                    ]
                else:
                    property_wrapper_parameters += [f"&{style_type}::{getter}"]

                # Add setter
                if property.codegen_properties.animation_wrapper_requires_setter is not None:
                    property_wrapper_parameters += [
                        f"&{style_type}::{property.codegen_properties.animation_wrapper_requires_setter}"
                    ]
                else:
                    property_wrapper_parameters += [f"&{style_type}::{setter}"]


        return f"new {property_wrapper_type}({', '.join(property_wrapper_parameters)})"

    def _shorthand_contains_animatable_longhands(self, property, animatable_longhands):
        for longhand in property.codegen_properties.longhands:
            if longhand in animatable_longhands:
                return True
            if longhand.codegen_properties.is_logical:
                name = longhand.codegen_properties.logical_property_group.name
                physical_properties = self.properties_and_descriptors.style_properties.logical_property_groups[name][
                    "physical"
                ]
                return any(p in animatable_longhands for p in physical_properties.values())
        return False

    def _generate_css_property_animation_wrapper_map_cpp_constructor(self, *, to):
        to.write_block("""\
            namespace
            {
              KRYS_NODISCARD WrapperBase *MakeShorthandWrapper(css::PropertyId id,
                                                               const Array<WrapperBase *, css::TotalPropertyIdValues> &wrappers) noexcept
              {
                auto shorthand = css::ShorthandForProperty(id);
                krys_debug_assert(!shorthand.Properties().empty());

                List<WrapperBase *> longhandWrappers;
                for (auto longhand : shorthand)
                {
                  if (auto *wrapper = wrappers[static_cast<size_t>(longhand)])
                  {
                    longhandWrappers.push_back(wrapper);
                  }
                }

                return new ShorthandWrapper(id, krys::move(longhandWrappers));
              }
            }
            """)

        to.write("WrapperMap::WrapperMap() noexcept")

        with to.indent():
            animatable_longhands = set()
            animatable_shorthands = set()

            to.write(": _wrappers {")

            with to.indent():
                to.write(f"nullptr, // PropertyId::Invalid")
                to.write(f"nullptr, // PropertyId::Custom")

                for property in self.properties_and_descriptors.style_properties.all:
                    if not property.codegen_properties.longhands:
                        # Don't include logical properties.
                        if property.codegen_properties.is_logical:  # type: ignore
                            to.write(f"nullptr, // {property.id} - logical, handled via resolution to physical")
                            continue
                        # Don't include not animatable properties.
                        if not property.is_animatable:  # type: ignore
                            to.write(f"nullptr, // {property.id} - {property.animation_type}")  # type: ignore
                            continue

                        construction = (
                            self._generate_css_property_animation_wrapper_map_cpp_longhand_wrapper_construction(
                                property
                            )
                        )
                        to.write(f"{construction}, // {property.id}")
                        animatable_longhands.add(property)
                    else:
                        if property.name == "all" or self._shorthand_contains_animatable_longhands(
                            property, animatable_longhands
                        ):
                            to.write(f"nullptr, // {property.id} - shorthand, will perform fix-up below")
                            animatable_shorthands.add(property)
                        else:
                            to.write(
                                f"nullptr, // {property.id} - not animatable (shorthand, has no animatable longhands)"
                            )
            to.write("}")

        to.write("{")

        with to.indent():
            to.write("// Build animatable shorthand wrappers from longhand wrappers initialized above.")
            to.newline()
            for property in self.properties_and_descriptors.style_properties.all:
                if property in animatable_shorthands:
                    to.write(
                        f"_wrappers[static_cast<size_t>(css::{property.id})] = MakeShorthandWrapper(css::{property.id}, _wrappers);"
                    )

        to.write("}")
        to.newline()


# Generates the computed style's storage groups: a ref-counted struct for each "data" node of the storage model
# (`computed-style-storage-path`) on GENERATED_STORAGE_GROUPS, with a nested plain struct for each "struct" node in it.
class GenerateComputedStyleStorage:
    # The data nodes generated so far, by storage path, with their type names. The others are still written by hand.
    # FIXME: Generate every group, then drop this list.
    GENERATED_STORAGE_GROUPS = {
        "_nonInheritedData/MiscData/MultiCol": "StyleMultiColData",
        "_nonInheritedData/MiscData/Transform": "StyleTransformData",
        "_nonInheritedData/BoxData": "StyleBoxData",
        "_nonInheritedData/BackgroundData": "StyleBackgroundData",
        "_nonInheritedData/SurroundData": "StyleSurroundData",
        "_nonInheritedData/RareData": "StyleRareNonInheritedData",
        "_rareInheritedData": "StyleRareInheritedData",
        "_inheritedData": "StyleInheritedData",
        "_svgStyle": "SVGRenderStyle",
        "_svgStyle/FillData": "StyleFillData",
        "_svgStyle/StrokeData": "StyleStrokeData",
        "_svgStyle/InheritedResourceData": "StyleInheritedResourceData",
        "_svgStyle/StopData": "StyleStopData",
        "_svgStyle/MiscData": "StyleMiscData",
        "_svgStyle/LayoutData": "StyleLayoutData",
    }

    # The structs of the style itself, by storage path, with their type names: bit-fields copied with it.
    GENERATED_FLAG_STRUCTS = {
        "_nonInheritedFlags": "ComputedStyleNonInheritedFlags",
        "_inheritedFlags": "ComputedStyleInheritedFlags",
    }

    # The properties stored by an extra member rather than one of their own.
    CUSTOM_STORED_PROPERTIES = {"cursor", "direction", "text-orientation", "writing-mode"}

    # The groups whose children are each inherited or not, by storage path. These can compare, inherit and copy
    # either half.
    STORAGE_INHERITANCE_SPLIT = {"_svgStyle"}

    # The groups that can inherit their "fast-path-inherited" properties alone, by storage path: when a parent's
    # other members are the same as a child's, the child copies just those.
    STORAGE_FAST_PATH = {"_inheritedData"}

    # A member of a group that isn't a property. Without a header, the type's own is looked up; with bits, it's a
    # bit-field.
    class ExtraMember(NamedTuple):
        type: str
        name: str
        initial: str
        header: str | None = None
        bits: int | str | None = None
        # Whether it's the state of the element rather than style, which copying the style of another leaves.
        state: bool = False

    # The members of groups that aren't properties, by storage path: values the style adjuster or the cascade works
    # out, which rendering reads with the properties.
    STORAGE_EXTRA_MEMBERS = {
        "_nonInheritedFlags": [
            ExtraMember(
                "uint8",
                "OriginalDisplay",
                "ToUnderlying(css::computed::InitialDisplay())",
                None,
                "EnumBitWidth<css::computed::Display>",
            ),
            ExtraMember("bool", "UsesViewportUnits", "false", None, 1),
            ExtraMember("bool", "UsesContainerUnits", "false", None, 1),
            ExtraMember("bool", "UsesTreeCountingFunctions", "false", None, 1),
            # Explicitly inherits a property that isn't inherited.
            ExtraMember("bool", "HasExplicitlyInheritedProperties", "false", None, 1),
            ExtraMember("bool", "DisallowsFastPathInheritance", "false", None, 1),
            ExtraMember("bool", "EmptyState", "false", None, 1, True),
            ExtraMember("bool", "FirstChildState", "false", None, 1, True),
            ExtraMember("bool", "LastChildState", "false", None, 1, True),
            ExtraMember("bool", "IsLink", "false", None, 1, True),
            # The pseudo-element type plus one, or 0 for none.
            ExtraMember(
                "uint8",
                "PseudoElementType",
                "0",
                "Krystal.Web/Css/Pseudo/PseudoElementType.hpp",
                "EnumBitWidth<css::PseudoElementType> + 1",
                True,
            ),
            # Raw `EnumSet<css::PseudoElementType>`: the pseudo-elements that have styles.
            ExtraMember(
                "uint16",
                "PseudoBits",
                "0",
                "Krystal.Web/Css/Pseudo/PseudoElementType.hpp",
                "ToUnderlying(MaxEnumValue(css::PseudoElementType {})) + 1",
                True,
            ),
        ],
        "_inheritedFlags": [
            # Stores `writing-mode`, `direction` and `text-orientation`.
            ExtraMember(
                "WritingMode",
                "WritingMode",
                "css::computed::InitialWritingMode(), css::computed::InitialDirection(), "
                "css::computed::InitialTextOrientation()",
                "Krystal.Web/Text/WritingMode.hpp",
            ),
            # The keyword of `cursor`, whose images are stored with the rare inherited data.
            ExtraMember(
                "uint8",
                "CursorType",
                "ToUnderlying(css::computed::InitialCursor().Predefined)",
                "Krystal.Web/Css/UI/Computed/CursorType.hpp",
                "EnumBitWidth<css::computed::CursorType>",
            ),
        ],
        "_nonInheritedData/BoxData": [
            ExtraMember("css::computed::ZIndex", "UsedZIndex", "css::ComputedStyle::InitialUsedZIndex()"),
        ],
        "_nonInheritedData/RareData": [
            ExtraMember(
                "DataRef<css::computed::CustomPropertyMap>",
                "CustomProperties",
                "css::computed::CustomPropertyMap::Create()",
                "Krystal.Web/Css/Variables/Computed/CustomPropertyMap.hpp",
            ),
            ExtraMember(
                "HashSet<CSSOMStringAtom>",
                "CustomPaintWatchedProperties",
                "",
                "Krystal.Core/Containers/HashSet.hpp",
            ),
            ExtraMember("css::computed::ScrollTimelines", "ScrollTimelines", ""),
            ExtraMember("css::computed::ViewTimelines", "ViewTimelines", ""),
            ExtraMember("CSSOMStringAtom", "PseudoElementNameArgument", "null", "Krystal.Web/Css/CSSOM/CSSOMString.hpp"),
            ExtraMember("Maybe<size_t>", "UsedPositionOptionIndex", "null", "Krystal.Core/Types/Maybe.hpp"),
            # Raw `EnumSet<BoxAxis>`.
            ExtraMember("uint8", "AnchorFunctionScrollCompensatedAxes", "0", "Krystal.Core/Enum.hpp", 2),
            # The used `transform-style` is flat because of a grouping property.
            ExtraMember("bool", "TransformStyleForcedToFlat", "false", "Krystal.Core/Enum.hpp", 1),
            ExtraMember("bool", "NativeAppearanceDisabled", "false", "Krystal.Core/Enum.hpp", 1),
            ExtraMember("bool", "UsesAnchorFunctions", "false", "Krystal.Core/Enum.hpp", 1),
            ExtraMember("bool", "IsPopoverInvoker", "false", "Krystal.Core/Enum.hpp", 1),
            ExtraMember("bool", "UseSVGZoomRulesForLength", "false", "Krystal.Core/Enum.hpp", 1),
        ],
        "_rareInheritedData": [
            ExtraMember(
                "float",
                "UsedZoom",
                "css::Evaluate<float>(css::computed::InitialZoom())",
                "Krystal.Web/Css/Viewport/Computed/Zoom.hpp",
            ),
            ExtraMember("float", "DeviceScaleFactor", "1.0f", "Krystal.Core/Enum.hpp"),
            # The images of `cursor`, whose keyword is stored with the inherited flags.
            ExtraMember(
                "css::computed::Cursor::ImagesType",
                "CursorImages",
                "css::computed::InitialCursor().Images",
                "Krystal.Web/Css/UI/Computed/Cursor.hpp",
            ),
            ExtraMember(
                "DataRef<css::computed::CustomPropertyMap>",
                "CustomProperties",
                "css::computed::CustomPropertyMap::Create()",
                "Krystal.Web/Css/Variables/Computed/CustomPropertyMap.hpp",
            ),
            ExtraMember("css::computed::TouchAction", "UsedTouchAction", "css::computed::InitialTouchAction()"),
            ExtraMember(
                "uint8",
                "LineBoxSizing",
                "ToUnderlying(web::LineBoxSizing::Normal)",
                "Krystal.Web/Rendering/Style/LineBoxSizing.hpp",
                "EnumBitWidth<web::LineBoxSizing>",
            ),
            ExtraMember(
                "uint8",
                "UsedContentVisibility",
                "ToUnderlying(css::computed::ContentVisibility::Visible)",
                "Krystal.Web/Css/Contain/Computed/ContentVisibility.hpp",
                "EnumBitWidth<css::computed::ContentVisibility>",
            ),
            ExtraMember("bool", "EffectiveInert", "false", "Krystal.Core/Enum.hpp", 1),
            ExtraMember("bool", "EffectivelyTransparent", "false", "Krystal.Core/Enum.hpp", 1),
            ExtraMember("bool", "IsInSubtreeWithBlendMode", "false", "Krystal.Core/Enum.hpp", 1),
            ExtraMember("bool", "IsForceHidden", "false", "Krystal.Core/Enum.hpp", 1),
            ExtraMember("bool", "AutoRevealsWhenFound", "false", "Krystal.Core/Enum.hpp", 1),
            ExtraMember("bool", "InsideSubmitButton", "false", "Krystal.Core/Enum.hpp", 1),
        ],
    }

    # The child nodes stored as an existing type rather than a generated struct, by node name: (type, initial
    # value, header). A struct type's members are named and ordered as its properties' storage names, and it starts
    # from their initial values; a physical group starts from its first property's initial value (its sides start
    # the same); other kinds give their own initial value. Without a header, the type's own is looked up.
    STORAGE_NODE_TYPES = {
        "Origin": ("css::computed::TransformOrigin", None, None),
        "Background": ("css::computed::BackgroundLayers", "css::keywords::None {}", None),
        "BorderTop": ("css::computed::BorderSide", None, None),
        "BorderRight": ("css::computed::BorderSide", None, None),
        "BorderBottom": ("css::computed::BorderSide", None, None),
        "BorderLeft": ("css::computed::BorderSide", None, None),
        "BorderRadii": ("css::computed::BorderRadius", None, None),
        "CornerShapes": (
            "RectCorners<css::computed::CornerShapeValue>",
            None,
            "Krystal.Web/Css/Borders/Computed/CornerShapeValue.hpp",
        ),
        "Inset": ("css::computed::InsetBox", None, "Krystal.Web/Css/Position/Computed/Inset.hpp"),
        "Margin": ("css::computed::MarginBox", None, "Krystal.Web/Css/Box/Computed/Margin.hpp"),
        "Padding": ("css::computed::PaddingBox", None, "Krystal.Web/Css/Box/Computed/Padding.hpp"),
        "Counters": ("css::computed::Counters", "css::computed::Counters {}", None),
        # A position isn't an aggregate.
        "PerspectiveOrigin": (
            "css::computed::PerspectiveOrigin",
            "css::computed::PerspectiveOrigin {css::computed::InitialPerspectiveOriginX(), "
            "css::computed::InitialPerspectiveOriginY()}",
            None,
        ),
        "ScrollMargin": ("css::computed::ScrollMarginBox", None, "Krystal.Web/Css/ScrollSnap/Computed/ScrollMargin.hpp"),
        "ScrollPadding": ("css::computed::ScrollPaddingBox", None, "Krystal.Web/Css/ScrollSnap/Computed/ScrollPadding.hpp"),
        # Still written by hand.
        "BackdropFilter": (
            "DataRef<StyleBackdropFilterData>",
            "StyleBackdropFilterData::Create()",
            "Krystal.Web/Rendering/Style/StyleBackdropFilterData.hpp",
        ),
        "FontData": ("DataRef<StyleFontData>", "StyleFontData::Create()", "Krystal.Web/Rendering/Style/StyleFontData.hpp"),
        "Grid": ("DataRef<StyleGridData>", "StyleGridData::Create()", "Krystal.Web/Rendering/Style/StyleGridData.hpp"),
        "GridItem": (
            "DataRef<StyleGridItemData>",
            "StyleGridItemData::Create()",
            "Krystal.Web/Rendering/Style/StyleGridItemData.hpp",
        ),
        "MaskBorder": (
            "DataRef<StyleMaskBorderData>",
            "StyleMaskBorderData::Create()",
            "Krystal.Web/Rendering/Style/StyleMaskBorderData.hpp",
        ),
        "BorderImage": (
            "DataRef<StyleBorderImageData>",
            "StyleBorderImageData::Create()",
            "Krystal.Web/Rendering/Style/StyleBorderImageData.hpp",
        ),
    }

    INCLUDE_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "include")

    # The headers of the types that aren't found by name: the computed primitives, and types from other modules.
    TYPE_HEADERS = {
        "WindRule": "Krystal.Paint/WindRule.hpp",
        "krys::BlendMode": "Krystal.Paint/BlendMode.hpp",
        "Colour": "Krystal.Colour/Colour.hpp",
        "LineCap": "Krystal.Paint/StrokeStyle.hpp",
        "LineJoin": "Krystal.Paint/StrokeStyle.hpp",
        "text::TextDirection": "Krystal.Text/TextDirection.hpp",
        "web::FontOpticalSizing": "Krystal.Web/Text/TextFlags.hpp",
        "web::FontSynthesisLonghandValue": "Krystal.Web/Text/TextFlags.hpp",
        "web::FontVariantCaps": "Krystal.Web/Text/TextFlags.hpp",
        "web::FontVariantEmoji": "Krystal.Web/Text/TextFlags.hpp",
        "web::FontVariantPosition": "Krystal.Web/Text/TextFlags.hpp",
        "web::Kerning": "Krystal.Web/Text/TextFlags.hpp",
        "web::StyleWritingMode": "Krystal.Web/Text/WritingMode.hpp",
        "web::TextOrientation": "Krystal.Web/Text/WritingMode.hpp",
        "web::TextRenderingMode": "Krystal.Web/Text/TextFlags.hpp",
        "web::OverflowAnchor": "Krystal.Web/Platform/Scrolling/ScrollTypes.hpp",
        "web::OverscrollBehavior": "Krystal.Web/Platform/Scrolling/ScrollTypes.hpp",
        "css::computed::Length": "Krystal.Web/Css/Values/Computed/Number.hpp",
        "css::computed::Number": "Krystal.Web/Css/Values/Computed/Number.hpp",
        "css::computed::Percentage": "Krystal.Web/Css/Values/Computed/Number.hpp",
        "css::computed::LengthPercentage": "Krystal.Web/Css/Values/Computed/LengthPercentage.hpp",
    }

    def __init__(self, generation_context: GenerationContext):
        self.generation_context = generation_context
        self._type_headers: dict[str, str] = {}

    @property
    def properties_and_descriptors(self):
        return self.generation_context.properties_and_descriptors

    @staticmethod
    def header_path(type_name: str):
        return f"Krystal.Web/Css/Cascade/ComputedStyle/Storage/{type_name}.hpp"

    @staticmethod
    def source_path(type_name: str):
        return f"Css/Cascade/ComputedStyle/Storage/{type_name}.cpp"

    def generate(self):
        nodes = self._find_generated_nodes(self.properties_and_descriptors.computed_style_storage_model, [])
        missing = set(self.GENERATED_STORAGE_GROUPS) - set(nodes)
        if missing:
            raise Exception(f"No storage node at {sorted(missing)}.")

        for key, (node, path) in nodes.items():
            self._check_node(node, key)
            flags = self._explicitly_set_flags(path)
            type_name = self.GENERATED_STORAGE_GROUPS[key]
            self._generate_header(node, key, type_name, flags)
            self._generate_source(node, key, type_name, flags)

        root = self.properties_and_descriptors.computed_style_storage_model
        for key, type_name in self.GENERATED_FLAG_STRUCTS.items():
            node = root.children.get(key)
            if not node or node.kind != "struct" or node.children:
                raise Exception(f"Storage node '{key}' isn't a struct of properties.")
            self._generate_flags(node, key, type_name, self._explicitly_set_flags([key]))

        self._generate_whole_style_operations(root)

    # The source of the operations on a whole style, which ComputedStyleProperties declares
    # (WHOLE_STYLE_OPERATIONS), from its root groups.
    WHOLE_STYLE_SOURCE_PATH = "Css/Cascade/ComputedStyle/ComputedStyleProperties.cpp"

    # The source of the generated `Inheritance` functions, which copy the inherited groups of a whole style.
    INHERITANCE_SOURCE_PATH = "Css/Cascade/InheritanceGenerated.cpp"

    WHOLE_STYLE_OPERATIONS = [
        ("/// @brief Whether every property and stored used value is the same, though the pseudo-element styles kept "
         "with the styles may differ.",
         "KRYS_NODISCARD bool operator==(const ComputedStyleProperties &other) const noexcept;"),
        ("/// @brief Shares the properties of @p other that aren't inherited, leaving the state of the element.",
         "void CopyNonInheritedFrom(const ComputedStyleProperties &other) noexcept;"),
        ("/// @brief Whether the inherited properties are the same.",
         "KRYS_NODISCARD bool InheritedEqual(const ComputedStyleProperties &other) const noexcept;"),
        ("/// @brief Whether the properties that aren't inherited are the same.",
         "KRYS_NODISCARD bool NonInheritedEqual(const ComputedStyleProperties &other) const noexcept;"),
        ("/// @brief Whether the properties inherited through the fast path are the same.",
         "KRYS_NODISCARD bool FastPathInheritedEqual(const ComputedStyleProperties &other) const noexcept;"),
        ("/// @brief Whether the other inherited properties are the same.",
         "KRYS_NODISCARD bool NonFastPathInheritedEqual(const ComputedStyleProperties &other) const noexcept;"),
    ]

    # The members of a flags struct, with whether each is inherited through the fast path.
    def _flag_struct_members(self, node: ComputedStyleStorageTreeNode, key: str):
        members = []
        for property in node.properties:
            if property.name in self.CUSTOM_STORED_PROPERTIES:
                continue
            members.append((property.codegen_properties.computed_style_storage_name,
                            bool(property.codegen_properties.fast_path_inherited)))
        for property in self.properties_and_descriptors.style_properties.all:
            codegen = property.codegen_properties
            if codegen.computed_style_has_explicitly_set_storage_path == [key]:
                members.append((codegen.computed_style_has_explicitly_set_storage_name, bool(codegen.fast_path_inherited)))
        members += [(member.name, False) for member in self.STORAGE_EXTRA_MEMBERS.get(key, [])]
        return members

    def _generate_whole_style_operations(self, root: ComputedStyleStorageTreeNode):
        # Each root member: (name, kind, inherited), kind being "split", "struct" or "data".
        roots = []
        for child in root.children.values():
            if child.name in self.STORAGE_INHERITANCE_SPLIT:
                roots.append((child, "split", None))
            elif child.kind == "struct":
                roots.append((child, "struct", self._child_is_inherited(child)))
            elif child.kind == "data":
                roots.append((child, "data", self._child_is_inherited(child)))
            else:
                raise Exception(f"Root storage node '{child.name}' is a '{child.kind}'.")

        def same(name):
            return f"{name}.get() == other.{name}.get()"

        def conjunction(terms):
            return " && ".join(f"({t})" if " || " in t else t for t in terms) or "true"

        signature = "ComputedStyleProperties::{}(const ComputedStyleProperties &other) {}noexcept"
        with open(self.generation_context.output_cpp_path(self.WHOLE_STYLE_SOURCE_PATH), "w") as output_file:
            writer = Writer(output_file)
            writer.cpp_prelude(
                generator_name=GENERATOR_NAME,
                for_header="Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyleProperties.hpp",
                headers=["Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyleBase+GettersInlines.hpp"],
            )
            with writer.namespace(namespace="krys::web::css"):
                with writer.function_block(signature="bool " + signature.format("operator==", "const ")):
                    writer.write(f"return {conjunction([f'{n.name} == other.{n.name}' for n, _, _ in roots])};")

                writer.newline()
                with writer.function_block(signature="void " + signature.format("CopyNonInheritedFrom", "")):
                    for node, kind, inherited in roots:
                        name = node.name
                        if kind == "split":
                            writer.write(f"if ({name}.get() != other.{name}.get())")
                            writer.write("{")
                            writer.write(f"  {name}.Access().CopyNonInheritedFrom(*other.{name});")
                            writer.write("}")
                        elif inherited is False and kind == "struct":
                            writer.write(f"{name}.CopyNonInheritedFrom(other.{name});")
                        elif inherited is False:
                            writer.write(f"{name} = other.{name};")

                for function, wanted, half in (("InheritedEqual", True, "InheritedEqual"),
                                               ("NonInheritedEqual", False, "NonInheritedEqual")):
                    terms = []
                    for node, kind, inherited in roots:
                        if kind == "split":
                            terms.append(f"{same(node.name)} || {node.name}->{half}(*other.{node.name})")
                        elif inherited == wanted:
                            terms.append(f"{node.name} == other.{node.name}")
                    writer.newline()
                    with writer.function_block(signature="bool " + signature.format(function, "const ")):
                        writer.write(f"return {conjunction(terms)};")

                fast_terms, rest_terms = [], []
                for node, kind, inherited in roots:
                    name = node.name
                    if kind == "split":
                        rest_terms.append(f"{same(name)} || {name}->InheritedEqual(*other.{name})")
                    elif not inherited:
                        continue
                    elif kind == "struct":
                        for member, fast in self._flag_struct_members(node, name):
                            term = f"{name}.{member} == other.{name}.{member}"
                            (fast_terms if fast else rest_terms).append(term)
                    elif name in self.STORAGE_FAST_PATH:
                        fast_terms.append(f"{same(name)} || {name}->FastPathInheritedEqual(*other.{name})")
                        rest_terms.append(f"{same(name)} || {name}->NonFastPathInheritedEqual(*other.{name})")
                    else:
                        rest_terms.append(f"{name} == other.{name}")

                for function, terms in (("FastPathInheritedEqual", fast_terms), ("NonFastPathInheritedEqual", rest_terms)):
                    writer.newline()
                    with writer.function_block(signature="bool " + signature.format(function, "const ")):
                        writer.write(f"return {conjunction(terms)};")

        self._generate_inheritance(roots)

    # Inheritance::Inherit and Inheritance::InheritFastPath, over the root groups of the style.
    def _generate_inheritance(self, roots):
        with open(self.generation_context.output_cpp_path(self.INHERITANCE_SOURCE_PATH), "w") as output_file:
            writer = Writer(output_file)
            writer.cpp_prelude(
                generator_name=GENERATOR_NAME,
                for_header="Krystal.Web/Css/Cascade/Inheritance.hpp",
                headers=["Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"],
            )
            with writer.namespace(namespace="krys::web::css"):
                with writer.function_block(
                    signature="void Inheritance::Inherit(ComputedStyle &style, const ComputedStyle &parent) noexcept"
                ):
                    for node, kind, inherited in roots:
                        name = node.name
                        if kind == "split":
                            writer.write(f"if (style.{name}.get() != parent.{name}.get())")
                            writer.write("{")
                            writer.write(f"  style.{name}.Access().InheritFrom(*parent.{name});")
                            writer.write("}")
                        elif inherited:
                            writer.write(f"style.{name} = parent.{name};")

                writer.newline()
                with writer.function_block(
                    signature="void Inheritance::InheritFastPath(ComputedStyle &style, const ComputedStyle &parent) noexcept"
                ):
                    writer.write("krys_debug_assert(!style._nonInheritedFlags.DisallowsFastPathInheritance);")
                    for node, kind, inherited in roots:
                        name = node.name
                        if kind == "split" or not inherited:
                            continue
                        if kind == "struct":
                            for member, fast in self._flag_struct_members(node, name):
                                if fast:
                                    writer.write(f"style.{name}.{member} = parent.{name}.{member};")
                        elif name in self.STORAGE_FAST_PATH:
                            writer.write(f"if (style.{name}.get() != parent.{name}.get())")
                            writer.write("{")
                            writer.write("  // Sharing the parent's group saves memory when the rest of it is the same.")
                            writer.write(f"  if (style.{name}->NonFastPathInheritedEqual(*parent.{name}))")
                            writer.write("  {")
                            writer.write(f"    style.{name} = parent.{name};")
                            writer.write("  }")
                            writer.write("  else")
                            writer.write("  {")
                            writer.write(f"    style.{name}.Access().FastPathInheritFrom(*parent.{name});")
                            writer.write("  }")
                            writer.write("}")

    # A struct of the style itself: the properties, the flags recording which were set explicitly, then the extras.
    def _generate_flags(self, node: ComputedStyleStorageTreeNode, key: str, type_name: str, flags: list[str]):
        properties = [p for p in node.properties if p.name not in self.CUSTOM_STORED_PROPERTIES]
        extra_members = self.STORAGE_EXTRA_MEMBERS.get(key, [])
        non_inherited = key == "_nonInheritedFlags"

        headers = ["Krystal.Core/Enum.hpp", "Krystal.Core/Numeric.hpp"]
        headers += [member.header for member in extra_members if member.header]
        headers += sorted({self._header_for_type(p.codegen_properties.computed_style_type) for p in properties})
        headers = list(dict.fromkeys(headers))

        names = (
            [p.codegen_properties.computed_style_storage_name for p in properties]
            + flags
            + [member.name for member in extra_members]
        )
        style_names = names[: len(properties) + len(flags)] + [m.name for m in extra_members if not m.state]

        with open(self.generation_context.output_hpp_path(self.header_path(type_name)), "w") as output_file:
            writer = Writer(output_file)
            writer.hpp_prelude(generator_name=GENERATOR_NAME, headers=headers)
            with writer.namespace(namespace="krys::web"):
                kind = "that aren't inherited" if non_inherited else "that are inherited"
                writer.write(f"/// @brief The computed properties {kind} that fit in a few bits, stored in the style itself.")
                writer.write(f"struct {type_name}")
                writer.write("{")
                with writer.indent():
                    for property in properties:
                        writer.write(self._member_declaration(property))
                    for flag in flags:
                        writer.write(f"bool {flag} : 1;")
                    writer.newline()
                    writer.write("// Not properties.")
                    for member in extra_members:
                        bits = f" : {member.bits}" if member.bits else ""
                        writer.write(f"{member.type} {member.name}{bits};")
                    writer.newline()
                    writer.write("/// @brief Initial values, and no state.")
                    writer.write(f"{type_name}() noexcept;")
                    writer.newline()
                    writer.write(f"KRYS_NODISCARD bool operator==(const {type_name} &) const noexcept = default;")
                    if non_inherited:
                        writer.newline()
                        writer.write("/// @brief Copies the style of @p other, leaving the state of the element.")
                        writer.write(f"void CopyNonInheritedFrom(const {type_name} &other) noexcept;")
                writer.write("};")

        with open(self.generation_context.output_cpp_path(self.source_path(type_name)), "w") as output_file:
            writer = Writer(output_file)
            writer.cpp_prelude(
                generator_name=GENERATOR_NAME,
                for_header=self.header_path(type_name),
                headers=["Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+InitialInlines.hpp"],
            )
            with writer.namespace(namespace="krys::web"):
                initialisers = [
                    f"{p.codegen_properties.computed_style_storage_name}({self._member_initial_value(p)})"
                    for p in properties
                ]
                initialisers += [f"{flag}(false)" for flag in flags]
                initialisers += [f"{member.name}({member.initial})" for member in extra_members]
                writer.write(f"{type_name}::{type_name}() noexcept")
                writer.write(f"    : {', '.join(initialisers)}")
                writer.write("{")
                writer.write("}")
                if non_inherited:
                    writer.newline()
                    with writer.function_block(signature=f"void {type_name}::CopyNonInheritedFrom(const {type_name} &other) noexcept"):
                        for name in style_names:
                            writer.write(f"{name} = other.{name};")

    def _find_generated_nodes(self, node: ComputedStyleStorageTreeNode, path: list[str]):
        found = {}
        for child in node.children.values():
            child_path = path + [child.name]
            key = "/".join(child_path)
            if key in self.GENERATED_STORAGE_GROUPS:
                found[key] = (child, child_path)
            found.update(self._find_generated_nodes(child, child_path))
        return found

    # The type of a child data node that's generated too, or None.
    def _generated_child_type(self, key: str, child: ComputedStyleStorageTreeNode):
        if child.kind != "data":
            return None
        return self.GENERATED_STORAGE_GROUPS.get(f"{key}/{child.name}")

    def _check_node(self, node: ComputedStyleStorageTreeNode, key: str):
        if node.kind != "data":
            raise Exception(f"Storage node '{node.name}' is a '{node.kind}', not 'data'.")
        if key in self.STORAGE_INHERITANCE_SPLIT:
            if node.properties:
                raise Exception(f"Storage node '{key}' is split by inheritance, so its properties need to be in children.")
            for child in node.children.values():
                self._child_is_inherited(child)
        for child in node.children.values():
            if self._generated_child_type(key, child):
                continue
            if child.name in self.STORAGE_NODE_TYPES:
                _, initial, _ = self.STORAGE_NODE_TYPES[child.name]
                if child.kind in ("opaque", "data") and initial is None:
                    raise Exception(f"Storage node '{node.name}.{child.name}' needs an initial value.")
                continue
            if child.kind != "struct":
                raise Exception(f"Storage node '{node.name}': only 'struct' children can be generated, not '{child.kind}'.")
            if child.children:
                raise Exception(f"Storage node '{node.name}.{child.name}': nested structs can't be generated yet.")

    # The names of the flags recording that a property was set explicitly, which are stored in the node at `path`.
    def _explicitly_set_flags(self, path: list[str]):
        flags = []
        for property in self.properties_and_descriptors.style_properties.all:
            codegen = property.codegen_properties
            flag_path = codegen.computed_style_has_explicitly_set_storage_path
            if not flag_path:
                continue
            if flag_path == path:
                flags.append(codegen.computed_style_has_explicitly_set_storage_name)
            elif flag_path[: len(path)] == path:
                raise Exception(f"{property.name}: explicitly-set flags can only be stored in the group itself.")
        return flags

    # The header that declares a computed type, found by its name under include/.
    def _header_for_type(self, type_name: str) -> str:
        if type_name in self._type_headers:
            return self._type_headers[type_name]

        known = self.TYPE_HEADERS.get(type_name.split("<")[0])
        if known:
            return known

        prefix = "css::computed::"
        if not type_name.startswith(prefix):
            raise Exception(f"Can't find the header for '{type_name}': only css::computed types are looked up.")
        file_name = type_name[len(prefix):].split("<")[0] + ".hpp"

        matches = []
        css_dir = os.path.join(self.INCLUDE_DIR, "Krystal.Web", "Css")
        for directory, _, files in os.walk(css_dir):
            if os.path.basename(directory) == "Computed" and file_name in files:
                matches.append(os.path.relpath(os.path.join(directory, file_name), self.INCLUDE_DIR).replace(os.sep, "/"))
        if not matches:
            matches = self._headers_defining(css_dir, type_name[len(prefix):].split("<")[0])
        if len(matches) != 1:
            raise Exception(f"Expected one header for '{type_name}' in Css/*/Computed/, found {matches}.")

        self._type_headers[type_name] = matches[0]
        return matches[0]

    # Whether a child's properties are inherited, which they all have to agree on.
    @staticmethod
    def _child_is_inherited(child: ComputedStyleStorageTreeNode):
        properties = list(child.properties)
        stack = list(child.children.values())
        while stack:
            descendant = stack.pop()
            properties += descendant.properties
            stack += descendant.children.values()
        inherited = {bool(p.inherited) for p in properties}
        if len(inherited) != 1:
            raise Exception(f"Storage node '{child.name}' mixes inherited and non-inherited properties.")
        return inherited.pop()

    # The Css/*/Computed/ headers that define (not just declare) `name` in css::computed, for types that share a
    # header named after another.
    def _headers_defining(self, css_dir: str, name: str):
        definition = re.compile(rf"^\s*(?:using\s+{name}\s*=|(?:struct|class|enum class)\s+{name}\b(?!\s*;))", re.M)
        matches = []
        for directory, _, files in os.walk(css_dir):
            if os.path.basename(directory) != "Computed":
                continue
            for file_name in files:
                path = os.path.join(directory, file_name)
                with open(path, encoding="utf-8-sig") as header:
                    if definition.search(header.read()):
                        matches.append(os.path.relpath(path, self.INCLUDE_DIR).replace(os.sep, "/"))
        return matches

    def _child_type_name(self, node: ComputedStyleStorageTreeNode, key: str | None = None):
        generated = key and self._generated_child_type(key, node)
        if generated:
            return f"DataRef<{generated}>"
        if node.name in self.STORAGE_NODE_TYPES:
            return self.STORAGE_NODE_TYPES[node.name][0]
        return f"{node.name}Values"

    def _child_initial_value(self, node: ComputedStyleStorageTreeNode):
        initial = self.STORAGE_NODE_TYPES.get(node.name, (None, None, None))[1]
        if initial:
            return initial
        if node.kind in ("physical-group", "wrapped-physical-group"):
            return f"{self._child_type_name(node)} {{{self._member_initial_value(node.properties[0])}}}"
        # Designated, so that members in another order than the properties don't compile.
        values = ", ".join(
            f".{p.codegen_properties.computed_style_storage_name} = {self._member_initial_value(p)}"
            for p in node.properties
        )
        return f"{self._child_type_name(node)} {{{values}}}"

    @staticmethod
    def _member_declaration(property: StyleProperty):
        codegen = property.codegen_properties
        name = codegen.computed_style_storage_name
        if codegen.computed_style_storage_kind == "enum":
            return f"uint8 {name} : EnumBitWidth<{codegen.computed_style_type}>;"
        if codegen.computed_style_storage_kind in ("value", "reference"):
            return f"{codegen.computed_style_type} {name};"
        if codegen.computed_style_storage_kind == "raw":
            return f"{codegen.computed_style_type}::RawType {name};"
        raise Exception(f"{property.name}: storage kind '{codegen.computed_style_storage_kind}' can't be generated yet.")

    @staticmethod
    def _member_initial_value(property: StyleProperty):
        codegen = property.codegen_properties
        initial = f"css::computed::{codegen.computed_style_initial}()"
        if codegen.computed_style_storage_kind == "enum":
            return f"ToUnderlying({initial})"
        if codegen.computed_style_storage_kind == "raw":
            return f"{initial}.ToRaw()"
        return initial

    def _generate_header(self, node: ComputedStyleStorageTreeNode, key: str, type_name: str, flags: list[str]):
        headers = ["Krystal.Core/Enum.hpp", "Krystal.Core/Memory/RefCounted.hpp"]
        # An existing type's header declares its members' types.
        types = {p.codegen_properties.computed_style_type for p in node.properties}
        for member in self.STORAGE_EXTRA_MEMBERS.get(key, []):
            if member.header:
                headers.append(member.header)
            else:
                types.add(member.type)
        for child in node.children.values():
            generated = self._generated_child_type(key, child)
            if generated:
                headers += ["Krystal.Core/Memory/DataRef.hpp", self.header_path(generated)]
            elif child.name in self.STORAGE_NODE_TYPES:
                type, _, header = self.STORAGE_NODE_TYPES[child.name]
                if header:
                    headers.append(header)
                else:
                    types.add(type)
                if child.kind == "data":
                    headers.append("Krystal.Core/Memory/DataRef.hpp")
            else:
                types |= {p.codegen_properties.computed_style_type for p in child.properties}
        headers += sorted({self._header_for_type(t) for t in types})
        headers = list(dict.fromkeys(headers))

        with open(self.generation_context.output_hpp_path(self.header_path(type_name)), "w") as output_file:
            writer = Writer(output_file)
            writer.hpp_prelude(generator_name=GENERATOR_NAME, headers=headers)

            with writer.namespace(namespace="krys::web"):
                writer.write(f"/// @brief Computed style storage, shared until written (`DataRef`).")
                writer.write(f"class {type_name} final : public RefCounted<{type_name}>")
                writer.write("{")
                writer.write("public:")
                with writer.indent():
                    for child in node.children.values():
                        if child.name in self.STORAGE_NODE_TYPES or self._generated_child_type(key, child):
                            continue
                        with writer.struct_block(name=self._child_type_name(child)):
                            for property in child.properties:
                                writer.write(self._member_declaration(property))
                            writer.newline()
                            writer.write(
                                f"KRYS_NODISCARD bool operator==(const {self._child_type_name(child)} &) const noexcept = default;"
                            )
                        writer.newline()

                    if flags:
                        writer.write("// Whether these properties were set explicitly, here to pack against the reference count.")
                        for flag in flags:
                            writer.write(f"bool {flag} : 1;")
                        writer.newline()

                    for property in node.properties:
                        writer.write(self._member_declaration(property))
                    for child in node.children.values():
                        writer.write(f"{self._child_type_name(child, key)} {child.name};")
                    writer.newline()

                    extra_members = self.STORAGE_EXTRA_MEMBERS.get(key, [])
                    if extra_members:
                        writer.write("// Not properties.")
                        for member in extra_members:
                            bits = f" : {member.bits}" if member.bits else ""
                            writer.write(f"{member.type} {member.name}{bits};")
                        writer.newline()

                    writer.write(f"KRYS_NODISCARD static Ref<{type_name}> Create() noexcept;")
                    writer.newline()
                    writer.write(f"KRYS_NODISCARD Ref<{type_name}> Copy() const noexcept;")
                    writer.newline()
                    writer.write(f"KRYS_NODISCARD bool operator==(const {type_name} &) const noexcept;")

                    if key in self.STORAGE_FAST_PATH:
                        writer.newline()
                        writer.write("/// @brief Whether the properties inherited through the fast path are the same.")
                        writer.write(f"KRYS_NODISCARD bool FastPathInheritedEqual(const {type_name} &) const noexcept;")
                        writer.newline()
                        writer.write("/// @brief Whether the members other than those are the same.")
                        writer.write(f"KRYS_NODISCARD bool NonFastPathInheritedEqual(const {type_name} &) const noexcept;")
                        writer.newline()
                        writer.write("/// @brief Copies the properties inherited through the fast path from @p other.")
                        writer.write(f"void FastPathInheritFrom(const {type_name} &other) noexcept;")

                    if key in self.STORAGE_INHERITANCE_SPLIT:
                        writer.newline()
                        writer.write("/// @brief Whether the inherited properties are the same.")
                        writer.write(f"KRYS_NODISCARD bool InheritedEqual(const {type_name} &) const noexcept;")
                        writer.newline()
                        writer.write("/// @brief Whether the properties that aren't inherited are the same.")
                        writer.write(f"KRYS_NODISCARD bool NonInheritedEqual(const {type_name} &) const noexcept;")
                        writer.newline()
                        writer.write("/// @brief Shares the inherited properties of @p other.")
                        writer.write(f"void InheritFrom(const {type_name} &other) noexcept;")
                        writer.newline()
                        writer.write("/// @brief Shares the properties of @p other that aren't inherited.")
                        writer.write(f"void CopyNonInheritedFrom(const {type_name} &other) noexcept;")
                writer.newline()
                writer.write("private:")
                with writer.indent():
                    if self._shares_defaults(node, key):
                        writer.write("struct DefaultTag")
                        writer.write("{")
                        writer.write("};")
                        writer.newline()
                        writer.write("/// @brief The style new ones share their groups with.")
                        writer.write(f"KRYS_NODISCARD static const {type_name} &Default() noexcept;")
                        writer.newline()
                        writer.write(f"explicit {type_name}(DefaultTag) noexcept;")
                        writer.newline()
                    writer.write(f"{type_name}() noexcept;")
                    writer.newline()
                    writer.write(f"{type_name}(const {type_name} &other) noexcept;")
                writer.write("};")

    # Whether new instances share their child groups with a default one, rather than each creating its own.
    def _shares_defaults(self, node: ComputedStyleStorageTreeNode, key: str):
        return any(self._generated_child_type(key, child) for child in node.children.values())

    def _generate_source(self, node: ComputedStyleStorageTreeNode, key: str, type_name: str, flags: list[str]):
        extra_members = self.STORAGE_EXTRA_MEMBERS.get(key, [])
        shares_defaults = self._shares_defaults(node, key)
        members = (
            flags
            + [p.codegen_properties.computed_style_storage_name for p in node.properties]
            + [child.name for child in node.children.values()]
            + [member.name for member in extra_members]
        )

        with open(self.generation_context.output_cpp_path(self.source_path(type_name)), "w") as output_file:
            writer = Writer(output_file)
            writer.cpp_prelude(
                generator_name=GENERATOR_NAME,
                for_header=self.header_path(type_name),
                headers=["Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+InitialInlines.hpp"]
                + (["Krystal.Core/Memory/NeverDestroyed.hpp"] if shares_defaults else []),
            )

            with writer.namespace(namespace="krys::web"):
                initialisers = [f"{flag}(false)" for flag in flags]
                initialisers += [
                    f"{p.codegen_properties.computed_style_storage_name}({self._member_initial_value(p)})"
                    for p in node.properties
                ]
                initialisers += [f"{member.name}({member.initial})" for member in extra_members]

                def child_initialisers(from_default: bool):
                    result = []
                    for child in node.children.values():
                        generated = self._generated_child_type(key, child)
                        if generated and from_default:
                            result.append(f"{child.name}(Default().{child.name})")
                        elif generated:
                            result.append(f"{child.name}({generated}::Create())")
                        else:
                            result.append(f"{child.name}({self._child_initial_value(child)})")
                    return result

                # The members are initialised in their declaration order: flags, properties, children, then extras.
                count = len(flags) + len(node.properties)
                if shares_defaults:
                    with writer.function_block(signature=f"const {type_name} &{type_name}::Default() noexcept"):
                        writer.write(
                            f"static NeverDestroyed<DataRef<{type_name}>> style {{AdoptRef(*new {type_name}(DefaultTag {{}}))}};"
                        )
                        writer.write("return **style;")
                    writer.newline()

                    all_initialisers = initialisers[:count] + child_initialisers(False) + initialisers[count:]
                    writer.write(f"{type_name}::{type_name}(DefaultTag) noexcept")
                    writer.write(f"    : {', '.join(all_initialisers)}")
                    writer.write("{")
                    writer.write("}")
                    writer.newline()

                all_initialisers = initialisers[:count] + child_initialisers(True) + initialisers[count:]
                writer.write(f"{type_name}::{type_name}() noexcept")
                writer.write(f"    : {', '.join(all_initialisers)}")
                writer.write("{")
                writer.write("}")
                writer.newline()

                writer.write(f"{type_name}::{type_name}(const {type_name} &other) noexcept")
                writer.write(f"    : RefCounted(), {', '.join(f'{m}(other.{m})' for m in members)}")
                writer.write("{")
                writer.write("}")
                writer.newline()

                with writer.function_block(signature=f"Ref<{type_name}> {type_name}::Create() noexcept"):
                    writer.write(f"return AdoptRef(*new {type_name});")
                writer.newline()

                with writer.function_block(signature=f"Ref<{type_name}> {type_name}::Copy() const noexcept"):
                    writer.write(f"return AdoptRef(*new {type_name}(*this));")
                writer.newline()

                with writer.function_block(signature=f"bool {type_name}::operator==(const {type_name} &other) const noexcept"):
                    writer.write(f"return {' && '.join(f'{m} == other.{m}' for m in members)};")

                if key in self.STORAGE_FAST_PATH:
                    fast = [p.codegen_properties.computed_style_storage_name for p in node.properties if p.codegen_properties.fast_path_inherited]
                    rest = [m for m in members if m not in fast]
                    writer.newline()
                    with writer.function_block(signature=f"bool {type_name}::FastPathInheritedEqual(const {type_name} &other) const noexcept"):
                        writer.write(f"return {' && '.join(f'{m} == other.{m}' for m in fast) or 'true'};")
                    writer.newline()
                    with writer.function_block(signature=f"bool {type_name}::NonFastPathInheritedEqual(const {type_name} &other) const noexcept"):
                        writer.write(f"return {' && '.join(f'{m} == other.{m}' for m in rest) or 'true'};")
                    writer.newline()
                    with writer.function_block(signature=f"void {type_name}::FastPathInheritFrom(const {type_name} &other) noexcept"):
                        for m in fast:
                            writer.write(f"{m} = other.{m};")

                if key in self.STORAGE_INHERITANCE_SPLIT:
                    inherited = [c.name for c in node.children.values() if self._child_is_inherited(c)]
                    non_inherited = [c.name for c in node.children.values() if not self._child_is_inherited(c)]
                    for name, half in (("InheritedEqual", inherited), ("NonInheritedEqual", non_inherited)):
                        writer.newline()
                        with writer.function_block(signature=f"bool {type_name}::{name}(const {type_name} &other) const noexcept"):
                            writer.write(f"return {' && '.join(f'{m} == other.{m}' for m in half) or 'true'};")
                    for name, half in (("InheritFrom", inherited), ("CopyNonInheritedFrom", non_inherited)):
                        writer.newline()
                        with writer.function_block(signature=f"void {type_name}::{name}(const {type_name} &other) noexcept"):
                            for m in half:
                                writer.write(f"{m} = other.{m};")


# Generates `StyleComputedStyleProperties.h`, `StyleComputedStyleProperties+GettersInlines.h`, `StyleComputedStyleProperties+SettersInlines.h` and `StyleComputedStyleProperties+InitialInlines.h`.
class GenerateStyleComputedStyleProperties:
    def __init__(self, generation_context: GenerationContext):
        self.generation_context = generation_context

    @property
    def properties_and_descriptors(self):
        return self.generation_context.properties_and_descriptors

    @property
    def style_properties(self):
        return self.generation_context.properties_and_descriptors.style_properties

    def generate(self):
        self.generate_style_computed_style_properties_h()
        self.generate_style_computed_style_properties_getters_inlines_h()
        self.generate_style_computed_style_properties_setters_inlines_h()
        self.generate_style_computed_style_properties_initial_inlines_h()

    # Computes the expression of loads needed to get the member variable used to store the property.
    def _compute_get_expression(
        self,
        property,
        container_kind,
        container_path,
        storage_type,
        storage_name,
        storage_kind,
    ):
        # Compute getter expression, starting with the base set of loads to access the storage container.
        container = "->".join(container_path)

        expression = None
        if container_kind == "data":
            expression = f"{container}->{storage_name}"
        elif container_kind == "struct":
            expression = f"{container}.{storage_name}"
        elif container_kind == "physical-group":
            expression = (
                f"{container}.{Name(property.codegen_properties.logical_property_group.resolver).id_without_prefix}()"
            )
        elif container_kind == "wrapped-physical-group":
            # The group is inside `css::Separated`.
            expression = (
                f"{container}->{Name(property.codegen_properties.logical_property_group.resolver).id_without_prefix}()"
            )

        assert type(expression) is str, f"Expected expression to be a string, got {type(expression)}"

        # If necessary, wrap the load in a cast or conversion.
        if storage_kind == "enum":
            expression = f"static_cast<{storage_type}>({expression})"
        elif storage_kind == "raw":
            expression = f"{storage_type}::FromRaw({expression})"
        return expression

    # Computes the expression of loads and assignments needed to set the member variable used to store the property.
    def _compute_set_expression(
        self,
        property,
        container_kind,
        container_path,
        storage_type,
        storage_name,
        storage_kind,
        argument_name,
    ):
        # Compute the right side of the assignment expression for the setter expression.
        if storage_kind == "reference":
            rhs = f"krys::move({argument_name})"
        elif storage_kind == "enum":
            rhs = f"ToUnderlying({argument_name})"
        elif storage_kind == "raw":
            rhs = f"{argument_name}.ToRaw()"
        else:
            rhs = f"{argument_name}"

        # Compute setter expression, starting with the base set of loads to access the storage container.
        container = ".Access().".join(container_path)

        expression = None
        if container_kind == "data":
            expression = f"{container}.Access().{storage_name} = {rhs}"
        elif container_kind == "struct":
            expression = f"{container}.{storage_name} = {rhs}"
        elif container_kind == "physical-group":
            expression = f"{container}.Set{Name(property.codegen_properties.logical_property_group.resolver).id_without_prefix}({rhs})"
        elif container_kind == "wrapped-physical-group":
            expression = f"{container}->Set{Name(property.codegen_properties.logical_property_group.resolver).id_without_prefix}({rhs})"
        assert type(expression) is str, f"Expected expression to be a string, got {type(expression)}"

        return expression

    # Computes the expression for the initial value function.
    def _compute_initial_expression(self, property):
        def pick_literal_expression(element):
            if property.codegen_properties.computed_style_storage_kind == "enum":
                return element.cpp_enum_literal(property.codegen_properties.computed_style_type)
            return element.cpp_literal

        if len(property.initial.list) == 1:
            if isinstance(property.initial.list[0], SpecialLiteral):
                raise Exception(f"Special literals must have custom initial function implementation")
            return pick_literal_expression(property.initial.list[0])
        else:
            return "{ " + ", ".join(pick_literal_expression(element) for element in property.initial.list) + " }"

    # Generate StyleComputedStyleProperties.h

    def _generate_getter_function_declaration(self, *, to: Writer, function_name, annotations, return_type):
        to.write(f"KRYS_NODISCARD {annotations}{return_type} {function_name}() const noexcept;")

    def _generate_setter_function_declaration(
        self, *, to: Writer, function_name, annotations, return_type, argument_type
    ):
        to.write(f"{annotations}{return_type} {function_name}({argument_type}) noexcept;")

    def _generate_initial_function_declaration(self, *, to: Writer, function_name, annotations, return_type):
        specifiers = "constexpr static " if annotations.startswith("constexpr") else "static " + annotations
        to.write(f"KRYS_NODISCARD {specifiers}{return_type} {function_name}() noexcept;")

    def _generate_property_function_declarations(self, *, to: Writer):
        for property in self.style_properties.all:
            if property.codegen_properties.is_logical:
                continue
            if property.codegen_properties.longhands:
                continue
            if property.codegen_properties.coordinated_value_list_property:
                continue

            to.write(f"// '{property}'")

            if not property.codegen_properties.skip_computed_style_getter:
                getter_name = property.codegen_properties.computed_style_getter
                getter_annotations = property.getter_declaration_annotations
                getter_return_type = property.getter_return_type

                self._generate_getter_function_declaration(
                    to=to,
                    function_name=getter_name,
                    annotations=getter_annotations,
                    return_type=getter_return_type,
                )

            if not property.codegen_properties.skip_computed_style_setter:
                setter_name = property.codegen_properties.computed_style_setter
                setter_annotations = property.setter_declaration_annotations
                setter_return_type = property.setter_return_type
                setter_argument_type = property.setter_argument_type

                self._generate_setter_function_declaration(
                    to=to,
                    function_name=setter_name,
                    annotations=setter_annotations,
                    return_type=setter_return_type,
                    argument_type=setter_argument_type,
                )

            if property.codegen_properties.computed_style_has_explicitly_set_storage_path:
                getter_name = f"HasExplicitlySet{property.codegen_properties.computed_style_name_for_methods}"
                setter_name = f"SetHasExplicitlySet{property.codegen_properties.computed_style_name_for_methods}"
                getter_annotations = "inline "
                getter_return_type = "bool"
                setter_annotations = f"inline "
                setter_return_type = f"void"
                setter_argument_type = "bool"

                self._generate_getter_function_declaration(
                    to=to,
                    function_name=getter_name,
                    annotations=getter_annotations,
                    return_type=getter_return_type,
                )
                self._generate_setter_function_declaration(
                    to=to,
                    function_name=setter_name,
                    annotations=setter_annotations,
                    return_type=setter_return_type,
                    argument_type=setter_argument_type,
                )
            to.newline()

    def _generate_logical_property_function_declarations(self, *, to):
        for (
            property_group_name,
            property_group,
        ) in self.style_properties.logical_property_groups.items():
            to.write(
                f"// Logical getters and setters for '{property_group_name}' properties of type '{property_group['kind']}'."
            )
            if property_group["kind"] == "axis":
                horizontal_property = property_group["physical"]["horizontal"]
                vertical_property = property_group["physical"]["vertical"]

                # NOTE: Choice of which property we use here is arbitrary, they must always have the same types.
                getter_return_type = horizontal_property.getter_return_type
                setter_argument_type = horizontal_property.setter_argument_type

                for property in [horizontal_property, vertical_property]:
                    to.write(f"KRYS_NODISCARD inline {getter_return_type} Logical{property.id_without_prefix}(WritingMode) const noexcept;")
                for property in [horizontal_property, vertical_property]:
                    to.write(f"KRYS_NODISCARD inline {getter_return_type} Logical{property.id_without_prefix}() const noexcept;")
                for property in [horizontal_property, vertical_property]:
                    to.write(f"inline void SetLogical{property.id_without_prefix}({setter_argument_type}) noexcept;")
            elif property_group["kind"] == "side":
                property = property_group["physical"]["bottom"]
                # NOTE: Choice of which property we use here is arbitrary, they must always have the same types.
                getter_return_type = property.getter_return_type
                setter_argument_type = property.setter_argument_type

                prefix = Name(property_group_name)

                for edge in [
                    "Start",
                    "End",
                    "Before",
                    "After",
                    "LogicalLeft",
                    "LogicalRight",
                ]:
                    to.write(f"KRYS_NODISCARD inline {getter_return_type} {prefix.id_without_prefix}{edge}(WritingMode) const noexcept;")
                for edge in [
                    "Start",
                    "End",
                    "Before",
                    "After",
                    "LogicalLeft",
                    "LogicalRight",
                ]:
                    to.write(f"KRYS_NODISCARD inline {getter_return_type} {prefix.id_without_prefix}{edge}() const noexcept;")
                for edge in [
                    "Start",
                    "End",
                    "Before",
                    "After",
                    "LogicalLeft",
                    "LogicalRight",
                ]:
                    to.write(f"inline void Set{prefix.id_without_prefix}{edge}({setter_argument_type}) noexcept;")
            else:
                # FIXME: Add logical getters / setters for other group kinds (like 'corner') if it would be useful.
                to.write(f"// FIXME: Add support for logical getter/setters of kind '{property_group['kind']}'.")
            to.newline()

    def generate_style_computed_style_properties_h(self):
        with open(
            self.generation_context.output_hpp_path("Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyleProperties.hpp"),
            "w",
        ) as output_file:
            writer = Writer(output_file)

            writer.hpp_prelude(
                generator_name=GENERATOR_NAME,
                headers=["Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyleBase.hpp"],
            )
            with writer.namespace(namespace="krys::web::css"):
                writer.write(f"class ComputedStyleProperties : public ComputedStyleBase {{")
                writer.write(f"public:")

                with writer.indent():
                    self._generate_property_function_declarations(to=writer)
                    self._generate_logical_property_function_declarations(to=writer)
                    writer.newline()
                    writer.write("// Operations on the whole style.")
                    for comment, declaration in GenerateComputedStyleStorage.WHOLE_STYLE_OPERATIONS:
                        writer.newline()
                        writer.write(comment)
                        writer.write(declaration)

                writer.write(f"protected:")

                with writer.indent():
                    writer.write(f"ComputedStyleProperties(ComputedStyleProperties&&) noexcept = default;")
                    writer.write(f"ComputedStyleProperties& operator=(ComputedStyleProperties&&) noexcept = default;")
                    writer.newline()

                    writer.write(
                        f"ComputedStyleProperties(CreateDefaultStyleTag tag) noexcept : ComputedStyleBase {{ tag }} {{ }}"
                    )
                    writer.write(
                        f"ComputedStyleProperties(const ComputedStyleProperties& other, CloneTag tag) noexcept: ComputedStyleBase {{ other, tag }} {{ }}"
                    )
                    writer.newline()

                    writer.write(
                        f"ComputedStyleProperties(ComputedStyleProperties& a, ComputedStyleProperties&& b) noexcept : ComputedStyleBase {{ a, krys::move(b) }} {{ }}"
                    )

                writer.write(f"}};")
                writer.newline()

    # Generate StyleComputedStyleProperties+GettersInlines.h

    def _generate_getters_inlines_property_function_definition(
        self, *, to: Writer, function_name, annotations, return_type, get_expression
    ):
        to.write(f"{annotations}{return_type} ComputedStyleProperties::{function_name}() const noexcept")
        to.write(f"{{")
        with to.indent():
            to.write(f"return {get_expression};")
        to.write(f"}}")
        to.newline()

    def _generate_getters_inlines_property_function_definitions(self, *, to: Writer):
        for property in self.style_properties.all:
            if property.codegen_properties.skip_computed_style_getter:
                continue
            if property.codegen_properties.is_logical:
                continue
            if property.codegen_properties.longhands:
                continue
            if property.codegen_properties.coordinated_value_list_property:
                continue

            if not property.codegen_properties.computed_style_storage_path:
                raise Exception(f"Missing ComputedStyle storage path for property {property.id}.")

            if not property.codegen_properties.computed_style_getter_custom:
                function_name = property.codegen_properties.computed_style_getter
                annotations = property.getter_definition_annotations
                return_type = property.getter_return_type
                storage_type = property.codegen_properties.computed_style_type
                storage_name = property.codegen_properties.computed_style_storage_name
                storage_kind = property.codegen_properties.computed_style_storage_kind
                container_kind = property.codegen_properties.computed_style_storage_container
                container_path = property.codegen_properties.computed_style_storage_path

                self._generate_getters_inlines_property_function_definition(
                    to=to,
                    function_name=function_name,
                    annotations=annotations,
                    return_type=return_type,
                    get_expression=self._compute_get_expression(
                        property,
                        container_kind,
                        container_path,
                        storage_type,
                        storage_name,
                        storage_kind,
                    ),
                )

            if property.codegen_properties.computed_style_has_explicitly_set_storage_path:
                function_name = f"HasExplicitlySet{property.codegen_properties.computed_style_name_for_methods}"
                annotations = "inline "
                return_type = "bool"
                storage_type = "bool"
                storage_kind = "value"
                storage_name = property.codegen_properties.computed_style_has_explicitly_set_storage_name
                container_kind = property.codegen_properties.computed_style_has_explicitly_set_storage_container
                container_path = property.codegen_properties.computed_style_has_explicitly_set_storage_path

                self._generate_getters_inlines_property_function_definition(
                    to=to,
                    function_name=function_name,
                    annotations=annotations,
                    return_type=return_type,
                    get_expression=self._compute_get_expression(
                        property,
                        container_kind,
                        container_path,
                        storage_type,
                        storage_name,
                        storage_kind,
                    ),
                )

    def _generate_getters_inlines_function_definition_logical_axis(
        self, *, to: Writer, axis, getter_return_type, horizontal, vertical
    ):
        to.write(
            f"inline {getter_return_type} ComputedStyleProperties::Logical{axis.id_without_prefix}(WritingMode writingMode) const noexcept"
        )
        to.write(f"{{")
        with to.indent():
            to.write(
                f"return writingMode.IsHorizontal() ? {horizontal.codegen_properties.computed_style_getter}() : {vertical.codegen_properties.computed_style_getter}();"
            )
        to.write(f"}}")
        to.newline()

        to.write(f"inline {getter_return_type} ComputedStyleProperties::Logical{axis.id_without_prefix}() const noexcept")
        to.write(f"{{")
        with to.indent():
            to.write(f"return Logical{axis.id_without_prefix}(GetWritingMode());")
        to.write(f"}}")
        to.newline()

    def _generate_getters_inlines_function_definition_logical_side_start_end(
        self, *, to: Writer, prefix, edge, getter_return_type, left, right, top, bottom
    ):
        to.write(
            f"inline {getter_return_type} ComputedStyleProperties::{prefix.id_without_prefix}{edge}(WritingMode writingMode) const noexcept"
        )
        to.write(f"{{")
        with to.indent():
            to.write(f"if (writingMode.IsHorizontal())")
            with to.block():
                to.write(
                    f"return writingMode.IsInlineLeftToRight() ? {left.codegen_properties.computed_style_getter}() : {right.codegen_properties.computed_style_getter}();"
                )
            to.write(
                f"return writingMode.IsInlineTopToBottom() ? {top.codegen_properties.computed_style_getter}() : {bottom.codegen_properties.computed_style_getter}();"
            )
        to.write(f"}}")
        to.newline()

        to.write(f"inline {getter_return_type} ComputedStyleProperties::{prefix.id_without_prefix}{edge}() const noexcept")
        to.write(f"{{")
        with to.indent():
            to.write(f"return {prefix.id_without_prefix}{edge}(GetWritingMode());")
        to.write(f"}}")
        to.newline()

    def _generate_getters_inlines_function_definition_logical_side_before_after(
        self, *, to: Writer, prefix, edge, getter_return_type, left, right, top, bottom
    ):
        to.write(
            f"inline {getter_return_type} ComputedStyleProperties::{prefix.id_without_prefix}{edge}(WritingMode writingMode) const noexcept"
        )
        to.write(f"{{")
        with to.indent():
            to.write(f"switch (writingMode.BlockDirection())")
            to.write(f"{{")
            to.write(f"case FlowDirection::LeftToRight:")
            with to.indent():
                to.write(f"return {left.codegen_properties.computed_style_getter}();")
            to.write(f"case FlowDirection::RightToLeft:")
            with to.indent():
                to.write(f"return {right.codegen_properties.computed_style_getter}();")
            to.write(f"case FlowDirection::TopToBottom:")
            with to.indent():
                to.write(f"return {top.codegen_properties.computed_style_getter}();")
            to.write(f"case FlowDirection::BottomToTop:")
            with to.indent():
                to.write(f"return {bottom.codegen_properties.computed_style_getter}();")
            to.write(f"}}")
            to.write(f"krys_debug_assert_msg(false, \"Unexpected block direction\");")
            to.write(f"return {bottom.codegen_properties.computed_style_getter}();")
        to.write(f"}}")
        to.newline()

        to.write(f"inline {getter_return_type} ComputedStyleProperties::{prefix.id_without_prefix}{edge}() const noexcept")
        to.write(f"{{")
        with to.indent():
            to.write(f"return {prefix.id_without_prefix}{edge}(GetWritingMode());")
        to.write(f"}}")
        to.newline()

    def _generate_getters_inlines_function_definition_logical_side_left_right(
        self, *, to: Writer, prefix, edge, getter_return_type, left, right
    ):
        to.write(
            f"inline {getter_return_type} ComputedStyleProperties::{prefix.id_without_prefix}{edge}(WritingMode writingMode) const noexcept"
        )
        to.write(f"{{")
        with to.indent():
            to.write(f"if (writingMode.IsHorizontal())")
            with to.block():
                to.write(f"return {left.codegen_properties.computed_style_getter}();")
            to.write(f"return {right.codegen_properties.computed_style_getter}();")
        to.write(f"}}")
        to.newline()

        to.write(f"inline {getter_return_type} ComputedStyleProperties::{prefix.id_without_prefix}{edge}() const noexcept")
        to.write(f"{{")
        with to.indent():
            to.write(f"return {prefix.id_without_prefix}{edge}(GetWritingMode());")
        to.write(f"}}")
        to.newline()

    def _generate_getters_inlines_logical_property_function_definitions(self, *, to):
        for (
            property_group_name,
            property_group,
        ) in self.style_properties.logical_property_groups.items():
            if property_group["kind"] == "axis":
                horizontal = property_group["physical"]["horizontal"]
                vertical = property_group["physical"]["vertical"]

                # NOTE: Choice of which property we use here is arbitrary, they must always have the same types.
                getter_return_type = horizontal.getter_return_type

                self._generate_getters_inlines_function_definition_logical_axis(
                    to=to,
                    axis=horizontal,
                    getter_return_type=getter_return_type,
                    horizontal=horizontal,
                    vertical=vertical,
                )
                self._generate_getters_inlines_function_definition_logical_axis(
                    to=to,
                    axis=vertical,
                    getter_return_type=getter_return_type,
                    horizontal=vertical,
                    vertical=horizontal,
                )
            elif property_group["kind"] == "side":
                left = property_group["physical"]["left"]
                right = property_group["physical"]["right"]
                bottom = property_group["physical"]["bottom"]
                top = property_group["physical"]["top"]

                # NOTE: Choice of which property we use here is arbitrary, they must always have the same types.
                getter_return_type = left.getter_return_type

                prefix = Name(property_group_name)

                self._generate_getters_inlines_function_definition_logical_side_start_end(
                    to=to,
                    prefix=prefix,
                    edge="Start",
                    getter_return_type=getter_return_type,
                    left=left,
                    right=right,
                    top=top,
                    bottom=bottom,
                )
                self._generate_getters_inlines_function_definition_logical_side_start_end(
                    to=to,
                    prefix=prefix,
                    edge="End",
                    getter_return_type=getter_return_type,
                    left=right,
                    right=left,
                    top=bottom,
                    bottom=top,
                )
                self._generate_getters_inlines_function_definition_logical_side_before_after(
                    to=to,
                    prefix=prefix,
                    edge="Before",
                    getter_return_type=getter_return_type,
                    left=left,
                    right=right,
                    top=top,
                    bottom=bottom,
                )
                self._generate_getters_inlines_function_definition_logical_side_before_after(
                    to=to,
                    prefix=prefix,
                    edge="After",
                    getter_return_type=getter_return_type,
                    left=right,
                    right=left,
                    top=bottom,
                    bottom=top,
                )
                self._generate_getters_inlines_function_definition_logical_side_left_right(
                    to=to,
                    prefix=prefix,
                    edge="LogicalLeft",
                    getter_return_type=getter_return_type,
                    left=left,
                    right=top,
                )
                self._generate_getters_inlines_function_definition_logical_side_left_right(
                    to=to,
                    prefix=prefix,
                    edge="LogicalRight",
                    getter_return_type=getter_return_type,
                    left=right,
                    right=bottom,
                )

    def generate_style_computed_style_properties_getters_inlines_h(self):
        with open(
            self.generation_context.output_hpp_path("Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyleProperties+GettersInlines.hpp"),
            "w",
        ) as output_file:
            writer = Writer(output_file)

            writer.hpp_prelude(generator_name=GENERATOR_NAME)

            writer.write_block("""\
            #ifndef KRYS_COMPUTED_STYLE_PROPERTIES_GETTERS_INLINES_INCLUDE_TRAP
            #error "Please do not include this file anywhere except from ComputedStyle+GettersInlines.hpp."
            #endif
            """)

            writer.includes(
                headers=["Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyleProperties+GettersCustomInlines.hpp"],
            )

            with writer.namespace(namespace="krys::web::css"):
                self._generate_getters_inlines_property_function_definitions(to=writer)
                self._generate_getters_inlines_logical_property_function_definitions(to=writer)

    # Generate StyleComputedStyleProperties+SettersInlines.h

    def _generate_setters_inlines_property_function_definition(
        self,
        *,
        to: Writer,
        function_name,
        annotations,
        return_type,
        argument_type,
        argument_name,
        get_expression,
        set_expression,
    ):
        to.write(
            f"{annotations}{return_type} ComputedStyleProperties::{function_name}({argument_type} {argument_name}) noexcept"
        )
        to.write(f"{{")
        with to.indent():
            to.write(f"if ({argument_name} != {get_expression})")
            with to.block():
                to.write(f"{set_expression};")
                if return_type == "bool":
                    to.write(f"return true;")
            if return_type == "bool":
                to.write(f"return false;")
        to.write(f"}}")
        to.newline()

    def _generate_setters_inlines_property_function_definitions(self, *, to):
        for property in self.style_properties.all:
            if property.codegen_properties.skip_computed_style_setter:
                continue
            if property.codegen_properties.is_logical:
                continue
            if property.codegen_properties.longhands:
                continue
            if property.codegen_properties.coordinated_value_list_property:
                continue

            if not property.codegen_properties.computed_style_storage_path:
                raise Exception(f"Missing ComputedStyle storage path for property {property.id}.")

            if not property.codegen_properties.computed_style_setter_custom:
                function_name = property.codegen_properties.computed_style_setter
                annotations = property.setter_definition_annotations
                return_type = "void"
                argument_type = property.setter_argument_type
                argument_name = "value"
                storage_type = property.codegen_properties.computed_style_type
                storage_kind = property.codegen_properties.computed_style_storage_kind
                storage_name = property.codegen_properties.computed_style_storage_name
                container_kind = property.codegen_properties.computed_style_storage_container
                container_path = property.codegen_properties.computed_style_storage_path

                self._generate_setters_inlines_property_function_definition(
                    to=to,
                    function_name=function_name,
                    annotations=annotations,
                    return_type=return_type,
                    argument_type=argument_type,
                    argument_name=argument_name,
                    get_expression=self._compute_get_expression(
                        property,
                        container_kind,
                        container_path,
                        storage_type,
                        storage_name,
                        storage_kind,
                    ),
                    set_expression=self._compute_set_expression(
                        property,
                        container_kind,
                        container_path,
                        storage_type,
                        storage_name,
                        storage_kind,
                        argument_name,
                    ),
                )

            if property.codegen_properties.computed_style_has_explicitly_set_storage_path:
                function_name = f"SetHasExplicitlySet{property.codegen_properties.computed_style_name_for_methods}"
                annotations = "inline "
                return_type = "void"
                argument_type = "bool"
                argument_name = f"value"
                storage_type = "bool"
                storage_kind = "value"
                storage_name = property.codegen_properties.computed_style_has_explicitly_set_storage_name
                container_kind = property.codegen_properties.computed_style_has_explicitly_set_storage_container
                container_path = property.codegen_properties.computed_style_has_explicitly_set_storage_path

                self._generate_setters_inlines_property_function_definition(
                    to=to,
                    function_name=function_name,
                    annotations=annotations,
                    return_type=return_type,
                    argument_type=argument_type,
                    argument_name=argument_name,
                    get_expression=self._compute_get_expression(
                        property,
                        container_kind,
                        container_path,
                        storage_type,
                        storage_name,
                        storage_kind,
                    ),
                    set_expression=self._compute_set_expression(
                        property,
                        container_kind,
                        container_path,
                        storage_type,
                        storage_name,
                        storage_kind,
                        argument_name,
                    ),
                )

    def _generate_setters_inlines_function_definition_logical_axis(
        self, *, to: Writer, axis, setter_argument_type, horizontal, vertical
    ):
        to.write(
            f"inline void ComputedStyleProperties::SetLogical{axis.id_without_prefix}({setter_argument_type} value) noexcept"
        )
        to.write(f"{{")
        with to.indent():
            to.write(f"if (GetWritingMode().IsHorizontal())")
            with to.block():
                to.write(f"{horizontal.codegen_properties.computed_style_setter}(krys::move(value));")
            to.write(f"else")
            with to.block():
                to.write(f"{vertical.codegen_properties.computed_style_setter}(krys::move(value));")
        to.write(f"}}")
        to.newline()

    def _generate_setters_inlines_function_definition_logical_side_start_end(
        self,
        *,
        to: Writer,
        prefix,
        edge,
        setter_argument_type,
        left,
        right,
        top,
        bottom,
    ):
        to.write(f"inline void ComputedStyleProperties::Set{prefix.id_without_prefix}{edge}({setter_argument_type} value) noexcept")
        to.write(f"{{")
        with to.indent():
            to.write(f"if (GetWritingMode().IsHorizontal())")
            with to.block():
                to.write(f"if (GetWritingMode().IsInlineLeftToRight())")
                with to.block():
                    to.write(f"{left.codegen_properties.computed_style_setter}(krys::move(value));")
                to.write(f"else")
                with to.block():
                    to.write(f"{right.codegen_properties.computed_style_setter}(krys::move(value));")
            to.write(f"else")
            with to.block():
                to.write(f"if (GetWritingMode().IsInlineTopToBottom())")
                with to.block():
                    to.write(f"{top.codegen_properties.computed_style_setter}(krys::move(value));")
                to.write(f"else")
                with to.block():
                    to.write(f"{bottom.codegen_properties.computed_style_setter}(krys::move(value));")
        to.write(f"}}")
        to.newline()

    def _generate_setters_inlines_function_definition_logical_side_before_after(
        self,
        *,
        to: Writer,
        prefix,
        edge,
        setter_argument_type,
        left,
        right,
        top,
        bottom,
    ):
        to.write(f"inline void ComputedStyleProperties::Set{prefix.id_without_prefix}{edge}({setter_argument_type} value) noexcept")
        to.write(f"{{")
        with to.indent():
            to.write(f"switch (GetWritingMode().BlockDirection())")
            to.write(f"{{")
            to.write(f"case FlowDirection::LeftToRight:")
            with to.indent():
                to.write(f"return {left.codegen_properties.computed_style_setter}(krys::move(value));")
            to.write(f"case FlowDirection::RightToLeft:")
            with to.indent():
                to.write(f"return {right.codegen_properties.computed_style_setter}(krys::move(value));")
            to.write(f"case FlowDirection::TopToBottom:")
            with to.indent():
                to.write(f"return {top.codegen_properties.computed_style_setter}(krys::move(value));")
            to.write(f"case FlowDirection::BottomToTop:")
            with to.indent():
                to.write(f"return {bottom.codegen_properties.computed_style_setter}(krys::move(value));")
            to.write(f"}}")
        to.write(f"}}")
        to.newline()

    def _generate_setters_inlines_function_definition_logical_side_left_right(
        self, *, to: Writer, prefix, edge, setter_argument_type, left, right
    ):
        to.write(f"inline void ComputedStyleProperties::Set{prefix.id_without_prefix}{edge}({setter_argument_type} value) noexcept")
        to.write(f"{{")
        with to.indent():
            to.write(f"if (GetWritingMode().IsHorizontal())")
            with to.block():
                to.write(f"{left.codegen_properties.computed_style_setter}(krys::move(value));")
            to.write(f"else")
            with to.block():
                to.write(f"{right.codegen_properties.computed_style_setter}(krys::move(value));")
        to.write(f"}}")
        to.newline()

    def _generate_setters_inlines_logical_property_function_definitions(self, *, to: Writer):
        for (
            property_group_name,
            property_group,
        ) in self.style_properties.logical_property_groups.items():
            if property_group["kind"] == "axis":
                horizontal = property_group["physical"]["horizontal"]
                vertical = property_group["physical"]["vertical"]

                # NOTE: Choice of which property we use here is arbitrary, they must always have the same types.
                setter_argument_type = horizontal.setter_argument_type

                self._generate_setters_inlines_function_definition_logical_axis(
                    to=to,
                    axis=horizontal,
                    setter_argument_type=setter_argument_type,
                    horizontal=horizontal,
                    vertical=vertical,
                )
                self._generate_setters_inlines_function_definition_logical_axis(
                    to=to,
                    axis=vertical,
                    setter_argument_type=setter_argument_type,
                    horizontal=vertical,
                    vertical=horizontal,
                )

            elif property_group["kind"] == "side":
                left = property_group["physical"]["left"]
                right = property_group["physical"]["right"]
                bottom = property_group["physical"]["bottom"]
                top = property_group["physical"]["top"]

                # NOTE: Choice of which property we use here is arbitrary, they must always have the same types.
                setter_argument_type = left.setter_argument_type

                prefix = Name(property_group_name)

                self._generate_setters_inlines_function_definition_logical_side_start_end(
                    to=to,
                    prefix=prefix,
                    edge="Start",
                    setter_argument_type=setter_argument_type,
                    left=left,
                    right=right,
                    top=top,
                    bottom=bottom,
                )
                self._generate_setters_inlines_function_definition_logical_side_start_end(
                    to=to,
                    prefix=prefix,
                    edge="End",
                    setter_argument_type=setter_argument_type,
                    left=right,
                    right=left,
                    top=bottom,
                    bottom=top,
                )
                self._generate_setters_inlines_function_definition_logical_side_before_after(
                    to=to,
                    prefix=prefix,
                    edge="Before",
                    setter_argument_type=setter_argument_type,
                    left=left,
                    right=right,
                    top=top,
                    bottom=bottom,
                )
                self._generate_setters_inlines_function_definition_logical_side_before_after(
                    to=to,
                    prefix=prefix,
                    edge="After",
                    setter_argument_type=setter_argument_type,
                    left=right,
                    right=left,
                    top=bottom,
                    bottom=top,
                )
                self._generate_setters_inlines_function_definition_logical_side_left_right(
                    to=to,
                    prefix=prefix,
                    edge="LogicalLeft",
                    setter_argument_type=setter_argument_type,
                    left=left,
                    right=top,
                )
                self._generate_setters_inlines_function_definition_logical_side_left_right(
                    to=to,
                    prefix=prefix,
                    edge="LogicalRight",
                    setter_argument_type=setter_argument_type,
                    left=right,
                    right=bottom,
                )

    def generate_style_computed_style_properties_setters_inlines_h(self):
        with open(
            self.generation_context.output_hpp_path("Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyleProperties+SettersInlines.hpp"),
            "w",
        ) as output_file:
            writer = Writer(output_file)

            writer.hpp_prelude(generator_name=GENERATOR_NAME)

            writer.write_block("""\
                #ifndef KRYS_COMPUTED_STYLE_PROPERTIES_SETTERS_INLINES_INCLUDE_TRAP
                #error "Please do not include this file anywhere except from ComputedStyle+SettersInlines.hpp."
                #endif
            """)

            writer.includes(
                headers=[
                    "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyleProperties+SettersCustomInlines.hpp",
                ],
            )

            with writer.namespace(namespace="krys::web::css"):
                self._generate_setters_inlines_property_function_definitions(to=writer)
                self._generate_setters_inlines_logical_property_function_definitions(to=writer)

    # Generate Css/Properties/Computed/InitialValues.hpp

    def _generate_initial_inlines_function_definition(
        self,
        *,
        to: Writer,
        function_name,
        annotations,
        return_type,
        initial_expression,
        requires_using_namespace_css_literals,
    ):
        to.write(f"KRYS_NODISCARD {annotations}{return_type} {function_name}() noexcept")
        to.write(f"{{")
        with to.indent():
            if requires_using_namespace_css_literals:
                to.write(f"using namespace css::literals;")
            to.write(f"return {initial_expression};")
        to.write(f"}}")
        to.newline()

    def _generate_initial_inlines_property_function_definitions(self, *, to: Writer):
        for property in self.style_properties.all:
            if property.codegen_properties.skip_computed_style_initial:
                continue
            if property.codegen_properties.is_logical:
                continue
            if property.codegen_properties.longhands:
                continue
            if property.codegen_properties.coordinated_value_list_property:
                continue

            if not property.codegen_properties.computed_style_initial_custom:
                function_name = property.codegen_properties.computed_style_initial
                annotations = property.initial_definition_annotations
                return_type = property.initial_return_type
                assert property.initial is not None, f"Property {property.id} has no initial value."
                requires_using_namespace_css_literals = property.initial.requires_using_namespace_css_literals

                self._generate_initial_inlines_function_definition(
                    to=to,
                    function_name=function_name,
                    annotations=annotations,
                    return_type=return_type,
                    initial_expression=self._compute_initial_expression(property),
                    requires_using_namespace_css_literals=requires_using_namespace_css_literals,
                )

    # The header under include/ that defines a custom initial value function.
    @staticmethod
    def _header_defining_function(function_name: str):
        definition = re.compile(rf"^\s*(?:KRYS_NODISCARD\s+)?(?:constexpr|inline)[^;{{]*\b{function_name}\(\)\s*noexcept\s*$", re.M)
        css_dir = os.path.join(GenerateComputedStyleStorage.INCLUDE_DIR, "Krystal.Web", "Css")
        matches = []
        for directory, _, files in os.walk(css_dir):
            for file_name in files:
                path = os.path.join(directory, file_name)
                with open(path, encoding="utf-8-sig") as header:
                    if definition.search(header.read()):
                        matches.append(os.path.relpath(path, GenerateComputedStyleStorage.INCLUDE_DIR).replace(os.sep, "/"))
        if len(matches) != 1:
            raise Exception(f"Expected one header defining the custom '{function_name}', found {matches}.")
        return matches[0]

    def generate_style_computed_style_properties_initial_inlines_h(self):
        properties = [
            p
            for p in self.style_properties.all
            if not p.codegen_properties.skip_computed_style_initial
            and not p.codegen_properties.is_logical
            and not p.codegen_properties.longhands
            and not p.codegen_properties.coordinated_value_list_property
        ]
        storage = GenerateComputedStyleStorage(self.generation_context)
        headers = set()
        for property in properties:
            if property.codegen_properties.computed_style_initial_custom:
                headers.add(self._header_defining_function(property.codegen_properties.computed_style_initial))
            elif property.initial_return_type not in ("bool", "float", "int"):
                headers.add(storage._header_for_type(property.initial_return_type))

        with open(
            self.generation_context.output_hpp_path("Krystal.Web/Css/Properties/Computed/InitialValues.hpp"),
            "w",
        ) as output_file:
            writer = Writer(output_file)
            writer.hpp_prelude(
                generator_name=GENERATOR_NAME,
                headers=["Krystal.Core/Attributes.hpp", "Krystal.Web/Css/Values/Units/UnitConstant.hpp"]
                + sorted(headers),
            )
            writer.write("// Each longhand's initial value, computed. Those that can't be generated from the declared initial")
            writer.write("// value are defined by hand with their types, which this includes.")
            writer.newline()
            with writer.namespace(namespace="krys::web::css::computed"):
                self._generate_initial_inlines_property_function_definitions(to=writer)


# Generates `StyleChangedAnimatablePropertiesGenerated.cpp`.
class GenerateStyleChangedAnimatablePropertiesGenerated:
    def __init__(self, generation_context: GenerationContext):
        self.generation_context = generation_context

    @property
    def properties_and_descriptors(self):
        return self.generation_context.properties_and_descriptors

    @property
    def style_properties(self):
        return self.generation_context.properties_and_descriptors.style_properties

    def generate(self):
        self.generate_style_changed_animatable_properties_generated_cpp()

    def _generate_conservatively_collect_changed_animatable_properties_opaque(
        self, *, to: Writer, tree_node, generated_children, function_name
    ):
        assert tree_node.kind == "opaque"
        assert not tree_node.children

        to.write(f"static void {function_name}(const auto &, const auto &, CSSPropertiesBitSet &changingProperties) noexcept")
        to.write(f"{{")

        with to.indent():
            animatable_properties = set()
            non_animatable_properties = set()

            for property in tree_node.properties:
                if not property.is_animatable:
                    non_animatable_properties.add(property)
                else:
                    animatable_properties.add(property)

            for property in sorted(animatable_properties, key=lambda x: x.id):
                to.write(f"changingProperties.Set(css::{property.id});")

            if non_animatable_properties:
                to.newline()
                to.write("// Non-animatable properties:")
                for property in sorted(non_animatable_properties, key=lambda x: x.id):
                    to.write(f"// SKIPPED '{property}' - {property.animation_type}")

        to.write(f"}}")
        to.newline()

    def _generate_conservatively_collect_changed_animatable_properties_function(
        self, *, to: Writer, tree_node, generated_children, function_name
    ):
        # Special case `opaque` nodes, as they can only have very specific kinds of children.
        if tree_node.kind == "opaque":
            self._generate_conservatively_collect_changed_animatable_properties_opaque(
                to=to,
                tree_node=tree_node,
                generated_children=generated_children,
                function_name=function_name,
            )
            return

        to.write(f"static void {function_name}(const auto &a, const auto &b, CSSPropertiesBitSet &changingProperties) noexcept")
        to.write(f"{{")

        with to.indent():
            # Partition children into 'data', 'opaque', and 'struct', based on the what kind of container the child is.
            # Each of these have a slightly different dispatch needs.
            data_children = []
            opaque_children = []
            struct_children = []

            for child in sorted(generated_children, key=lambda x: x.name):
                if child.kind == "data":
                    data_children.append(child)
                elif child.kind == "opaque":
                    opaque_children.append(child)
                else:
                    struct_children.append(child)

            animatable_properties = []
            non_animatable_properties = []

            for property in sorted(tree_node.properties, key=lambda x: x.id):
                if not property.is_animatable:
                    non_animatable_properties.append(property)
                else:
                    animatable_properties.append(property)

            # Generate the "data" children, which require an additional check.
            for child in data_children:
                child_function_name = Name(f"{function_name}_{child.name}").id_without_prefix
                child_value_getter = f"{child.name}"

                # For "data" nodes, first check if both point to the same object.
                to.write(f"if (a.{child_value_getter}.get() != b.{child_value_getter}.get())")
                with to.indent():
                    to.write(
                        f"{child_function_name}(*a.{child_value_getter}, *b.{child_value_getter}, changingProperties);"
                    )

            if data_children and opaque_children:
                to.newline()

            # Generate the "opaque" children, which also require an additional check.
            for child in opaque_children:
                child_function_name = Name(f"{function_name}_{child.name}").id_without_prefix
                child_value_getter = f"{child.name}"

                to.write(f"if (a.{child_value_getter} != b.{child_value_getter})")
                with to.indent():
                    to.write(
                        f"{child_function_name}(a.{child_value_getter}, b.{child_value_getter}, changingProperties);"
                    )

            if (data_children or opaque_children) and struct_children:
                to.newline()

            # Generate the "struct" children, which get called without any check.
            for child in struct_children:
                child_function_name = Name(f"{function_name}_{child.name}").id_without_prefix
                child_value_getter = f"{child.name}"

                to.write(f"{child_function_name}(a.{child_value_getter}, b.{child_value_getter}, changingProperties);")

            if (data_children or opaque_children or struct_children) and animatable_properties:
                to.newline()

            # Generate the animatable property children.
            for property in animatable_properties:
                if property.codegen_properties.computed_style_changed_for_animation_custom:
                    to.write(
                        f"ChangedAnimatablePropertiesCustom::ConservativelyCollectChangedAnimatablePropertiesFor{property.id_without_prefix}(a, b, changingProperties);"
                    )
                    continue

                expression = None
                if tree_node.kind == "data":
                    expression = f"{property.codegen_properties.computed_style_storage_name}"
                elif tree_node.kind == "struct":
                    expression = f"{property.codegen_properties.computed_style_storage_name}"
                elif tree_node.kind in ("physical-group", "wrapped-physical-group"):
                    expression = (
                        f"{Name(property.codegen_properties.logical_property_group.resolver).id_without_prefix}()"
                    )
                assert type(expression) is str, f"Expected expression to be a string, got {type(expression)}"

                access = "->" if tree_node.kind == "wrapped-physical-group" else "."
                to.write(f"if (a{access}{expression} != b{access}{expression})")
                with to.indent():
                    to.write(f"changingProperties.Set(css::{property.id});")

            # Print out comments detailing the non-animatable properties that were skipped.
            if non_animatable_properties:
                to.newline()
                to.write("// Non-animatable properties:")
                for property in non_animatable_properties:
                    to.write(f"// SKIPPED '{property}' - {property.animation_type}")

        to.write(f"}}")
        to.newline()

    def _generate_conservatively_collect_changed_animatable_properties_recursive(
        self, *, to: Writer, tree_node, function_name
    ):
        # First, recursively generate the collection functions for all child nodes, assuring they are callable.
        generated_children = []

        for child in tree_node.children.values():
            child_function_name = Name(f"{function_name}_{child.name}").id_without_prefix

            did_generate = self._generate_conservatively_collect_changed_animatable_properties_recursive(
                to=to, tree_node=child, function_name=child_function_name
            )

            if did_generate:
                generated_children.append(child)

        # If we didn't generate any callable children, and we don't have any animatable properties, there is nothing to generate here.
        if not generated_children and not any(property.is_animatable for property in tree_node.properties):
            return False

        # Second, generate the function for this tree node.
        self._generate_conservatively_collect_changed_animatable_properties_function(
            to=to,
            tree_node=tree_node,
            generated_children=generated_children,
            function_name=function_name,
        )
        return True

    def _generate_conservatively_collect_changed_animatable_properties(self, *, to: Writer):
        to.write(f"class ChangedAnimatablePropertiesFunctions final {{")
        to.write(f"public:")

        with to.indent():
            function_name = "Collect"
            root = self.properties_and_descriptors.computed_style_storage_model

            self._generate_conservatively_collect_changed_animatable_properties_recursive(
                to=to, tree_node=root, function_name=function_name
            )

        to.write(f"}};")
        to.newline()

        to.write(
            f"void ChangedAnimatablePropertiesGenerated::ConservativelyCollectChangedAnimatableProperties(const ComputedStyle &a, const ComputedStyle &b, CSSPropertiesBitSet &changingProperties) noexcept"
        )
        to.write(f"{{")

        with to.indent():
            to.write(f"ChangedAnimatablePropertiesFunctions::Collect(a, b, changingProperties);")

        to.write(f"}}")
        to.newline()

    def generate_style_changed_animatable_properties_generated_cpp(self):
        with open(
            self.generation_context.output_cpp_path("Css/Transitions/ChangedAnimatablePropertiesGenerated.cpp"),
            "w",
        ) as output_file:
            writer = Writer(output_file)

            writer.cpp_prelude(
                generator_name=GENERATOR_NAME,
                for_header="Krystal.Web/Css/Transitions/ChangedAnimatablePropertiesGenerated.hpp",
                headers=[
                    "Krystal.Web/Css/Transitions/ChangedAnimatablePropertiesCustom.hpp",
                ],
            )
            with writer.namespace(namespace="krys::web::css"):
                self._generate_conservatively_collect_changed_animatable_properties(to=writer)


# endregion
