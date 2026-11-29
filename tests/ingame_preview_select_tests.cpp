// In-game Pack Builder Phase 4: the "Preview colours" button rules (src/builder/PreviewSelect.h, owner 2026-11-28).
// - only the roles (groups) changed since the session start go to the menus on a press; Advanced own values and elements
//   outside the roles never do; a group set back to its start value is shown at its start value again
// - page (paper) groups: the picked colour, exactly as the bake (owner 2026-11-28, later rule)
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

	// ---- page groups: exactly what the bake does (owner 2026-11-28, superseding "lighter or darker only") ----
	{
		const auto start = Fresh();
		auto       now = start, shown = start;
		now.SetRole("paperShadow", { 200, 40, 40 }, Error);   // a red pick
		const auto labels = preview::Press(shown, start, now);
		Check(labels.size() == 1 && labels[0] == "Page paper - shadows", "page group named in the status");
		Check(shown.Text("parchmentDark") == now.Text("parchmentDark"), "page group: parchmentDark shown as picked (red, like the bake)");
		Check(shown.Text("altarPaper") == now.Text("altarPaper"), "page group: altarPaper shown as picked");
		Check(shown.Text("detailsPage") == now.Text("detailsPage"), "page group: detailsPage shown as picked");
		now.SetRole("paperLight", { 220, 60, 60 }, Error);
		preview::Press(shown, start, now);
		Check(shown.Text("parchmentLight") == now.Text("parchmentLight"), "page highlights shown as picked");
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
