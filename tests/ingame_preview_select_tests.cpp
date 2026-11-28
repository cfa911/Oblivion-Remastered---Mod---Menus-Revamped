// In-game Pack Builder Phase 4: the "Preview colours" button rules (src/builder/PreviewSelect.h, owner 2026-11-28).
// - only the roles (groups) changed since the session start go to the menus on a press; Advanced own values and elements
//   outside the roles never do; a group set back to its start value is shown at its start value again
// - page (paper) groups: brightness only (hue of the session-start colour kept)
// - Runtime tab keys: at once, without a press
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "../src/builder/PreviewSelect.h"

namespace model = builder::model;
namespace preview = builder::preview;

unsigned checks = 0, failures = 0;
void Check(bool ok, const char* why)
{
	++checks;
	if (!ok) {
		++failures;
		std::printf("FAIL %s\n", why);
	}
}

static model::ColourModel Fresh()
{
	model::ColourModel m;
	std::string        error;
	m.Load("", error);
	return m;
}

static std::string Error;

int main()
{
	// ---- which groups changed ----
	{
		const auto start = Fresh();
		auto       now = start;
		Check(preview::ChangedRoles(start, now).empty(), "nothing edited: no changed group");
		now.SetRole("bodyText", { 236, 120, 190 }, Error);
		const auto changed = preview::ChangedRoles(start, now);
		Check(changed.size() == 1 && changed[0] == "bodyText", "Body text edited: exactly that group");
	}

	// ---- a press shows the changed group and nothing else ----
	{
		const auto start = Fresh();
		auto       now = start, shown = start;
		now.SetRole("bodyText", { 236, 120, 190 }, Error);
		now.SetText("rowSeparator", "10, 200, 30", Error);   // Advanced: an element of another group with its own value
		const auto labels = preview::Press(shown, start, now);
		Check(labels.size() == 1 && labels[0] == "Body text", "press: the status names the group (label without its menus list)");
		Check(shown.Text("rowText") == now.Text("rowText"), "press: Body text member rowText shown in the new colour");
		Check(shown.Text("nameBox") == now.Text("nameBox"), "press: Body text member nameBox shown in the new colour");
		Check(shown.Text("rowSeparator") == start.Text("rowSeparator"), "press: an Advanced element is never previewed");
	}

	// ---- an Advanced own value inside a changed group keeps the shown value ----
	{
		const auto start = Fresh();
		auto       now = start, shown = start;
		now.SetRole("bodyText", { 236, 120, 190 }, Error);
		now.SetText("nameBox", "1, 2, 3", Error);
		preview::Press(shown, start, now);
		Check(shown.Text("rowText") == now.Text("rowText"), "changed group: its role-following member is shown");
		Check(shown.Text("nameBox") == start.Text("nameBox"), "changed group: its Advanced own member is not");
	}

	// ---- a group set back is shown at its start value again ----
	{
		const auto start = Fresh();
		auto       now = start, shown = start;
		now.SetRole("bodyText", { 236, 120, 190 }, Error);
		preview::Press(shown, start, now);
		now.SetRole("bodyText", start.RoleValue("bodyText"), Error);
		const auto labels = preview::Press(shown, start, now);
		Check(labels.empty(), "group set back: nothing changed any more");
		Check(shown.Text("rowText") == start.Text("rowText"), "group set back: the menus go back to the start colour");
	}

	// ---- page groups: lighter or darker only ----
	{
		const model::Value v{ 3, { 100, 50, 25 } };
		const auto         out = preview::Brighter(v, { 60, 60, 60 }, { 120, 120, 120 });
		Check(out.n == 3, "Brighter keeps the value's size");
		const double k = model::Linear(120) / model::Linear(60);
		bool same = true;
		for (int i = 0; i < 3; ++i) same = same && std::fabs(out.v[i] - model::PyRound(model::SrgbExact(model::Linear(v.v[i]) * k))) < 1e-9;
		Check(same, "Brighter: each channel scaled in linear light by the role's luminance ratio");
		Check(out.v[0] > v.v[0] && out.v[1] > v.v[1] && out.v[2] > v.v[2], "a lighter role makes the page lighter");
		const auto dark = preview::Brighter(v, { 120, 120, 120 }, { 60, 60, 60 });
		Check(dark.v[0] < v.v[0] && dark.v[2] <= v.v[2], "a darker role makes the page darker");
		const model::Value grey{ 1, { 40 } };
		const auto         g = preview::Brighter(grey, { 40, 40, 40 }, { 80, 80, 80 });
		Check(g.n == 1 && g.v[0] > 40, "one-number page value (detailsPage) gets lighter too");
		const auto clamp = preview::Brighter(v, { 10, 10, 10 }, { 255, 255, 255 });
		Check(clamp.v[0] <= 255 && clamp.v[1] <= 255 && clamp.v[2] <= 255, "Brighter stays within 0-255");
		const auto fromBlack = preview::Brighter(model::Value{ 3, { 0, 0, 0 } }, { 0, 0, 0 }, { 120, 120, 120 });
		Check(fromBlack.v[0] == fromBlack.v[1] && fromBlack.v[1] == fromBlack.v[2] && fromBlack.v[0] > 0,
		      "from black: a neutral grey of the new brightness (no hue to keep)");

		Check(preview::IsPageRole("paperShadow") && preview::IsPageRole("paperLight"), "the two page paper groups are page roles");
		Check(!preview::IsPageRole("bodyText") && !preview::IsPageRole("listPanel"), "other groups are recoloured normally");

		const auto start = Fresh();
		auto       now = start, shown = start;
		now.SetRole("paperShadow", { 200, 40, 40 }, Error);   // a red pick
		const auto labels = preview::Press(shown, start, now);
		Check(labels.size() == 1 && labels[0] == "Page paper - shadows", "page group named in the status");
		const auto& s0 = start.ByKey("parchmentDark").value;
		const auto& s1 = shown.ByKey("parchmentDark").value;
		Check(shown.Text("parchmentDark") != now.Text("parchmentDark"), "page group: never the picked (red) colour");
		const bool greyPage = s0.v[0] == s0.v[1] && s0.v[1] == s0.v[2];
		Check(!greyPage || (s1.v[0] == s1.v[1] && s1.v[1] == s1.v[2]), "page group: a grey page stays grey (no recolour)");
		Check(s1.v[0] >= s0.v[0] && s1.v[1] >= s0.v[1], "page group: a brighter pick makes the page lighter");
	}

	// ---- Runtime tab: instant, and only the Runtime keys ----
	{
		const auto start = Fresh();
		auto       now = start, shown = start;
		Check(!preview::Runtime(shown, now), "no Runtime edit: nothing to send");
		now.SetText("Skin.rule", "0.5, 0.5, 0.5, 1", Error);
		now.SetRole("bodyText", { 236, 120, 190 }, Error);
		Check(preview::Runtime(shown, now), "Runtime edit: shown changes at once");
		Check(shown.Text("Skin.rule") == now.Text("Skin.rule"), "Runtime key copied");
		Check(shown.Text("rowText") == start.Text("rowText"), "a group edit waits for the Preview press");
	}

	// ---- status line ----
	{
		const auto one = preview::StatusLine({ "Body text" });
		Check(one == "Previewing 1 changed group in the open menus: Body text. Not saved: gone after a game restart.", "status, one group");
		const auto two = preview::StatusLine({ "Body text", "Icons" });
		Check(two == "Previewing 2 changed groups in the open menus: Body text, Icons. Not saved: gone after a game restart.", "status, two groups");
		Check(preview::StatusLine({}) == "Nothing to preview: no colour group changed this session.", "status, nothing changed");
	}

	std::printf("%u checks, %u failures\n", checks, failures);
	return failures ? 1 : 0;
}
