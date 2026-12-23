/**************************************************************************/
/*  import_profile.cpp                                                    */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             REDOT ENGINE                               */
/*                        https://redotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2024-present Redot Engine contributors                   */
/*                                          (see REDOT_AUTHORS.md)        */
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

/**
 * @file import_profile.cpp
 *
 * Implements reusable importer-specific option profiles.
 */

#include "import_profile.h"

void ImportProfile::set_importer_name(const String &p_name) {
	importer_name = p_name;
}

String ImportProfile::get_importer_name() const {
	return importer_name;
}

void ImportProfile::set_options(const Dictionary &p_options) {
	options = p_options;
}

Dictionary ImportProfile::get_options() const {
	return options;
}

bool ImportProfile::apply_to_options(const Ref<ResourceImporter> &p_importer, const String &p_path, Dictionary &r_options, int &r_applied_count) const {
	r_applied_count = 0;

	if (p_importer.is_null()) {
		return false;
	}

	if (p_importer->get_importer_name() != importer_name) {
		return false;
	}

	List<ResourceImporter::ImportOption> available_options;
	p_importer->get_import_options(p_path, &available_options);

	HashMap<StringName, Variant> option_defaults;

	for (const ResourceImporter::ImportOption &E : available_options) {
		option_defaults[E.option.name] = E.default_value;
	}

	for (const KeyValue<Variant, Variant> &E : options) {
		StringName option_name = E.key;

		if (!option_defaults.has(option_name)) {
			continue;
		}

		Variant::Type expected_type = option_defaults[option_name].get_type();

		if (expected_type != Variant::NIL && E.value.get_type() != expected_type) {
			continue;
		}

		r_options[option_name] = E.value;
		r_applied_count++;
	}

	return true;
}

void ImportProfile::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_importer_name", "name"), &ImportProfile::set_importer_name);
	ClassDB::bind_method(D_METHOD("get_importer_name"), &ImportProfile::get_importer_name);

	ClassDB::bind_method(D_METHOD("set_options", "options"), &ImportProfile::set_options);
	ClassDB::bind_method(D_METHOD("get_options"), &ImportProfile::get_options);

	ADD_PROPERTY(PropertyInfo(Variant::STRING, "importer_name"), "set_importer_name", "get_importer_name");

	ADD_PROPERTY(PropertyInfo(Variant::DICTIONARY, "options"), "set_options", "get_options");
}
