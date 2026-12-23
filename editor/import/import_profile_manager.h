/**************************************************************************/
/*  import_profile_manager.h                                              */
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

#pragma once

/**
 * @file import_profile_manager.h
 *
 * Manages reusable import profiles and their file/directory assignments.
 */

#include "core/io/resource_importer.h"
#include "core/os/mutex.h"
#include "editor/import/import_profile.h"

class ImportProfileManager {
	struct ProfileData {
		String importer_name;
		String profile_path;
		Dictionary options;
	};

	struct OverrideData {
    	String importer_name;
    	Dictionary options;
	};

	static Mutex cache_mutex;
	static HashMap<String, ProfileData> profile_cache;
	static HashMap<String, OverrideData> override_cache;

	static const String ASSIGNMENTS_SETTING;

public:
	static void initialize();
	static void refresh_cache();

	static String normalize_path(const String &p_path);

	static Dictionary get_assignments();

	static bool has_profile_assignment(const String &p_path);

	static Error assign_profile(const String &p_path, const Ref<ImportProfile> &p_profile);

	static Error clear_profile_assignment(const String &p_path);

	static Dictionary get_profile_options_for_path(const String &p_path, const String &p_importer_name);

	static Error apply_profile_to_files(const Vector<String> &p_paths);

	static String get_profile_path_for_path(const String &p_path, const String &p_importer_name);

	static Error set_asset_overrides(const String &p_path, const String &p_importer_name, const Dictionary &p_options);

	static Error clear_asset_overrides(const String &p_path);
};
