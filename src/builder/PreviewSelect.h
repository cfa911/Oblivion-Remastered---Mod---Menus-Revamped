#pragma once
// In-game Pack Builder Phase 4: what the "Preview colours" button shows (owner rules 2026-11-28, KB
// mods/menus-revamped/evidence/in-game-pack-builder-plan.md Status). Pure: the window keeps three colour models - the session
// start (the first file read this game session), the window's model (the edits) and "shown" (what the open menus were told);
// the live preview (LivePreview.h) only ever receives shown's text.
// - Preview press: the roles (Colours tab groups) changed since the session start go into shown; Advanced elements with their
//   own value stay as shown has them; elements outside the roles never change on a press.
// - page (paper) roles only get lighter or darker: the session-start colour of each member, scaled in linear light by the
//   role's luminance change (hue kept), never the picked colour itself.
// - the Runtime tab keys go into shown at once on every edit (no press).
// Nothing here is stored: shown lives in memory and is gone on relaunch. Tests: tests/ingame_preview_select_tests.cpp.
// SPDX-License-Identifier: GPL-3.0-or-later
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <string_view>
#include <vector>

#include "builder/ColourModel.h"

namespace builder::preview
{
	// the page roles: brightness only
	inline bool IsPageRole(std::string_view a_role) { return a_role == "paperShadow" || a_role == "paperLight"; }

	namespace detail
	{
		inline bool SameRgb(const std::array<double, 3>& a_a, const std::array<double, 3>& a_b)
		{
			for (size_t i = 0; i < 3; ++i)
				if (!(std::fabs(a_a[i] - a_b[i]) <= model::kTolerance)) return false;
			return true;
		}

		inline double LinearY(const std::array<double, 3>& a_rgb)   // relative luminance in linear light (sRGB 0-255 in)
		{
			return 0.2126 * model::Linear(a_rgb[0]) + 0.7152 * model::Linear(a_rgb[1]) + 0.0722 * model::Linear(a_rgb[2]);
		}

		inline std::string Short(const char* a_label)   // "Body text (all menus)" -> "Body text"
		{
			std::string s(a_label);
			const auto  cut = s.find(" (");
			return cut == std::string::npos ? s : s.substr(0, cut);
		}

		inline void Copy(model::ColourModel& a_to, const model::ColourModel& a_from, const std::string& a_key)
		{
			std::string error;
			a_to.SetText(a_key, a_from.Text(a_key), error);
		}
	}

	// the roles whose colour differs between the session start and the window's model, in Roles() order
	inline std::vector<std::string> ChangedRoles(const model::ColourModel& a_start, const model::ColourModel& a_now)
	{
		std::vector<std::string> out;
		for (const auto& r : model::Roles())
			if (!detail::SameRgb(a_start.RoleValue(r.key), a_now.RoleValue(r.key))) out.emplace_back(r.key);
		return out;
	}

	// a page member: its session-start value (sRGB 0-255, or one grey) scaled in linear light by Y(now role) / Y(start role)
	inline model::Value Brighter(const model::Value& a_start, const std::array<double, 3>& a_roleStart, const std::array<double, 3>& a_roleNow)
	{
		const double from = detail::LinearY(a_roleStart), to = detail::LinearY(a_roleNow);
		model::Value out = a_start;
		const int    n = std::min(a_start.n, 3);
		for (int i = 0; i < n; ++i) {
			const double l = from > 1e-9 ? model::Linear(a_start.v[i]) * (to / from) : to;   // from black: a neutral grey
			out.v[i] = std::max(0.0, std::min(255.0, model::PyRound(model::SrgbExact(l))));
		}
		return out;
	}

	// Preview press: the changed roles into a_shown (a role set back to its start: its start values); returns the changed
	// roles' short labels (the status line names them)
	inline std::vector<std::string> Press(model::ColourModel& a_shown, const model::ColourModel& a_start, const model::ColourModel& a_now)
	{
		std::vector<std::string> labels;
		for (const auto& r : model::Roles()) {
			const bool changed = !detail::SameRgb(a_start.RoleValue(r.key), a_now.RoleValue(r.key));
			if (changed) labels.push_back(detail::Short(r.label));
			for (const auto& m : r.members) {
				if (a_now.IsOwn(m)) continue;   // Advanced: its own value is never previewed
				if (!changed) {
					detail::Copy(a_shown, a_start, m);
					continue;
				}
				const auto kind = a_now.ByKey(m).kind;
				if (IsPageRole(r.key)) {
					if (kind != model::Kind::Rgb && kind != model::Kind::Grey) continue;   // not 0-255: left as shown
					std::string error;
					a_shown.SetText(m, model::Join(Brighter(a_start.ByKey(m).value, a_start.RoleValue(r.key), a_now.RoleValue(r.key))), error);
				} else {
					detail::Copy(a_shown, a_now, m);
				}
			}
		}
		return labels;
	}

	// every edit: the Runtime tab keys into a_shown; true when one of them changed
	inline bool Runtime(model::ColourModel& a_shown, const model::ColourModel& a_now)
	{
		bool changed = false;
		for (const auto& g : model::RuntimeGroups())
			for (const auto& k : g.keys) {
				if (a_shown.Text(k) == a_now.Text(k)) continue;
				detail::Copy(a_shown, a_now, k);
				changed = true;
			}
		return changed;
	}

	// the status line after a press
	inline std::string StatusLine(const std::vector<std::string>& a_labels)
	{
		if (a_labels.empty()) return "Nothing to preview: no colour group changed this session.";
		std::string names;
		for (const auto& l : a_labels) names += (names.empty() ? "" : ", ") + l;
		return "Previewing " + std::to_string(a_labels.size()) + (a_labels.size() == 1 ? " changed group" : " changed groups") +
		       " in the open menus: " + names + ". Not saved: gone after a game restart.";
	}
}
