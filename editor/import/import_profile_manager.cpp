/**************************************************************************/
/*  import_profile_manager.cpp                                            */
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
 * @file import_profile_manager.cpp
 *
 * Implements project-wide import profile assignment and lookup.
 */

#include "import_profile_manager.h"

#include "core/config/project_settings.h"
#include "core/io/config_file.h"
#include "core/io/resource_loader.h"
#include "editor/file_system/editor_file_system.h"

const String ImportProfileManager::ASSIGNMENTS_SETTING = "import_profiles/assignments";

Mutex ImportProfileManager::cache_mutex;
HashMap<String, ImportProfileManager::ProfileData> ImportProfileManager::profile_cache;
HashMap<String, ImportProfileManager::OverrideData> ImportProfileManager::override_cache;

String ImportProfileManager::normalize_path(const String &p_path) {
	String path = p_path.replace("\\", "/").simplify_path();

	if (!path.begins_with("res://")) {
		path = "res://" + path.trim_prefix("/");
	}

	while (path.ends_with("/") && path != "res://") {
		path = path.substr(0, path.length() - 1);
	}

	return path;
}

Dictionary ImportProfileManager::get_assignments() {
	ProjectSettings *settings = ProjectSettings::get_singleton();

	if (!settings->has_setting(ASSIGNMENTS_SETTING)) {
		return Dictionary();
	}

	Variant value = settings->get_setting(ASSIGNMENTS_SETTING);

	if (value.get_type() != Variant::DICTIONARY) {
		return Dictionary();
	}

	return value;
}

void ImportProfileManager::initialize() {
	refresh_cache();
}

void ImportProfileManager::refresh_cache() {
	Dictionary saved_overrides;

	ProjectSettings *settings = ProjectSettings::get_singleton();

	if (settings->has_setting("import_profiles/overrides")) {
    	Variant value = settings->get_setting("import_profiles/overrides");

    	if (value.get_type() == Variant::DICTIONARY) {
        	saved_overrides = value;
    	}
	}
	Dictionary assignments = get_assignments();

	HashMap<String, ProfileData> new_cache;
	HashMap<String, ProfileData> loaded_profiles;

	for (const KeyValue<Variant, Variant> &E : assignments) {
		if (E.key.get_type() != Variant::STRING && E.key.get_type() != Variant::STRING_NAME) {
			continue;
		}

		if (E.value.get_type() != Variant::STRING) {
			continue;
		}

		String assignment_path = normalize_path(E.key);
		String profile_path = E.value;

		if (profile_path.is_empty()) {
			continue;
		}

		ProfileData data;

		if (loaded_profiles.has(profile_path)) {
			data = loaded_profiles[profile_path];
		} else {
			Ref<ImportProfile> profile = ResourceLoader::load(profile_path, "ImportProfile");

			if (profile.is_null()) {
				continue;
			}

			data.importer_name = profile->get_importer_name();
			data.profile_path = profile_path;
			data.options = profile->get_options();

			loaded_profiles[profile_path] = data;
		}

		new_cache[assignment_path] = data;
	}

	HashMap<String, OverrideData> new_override_cache;

	for (const KeyValue<Variant, Variant> &E : saved_overrides) {
    	if (E.key.get_type() != Variant::STRING) {
        	continue;
    	}

    	if (E.value.get_type() != Variant::DICTIONARY) {
        	continue;
    	}

    	Dictionary entry = E.value;

    	String importer_name = entry.get("importer_name", "");
    	Variant options_value = entry.get("options", Dictionary());

    	if (importer_name.is_empty() || options_value.get_type() != Variant::DICTIONARY) {
        	continue;
    	}

    	OverrideData data;
    	data.importer_name = importer_name;
    	data.options = options_value;

    	new_override_cache[normalize_path(E.key)] = data;
	}

	MutexLock lock(cache_mutex);
	profile_cache = new_cache;
	override_cache = new_override_cache;
}

bool ImportProfileManager::has_profile_assignment(const String &p_path) {
	String path = normalize_path(p_path);
	Dictionary assignments = get_assignments();

	return assignments.has(path);
}

Error ImportProfileManager::assign_profile(const String &p_path, const Ref<ImportProfile> &p_profile) {
	if (p_profile.is_null()) {
		return ERR_INVALID_PARAMETER;
	}

	if (p_profile->get_importer_name().is_empty()) {
		return ERR_INVALID_PARAMETER;
	}

	String profile_path = p_profile->get_path();

	if (profile_path.is_empty() || !profile_path.begins_with("res://")) {
		return ERR_INVALID_PARAMETER;
	}

	String path = normalize_path(p_path);

	Dictionary assignments = get_assignments();
	assignments[path] = profile_path;

	ProjectSettings *settings = ProjectSettings::get_singleton();
	settings->set_setting(ASSIGNMENTS_SETTING, assignments);

	Error err = settings->save();

	if (err == OK) {
		refresh_cache();
	}

	return err;
}

Error ImportProfileManager::clear_profile_assignment(const String &p_path) {
	String path = normalize_path(p_path);

	Dictionary assignments = get_assignments();

	if (!assignments.has(path)) {
		return OK;
	}

	assignments.erase(path);

	ProjectSettings *settings = ProjectSettings::get_singleton();
	settings->set_setting(ASSIGNMENTS_SETTING, assignments);

	Error err = settings->save();

	if (err == OK) {
		refresh_cache();
	}

	return err;
}

Dictionary ImportProfileManager::get_profile_options_for_path(const String &p_path, const String &p_importer_name) {
    String path = normalize_path(p_path);

    Vector<String> hierarchy;

    while (!path.is_empty()) {
        hierarchy.push_back(path);

        if (path == "res://") {
            break;
        }

        String parent = path.get_base_dir();

        if (parent == path || parent.is_empty()) {
            break;
        }

        path = parent;
    }

    Dictionary result;

    MutexLock lock(cache_mutex);

    // The hierarchy is stored from most specific to least specific.
    // Iterate backwards so more specific assignments override earlier ones.
    for (int i = hierarchy.size() - 1; i >= 0; i--) {
        const String &entry = hierarchy[i];

        if (!profile_cache.has(entry)) {
            continue;
        }

        const ProfileData &data = profile_cache[entry];

        if (data.importer_name != p_importer_name) {
            continue;
        }

        for (const KeyValue<Variant, Variant> &E : data.options) {
            result[E.key] = E.value;
        }
    }

	if (override_cache.has(normalize_path(p_path))) {
    	const OverrideData &overrides = override_cache[normalize_path(p_path)];

    	if (overrides.importer_name == p_importer_name) {
        	for (const KeyValue<Variant, Variant> &E : overrides.options) {
            	result[E.key] = E.value;
        	}
    	}
	}

    return result;
}

Error ImportProfileManager::apply_profile_to_files(const Vector<String> &p_paths) {
	Vector<String> files_to_reimport;

	for (const String &path : p_paths) {
		Ref<ConfigFile> config;
		config.instantiate();

		Error err = config->load(path + ".import", true);
		if (err != OK) {
			continue;
		}

		String importer_name = config->get_value("remap", "importer", "");

		if (importer_name.is_empty() || importer_name == "keep" || importer_name == "skip") {
			continue;
		}

		Ref<ResourceImporter> importer = ResourceFormatImporter::get_singleton()->get_importer_by_name(importer_name);

		if (importer.is_null()) {
			continue;
		}

		Dictionary profile_options = get_profile_options_for_path(path, importer_name);

		if (profile_options.is_empty()) {
			continue;
		}

		List<ResourceImporter::ImportOption> available_options;
		importer->get_import_options(path, &available_options);

		bool changed = false;

		for (const ResourceImporter::ImportOption &E : available_options) {
			if (!profile_options.has(E.option.name)) {
				continue;
			}

			Variant value = profile_options[E.option.name];

			if (E.default_value.get_type() != Variant::NIL && value.get_type() != E.default_value.get_type()) {
				continue;
			}

			config->set_value("params", E.option.name, value);
			changed = true;
		}

		if (!changed) {
			continue;
		}

		err = config->save(path + ".import", true);

		if (err != OK) {
			return err;
		}

		files_to_reimport.push_back(path);
	}

	if (files_to_reimport.is_empty()) {
		return ERR_DOES_NOT_EXIST;
	}

	EditorFileSystem::get_singleton()->reimport_files(files_to_reimport);

	return OK;
}

String ImportProfileManager::get_profile_path_for_path(const String &p_path, const String &p_importer_name) {
    String path = normalize_path(p_path);

    MutexLock lock(cache_mutex);

    // Search from the asset upwards. The first matching assignment
    // is the most specific profile and is the one we want to edit.
    while (!path.is_empty()) {
        if (profile_cache.has(path)) {
            const ProfileData &data = profile_cache[path];

            if (data.importer_name == p_importer_name) {
                return data.profile_path;
            }
        }

        if (path == "res://") {
            break;
        }

        String parent = path.get_base_dir();

        if (parent == path || parent.is_empty()) {
            break;
        }

        path = parent;
    }

    return String();
}

Error ImportProfileManager::set_asset_overrides(const String &p_path, const String &p_importer_name, const Dictionary &p_options) {
    if (p_importer_name.is_empty()) {
        return ERR_INVALID_PARAMETER;
    }

    String path = normalize_path(p_path);

    ProjectSettings *settings = ProjectSettings::get_singleton();

    Dictionary overrides;

    if (settings->has_setting("import_profiles/overrides")) {
        Variant value = settings->get_setting("import_profiles/overrides");

        if (value.get_type() == Variant::DICTIONARY) {
            overrides = value;
        }
    }

    Dictionary entry;
    entry["importer_name"] = p_importer_name;
    entry["options"] = p_options;

    overrides[path] = entry;

    settings->set_setting("import_profiles/overrides", overrides);

    Error err = settings->save();

    if (err == OK) {
        refresh_cache();
    }

    return err;
}

Error ImportProfileManager::clear_asset_overrides(const String &p_path) {
    String path = normalize_path(p_path);

    ProjectSettings *settings = ProjectSettings::get_singleton();

    if (!settings->has_setting("import_profiles/overrides")) {
        return OK;
    }

    Variant value = settings->get_setting("import_profiles/overrides");

    if (value.get_type() != Variant::DICTIONARY) {
        return OK;
    }

    Dictionary overrides = value;

    if (!overrides.has(path)) {
        return OK;
    }

    overrides.erase(path);

    settings->set_setting("import_profiles/overrides", overrides);

    Error err = settings->save();

    if (err == OK) {
        refresh_cache();
    }

    return err;
}
